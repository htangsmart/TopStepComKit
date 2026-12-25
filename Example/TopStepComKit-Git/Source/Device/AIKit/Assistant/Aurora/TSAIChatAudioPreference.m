//
//  TSAIChatAudioPreference.m
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/13.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSAIChatAudioPreference.h"

#import <AVFoundation/AVFoundation.h>

#import "TSAIEarbudsMicrophoneUI.h"

/// 旧版（对话与畅聊共用）的持久化键：仅用于首次迁移
static NSString * const kTSAIChatAudioLegacyInputKey = @"TSAIChatAudioPreference.input";
static NSString * const kTSAIChatAudioLegacyOutputKey = @"TSAIChatAudioPreference.output";

@interface TSAIChatAudioPreference ()
@property (nonatomic, assign, readwrite) TSAIChatConversationMode conversationMode;
// 单轮显式路由使用独立偏好，切换厂商后不复用 BLE 路由。
@property (nonatomic, assign, readwrite) BOOL usesExplicitRoutes;
// 由快照对应的偏好决定是否交给 SDK 自动选麦。
@property (nonatomic, assign, readwrite) BOOL usesAutomaticInput;
@property (nonatomic, copy) NSString *inputKey;
@property (nonatomic, copy) NSString *outputKey;
// 页面独享采集到的能力和端口，用户选项仍由原线路偏好持久化。
@property (nonatomic, strong, nullable) TSAIChatAudioPreference *savedPreference;
// 空数组代表没有候选通道，nil 表示沿用实时查询的旧入口。
@property (nonatomic, copy, nullable) NSArray<TSAIAudioRouteCapability *> *capturedRoutes;
// 系统蓝牙耳机连接状态。
@property (nonatomic, assign) BOOL capturedBluetooth;
// nil 也是有效的耳机状态查询结果。
@property (nonatomic, strong, nullable) TSAIEarbudsMicrophoneStatus *capturedMicrophone;
@end

@implementation TSAIChatAudioPreference

@synthesize input = _input, output = _output;

#pragma mark - 生命周期

// 单轮默认跟随系统播放，独立播放保留升级前的播放偏好。
- (instancetype)initWithConversationMode:(TSAIChatConversationMode)mode
                          explicitRoutes:(BOOL)explicitRoutes
                          automaticInput:(BOOL)automaticInput {
    self = [super init];
    if (self) {
        _conversationMode = mode;
        _usesExplicitRoutes = explicitRoutes;
        _usesAutomaticInput = automaticInput;
        NSString *line = mode == TSAIChatConversationModeContinuous ? @"flow" : (explicitRoutes ? @"chat.staged" : @"chat");
        if (automaticInput) {
            line = @"chat.automatic";
        }
        _inputKey = [NSString stringWithFormat:@"TSAIChatAudioPreference.%@.input", line];
        _outputKey = [NSString stringWithFormat:@"TSAIChatAudioPreference.%@.output", line];
        NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
        // 新桥不迁移旧手动拾音，原有桥和厂商保留各自的拾音偏好。
        NSNumber *input = nil;
        if (!automaticInput) {
            input = [defaults objectForKey:_inputKey];
            if (explicitRoutes) {
                input = input ?: [defaults objectForKey:@"TSAIChatAudioPreference.chat.input"];
            }
            input = input ?: [defaults objectForKey:kTSAIChatAudioLegacyInputKey];
            if (explicitRoutes && ![defaults objectForKey:_inputKey] && input.integerValue == TSAIChatAudioInputOptionDevice) {
                input = nil;
            }
        }
        NSNumber *output = [defaults objectForKey:_outputKey];
        if (automaticInput) {
            output = output ?: [defaults objectForKey:@"TSAIChatAudioPreference.chat.staged.output"];
        }
        BOOL hasSavedOutput = output != nil;
        if (explicitRoutes) {
            output = output ?: [defaults objectForKey:@"TSAIChatAudioPreference.chat.output"];
        }
        output = output ?: [defaults objectForKey:kTSAIChatAudioLegacyOutputKey];
        if (explicitRoutes && !hasSavedOutput && output.integerValue == TSAIChatAudioOutputOptionDevice) {
            output = nil;
        }
        _input = [self normalizedInput:input.integerValue];
        _output = [self normalizedOutput:output ? output.integerValue : NSNotFound];
    }
    return self;
}

#pragma mark - 公开方法

// 按当前提供方选择偏好，保留同一设备断开前的明确选择。
+ (instancetype)preferenceForConversationMode:(TSAIChatConversationMode)mode {
    NSArray *routes = mode == TSAIChatConversationModeContinuous ? @[] : [self chatCapabilities];
    return [self preferenceForMode:mode capabilities:routes];
}

// 单轮在一次后台查询中采集端口，偏好读取与回调留在主线程。
+ (void)loadSingleRoundPreferenceWithRouting:(id<TSAIAudioRoutingInterface>)routing
                                 completion:(void (^)(TSAIChatAudioPreference *))completion {
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSArray *routes = [[routing audioRouteCapabilitiesForFeature:TSAIFeatureAIChat] copy] ?: @[];
        BOOL bluetooth = routes.count && [self isSystemBluetoothAudioConnected];
        TSAIEarbudsMicrophoneStatus *status = routes.count
            ? [routing earbudsMicrophoneStatusForFeature:TSAIFeatureAIChat] : nil;
        dispatch_async(dispatch_get_main_queue(), ^{
            // 空结果也要缓存，文字轮仍可用原有播放偏好，不再同步探测端口。
            TSAIChatAudioPreference *saved = [self preferenceForMode:TSAIChatConversationModeSingleRound
                                                       capabilities:routes];
            TSAIChatAudioPreference *snapshot = [[self alloc] init];
            snapshot.savedPreference = saved;
            snapshot.conversationMode = saved.conversationMode;
            snapshot.usesExplicitRoutes = saved.usesExplicitRoutes;
            snapshot.usesAutomaticInput = saved.usesAutomaticInput;
            snapshot.capturedRoutes = routes;
            snapshot.capturedBluetooth = bluetooth;
            snapshot.capturedMicrophone = status;
            completion(snapshot);
        });
    });
}

// 按能力选择对应的持久化线路，避免刷新界面时反复查询 SDK。
+ (instancetype)preferenceForMode:(TSAIChatConversationMode)mode
                    capabilities:(NSArray<TSAIAudioRouteCapability *> *)capabilities {
    static TSAIChatAudioPreference *chatPreference = nil;
    static TSAIChatAudioPreference *stagedPreference = nil;
    static TSAIChatAudioPreference *automaticPreference = nil;
    static TSAIChatAudioPreference *flowPreference = nil;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        chatPreference = [[self alloc] initWithConversationMode:TSAIChatConversationModeSingleRound
                                                 explicitRoutes:NO automaticInput:NO];
        stagedPreference = [[self alloc] initWithConversationMode:TSAIChatConversationModeSingleRound
                                                   explicitRoutes:YES automaticInput:NO];
        automaticPreference = [[self alloc] initWithConversationMode:TSAIChatConversationModeSingleRound
                                                      explicitRoutes:YES automaticInput:YES];
        flowPreference = [[self alloc] initWithConversationMode:TSAIChatConversationModeContinuous
                                                 explicitRoutes:NO automaticInput:NO];
    });
    if (mode == TSAIChatConversationModeContinuous) {
        return flowPreference;
    }
    // 新桥仍声明分段采播，但已移除 Opus 输入。不能把自动拾音请求交给仍会选设备麦的旧桥。
    BOOL staged = NO;
    BOOL hasDeviceInput = NO;
    for (TSAIAudioRouteCapability *route in capabilities) {
        staged |= route.inputChannel == TSAIAudioInputChannelSCO &&
            route.outputChannel == TSAIAudioOutputChannelBuiltInSpeaker;
        hasDeviceInput |= route.inputChannel == TSAIAudioInputChannelOpus;
    }
    if (!staged) {
        return chatPreference;
    }
    return hasDeviceInput ? stagedPreference : automaticPreference;
}

// 读取公开能力列表，不访问厂商内部状态。
+ (NSArray<TSAIAudioRouteCapability *> *)chatCapabilities {
    id<TSAIAudioRoutingInterface> routing = [TSAIKit sharedInstance].activeContext.audioRouting;
    return [routing audioRouteCapabilitiesForFeature:TSAIFeatureAIChat] ?: @[];
}

// 只在当前提供方支持单轮分阶段采播或已选择畅聊时展示设备项。
- (BOOL)offersCaseOptions {
    return self.usesExplicitRoutes || self.conversationMode == TSAIChatConversationModeContinuous;
}

// 独立播放单轮的拾音固定由 SDK 选择，拒绝遗留控件和历史选择写入。
- (void)setInput:(TSAIChatAudioInputOption)input {
    if (self.savedPreference) {
        self.savedPreference.input = input;
        return;
    }
    if (self.usesAutomaticInput) {
        return;
    }
    _input = [self normalizedInput:input];
    [[NSUserDefaults standardUserDefaults] setInteger:_input forKey:self.inputKey];
}

- (void)setOutput:(TSAIChatAudioOutputOption)output {
    if (self.savedPreference) {
        self.savedPreference.output = output;
        return;
    }
    _output = [self normalizedOutput:output];
    [[NSUserDefaults standardUserDefaults] setInteger:_output forKey:self.outputKey];
}

// 新桥单轮只显示自动拾音说明，其余线路保留原有顺序。
- (NSArray<NSNumber *> *)orderedInputOptions {
    if (self.usesAutomaticInput) {
        return @[];
    }
    NSMutableArray *options = [NSMutableArray arrayWithObjects:@(TSAIChatAudioInputOptionAuto),
                                                               @(TSAIChatAudioInputOptionSCO), nil];
    if (self.offersCaseOptions) [options addObject:@(TSAIChatAudioInputOptionDevice)];
    [options addObject:@(TSAIChatAudioInputOptionPhone)];
    return options;
}

/// 显示顺序：跟随系统 → 耳机 → BLE 设备 → 手机播放器 → 不播放
- (NSArray<NSNumber *> *)orderedOutputOptions {
    NSMutableArray *options = [NSMutableArray arrayWithObjects:@(TSAIChatAudioOutputOptionSystem),
                                                               @(TSAIChatAudioOutputOptionA2DP), nil];
    if (self.offersCaseOptions) [options addObject:@(TSAIChatAudioOutputOptionDevice)];
    [options addObject:@(TSAIChatAudioOutputOptionPhone)];
    [options addObject:@(TSAIChatAudioOutputOptionNone)];
    return options;
}

/// 系统音频里是否挂着蓝牙耳机：当前路由的输入 / 输出端口或可用输入里有 HFP / A2DP / LE 端口
+ (BOOL)isSystemBluetoothAudioConnected {
    AVAudioSession *session = [AVAudioSession sharedInstance];
    NSMutableArray<AVAudioSessionPortDescription *> *ports = [NSMutableArray array];
    AVAudioSessionRouteDescription *route = session.currentRoute;
    [ports addObjectsFromArray:route.outputs ?: @[]];
    [ports addObjectsFromArray:route.inputs ?: @[]];
    [ports addObjectsFromArray:session.availableInputs ?: @[]];
    for (AVAudioSessionPortDescription *port in ports) {
        if ([port.portType isEqualToString:AVAudioSessionPortBluetoothA2DP] ||
            [port.portType isEqualToString:AVAudioSessionPortBluetoothHFP] ||
            [port.portType isEqualToString:AVAudioSessionPortBluetoothLE]) {
            return YES;
        }
    }
    return NO;
}

/// SDK 给出的 AI 对话耳机麦克风状态
+ (nullable TSAIEarbudsMicrophoneStatus *)earbudsMicrophoneStatus {
    return [TSAIEarbudsMicrophoneUI statusForFeature:TSAIFeatureAIChat];
}

/// 「耳机」拾音项是否可选：完全由 SDK 判断（产品、Provider、会话策略、权限、佩戴、蓝牙路由）
+ (BOOL)isEarbudsMicrophoneSelectable {
    return [TSAIEarbudsMicrophoneUI isSelectableStatus:[self earbudsMicrophoneStatus]];
}

// 上轮刚退出 HFP 时，当前输出可能尚未恢复 A2DP。手机麦可用且有蓝牙链路时交 SDK 激活后严格核验。
+ (BOOL)canRequestRoute:(TSAIAudioRouteCapability *)route
         inCapabilities:(NSArray<TSAIAudioRouteCapability *> *)capabilities {
    if (route.isAvailable) {
        return YES;
    }
    if (route.inputChannel == TSAIAudioInputChannelBuiltInMic &&
        route.outputChannel == TSAIAudioOutputChannelA2DP) {
        for (TSAIAudioRouteCapability *candidate in capabilities) {
            if (candidate.inputChannel == TSAIAudioInputChannelBuiltInMic &&
                candidate.outputChannel == TSAIAudioOutputChannelNone && candidate.isAvailable) {
                return YES;
            }
        }
    }
    return NO;
}

// 语音按完整候选路由检查播放端，麦克风由 SDK 启动时确定。文字始终独立检查。
+ (nullable NSString *)unavailableReasonForRoute:(TSAIAudioRouteConfiguration *)route
                                deviceConnected:(BOOL)deviceConnected {
    // 旧调用方只需实时校验指定通道，不必先查询一次能力来选取偏好。
    TSAIChatAudioPreference *preference = [[self alloc] init];
    return [preference unavailableReasonForRoute:route deviceConnected:deviceConnected];
}

// 页面快照不回退到实时查询，避免按下时阻塞或混入另一台设备的状态。
- (nullable NSString *)unavailableReasonForRoute:(TSAIAudioRouteConfiguration *)route
                                deviceConnected:(BOOL)deviceConnected {
    TSAIAudioInputChannel input = route.inputChannel;
    TSAIAudioOutputChannel output = route.outputChannel;
    if (!deviceConnected && (input == TSAIAudioInputChannelOpus || output == TSAIAudioOutputChannelOpus)) {
        return @"BLE 设备已断开，请重新连接或更换音频通道。";
    }
    if (input == TSAIAudioInputChannelSCO && !self.earbudsMicrophoneSelectable) {
        return @"耳机麦克风不可用，请检查系统蓝牙连接或更换拾音方式。";
    }
    if ((output == TSAIAudioOutputChannelA2DP || output == TSAIAudioOutputChannelSCO) &&
        !self.bluetoothConnected) {
        return @"耳机播放不可用，请检查系统蓝牙连接或更换播放方式。";
    }
    NSArray<TSAIAudioRouteCapability *> *capabilities = self.routeCapabilities;
    for (TSAIAudioRouteCapability *capability in capabilities) {
        BOOL matchesInput = capability.inputChannel == input;
        BOOL matchesOutput = capability.outputChannel == output;
        if (input == TSAIAudioInputChannelAutomatic) {
            matchesInput = capability.inputChannel == TSAIAudioInputChannelBuiltInMic ||
                capability.inputChannel == TSAIAudioInputChannelSCO;
            if (output == TSAIAudioOutputChannelA2DP && capability.inputChannel == TSAIAudioInputChannelSCO) {
                matchesOutput = capability.outputChannel == TSAIAudioOutputChannelSCO;
            }
        }
        if (matchesInput && matchesOutput && [[self class] canRequestRoute:capability inCapabilities:capabilities]) {
            return nil;
        }
    }
    return input == TSAIAudioInputChannelNone || input == TSAIAudioInputChannelAutomatic
        ? @"所选播放通道暂不可用，请更换播放方式。"
        : @"所选拾音与播放组合暂不可用，请检查连接或更换音频通道。";
}

// 自动拾音单轮空闲时展示自动，启动后由页面读取 SDK 的实际路由。
- (TSAIChatAudioInputOption)effectiveInputWithHeadset:(BOOL)caseConnected {
    if (self.usesAutomaticInput) {
        return TSAIChatAudioInputOptionAuto;
    }
    if (self.input == TSAIChatAudioInputOptionAuto) {
        if (self.microphoneStatus.isUsable) {
            if (!self.usesExplicitRoutes) return TSAIChatAudioInputOptionSCO;
            // 旧桥由 Demo 在按下时确认完整的耳机采播组合。
            TSAIAudioOutputChannel output = [self outputChannelWithHeadset:caseConnected];
            if (output == TSAIAudioOutputChannelA2DP) output = TSAIAudioOutputChannelSCO;
            for (TSAIAudioRouteCapability *route in self.routeCapabilities) {
                if (route.inputChannel == TSAIAudioInputChannelSCO && route.outputChannel == output &&
                    route.isAvailable) return TSAIChatAudioInputOptionSCO;
            }
        }
        BOOL useDevice = self.conversationMode == TSAIChatConversationModeContinuous && caseConnected;
        return useDevice ? TSAIChatAudioInputOptionDevice : TSAIChatAudioInputOptionPhone;
    }
    if (self.usesExplicitRoutes) {
        return self.input;
    }
    BOOL earbudsMicrophone = self.earbudsMicrophoneSelectable;
    if ([[self class] inputOptionRequiresCase:self.input] && !caseConnected) {
        return TSAIChatAudioInputOptionPhone;
    }
    if ([[self class] inputOptionRequiresBluetoothHeadset:self.input] && !earbudsMicrophone) {
        return TSAIChatAudioInputOptionPhone;
    }
    return self.input;
}

/// 显式输出不回退到其他播放设备，避免耳机断开后突然外放。
- (TSAIChatAudioOutputOption)effectiveOutputWithHeadset:(BOOL)caseConnected {
    if (self.usesExplicitRoutes) {
        return self.output;
    }
    if ([[self class] outputOptionRequiresCase:self.output] && !caseConnected) {
        return TSAIChatAudioOutputOptionPhone;
    }
    if ([[self class] outputOptionRequiresBluetoothHeadset:self.output] &&
        !self.bluetoothConnected) {
        return TSAIChatAudioOutputOptionSystem;
    }
    return self.output;
}

- (TSAIAudioInputChannel)inputChannelWithHeadset:(BOOL)caseConnected {
    switch ([self effectiveInputWithHeadset:caseConnected]) {
        case TSAIChatAudioInputOptionAuto:   return TSAIAudioInputChannelAutomatic;
        case TSAIChatAudioInputOptionDevice: return TSAIAudioInputChannelOpus;
        case TSAIChatAudioInputOptionSCO:    return TSAIAudioInputChannelSCO;
        case TSAIChatAudioInputOptionPhone:
        default:                             return TSAIAudioInputChannelBuiltInMic;
    }
}

- (TSAIAudioOutputChannel)outputChannelWithHeadset:(BOOL)caseConnected {
    switch ([self effectiveOutputWithHeadset:caseConnected]) {
        case TSAIChatAudioOutputOptionDevice: return TSAIAudioOutputChannelOpus;
        case TSAIChatAudioOutputOptionA2DP:   return TSAIAudioOutputChannelA2DP;
        case TSAIChatAudioOutputOptionSystem: return TSAIAudioOutputChannelSystemDefault;
        case TSAIChatAudioOutputOptionNone:   return TSAIAudioOutputChannelNone;
        case TSAIChatAudioOutputOptionPhone:
        default:                              return TSAIAudioOutputChannelBuiltInSpeaker;
    }
}

#pragma mark - 私有方法

/// 越界或原线路不支持设备拾音时恢复自动。
- (TSAIChatAudioInputOption)normalizedInput:(TSAIChatAudioInputOption)input {
    if (input < TSAIChatAudioInputOptionAuto || input > TSAIChatAudioInputOptionPhone) {
        return TSAIChatAudioInputOptionAuto;
    }
    if (!self.offersCaseOptions && [[self class] inputOptionRequiresCase:input]) {
        return TSAIChatAudioInputOptionAuto;
    }
    return input;
}

/// 越界时恢复各线路原有默认输出。
- (TSAIChatAudioOutputOption)normalizedOutput:(TSAIChatAudioOutputOption)output {
    if (output < TSAIChatAudioOutputOptionDevice || output > TSAIChatAudioOutputOptionNone) {
        return self.conversationMode == TSAIChatConversationModeContinuous
            ? TSAIChatAudioOutputOptionDevice : TSAIChatAudioOutputOptionSystem;
    }
    if (!self.offersCaseOptions && [[self class] outputOptionRequiresCase:output]) {
        return TSAIChatAudioOutputOptionSystem;
    }
    return output;
}

#pragma mark - 选项属性

+ (BOOL)inputOptionRequiresCase:(TSAIChatAudioInputOption)option {
    return option == TSAIChatAudioInputOptionDevice;
}

+ (BOOL)inputOptionRequiresBluetoothHeadset:(TSAIChatAudioInputOption)option {
    return option == TSAIChatAudioInputOptionSCO;
}

+ (BOOL)outputOptionRequiresCase:(TSAIChatAudioOutputOption)option {
    return option == TSAIChatAudioOutputOptionDevice;
}

+ (BOOL)outputOptionRequiresBluetoothHeadset:(TSAIChatAudioOutputOption)option {
    return option == TSAIChatAudioOutputOptionA2DP;
}

/// SDK 生效输入通道 → 显示项（None / 未知按「手机」显示，仅用于胶囊文案）
+ (TSAIChatAudioInputOption)inputOptionForChannel:(TSAIAudioInputChannel)channel {
    switch (channel) {
        case TSAIAudioInputChannelOpus:       return TSAIChatAudioInputOptionDevice;
        case TSAIAudioInputChannelSCO:        return TSAIChatAudioInputOptionSCO;
        case TSAIAudioInputChannelBuiltInMic:
        default:                              return TSAIChatAudioInputOptionPhone;
    }
}

/// SDK 生效输出通道 → 显示项（SCO 播放归到「耳机」）
+ (TSAIChatAudioOutputOption)outputOptionForChannel:(TSAIAudioOutputChannel)channel {
    switch (channel) {
        case TSAIAudioOutputChannelOpus:          return TSAIChatAudioOutputOptionDevice;
        case TSAIAudioOutputChannelA2DP:
        case TSAIAudioOutputChannelSCO:           return TSAIChatAudioOutputOptionA2DP;
        case TSAIAudioOutputChannelSystemDefault: return TSAIChatAudioOutputOptionSystem;
        case TSAIAudioOutputChannelNone:          return TSAIChatAudioOutputOptionNone;
        case TSAIAudioOutputChannelBuiltInSpeaker:
        default:                                  return TSAIChatAudioOutputOptionPhone;
    }
}

#pragma mark - 文案（规范 §2.8）

+ (NSString *)titleForInputOption:(TSAIChatAudioInputOption)option {
    switch (option) {
        case TSAIChatAudioInputOptionDevice: return @"耳机仓";
        case TSAIChatAudioInputOptionSCO:    return @"耳机";
        case TSAIChatAudioInputOptionPhone:  return @"手机麦克风";
        case TSAIChatAudioInputOptionAuto:
        default:                             return @"自动";
    }
}

+ (NSString *)shortTitleForInputOption:(TSAIChatAudioInputOption)option {
    switch (option) {
        case TSAIChatAudioInputOptionDevice: return @"耳机仓";
        case TSAIChatAudioInputOptionSCO:    return @"耳机";
        case TSAIChatAudioInputOptionPhone:  return @"手机";
        case TSAIChatAudioInputOptionAuto:
        default:                             return @"自动";
    }
}

+ (NSString *)subtitleForInputOption:(TSAIChatAudioInputOption)option {
    switch (option) {
        case TSAIChatAudioInputOptionDevice: return @"耳机仓拾音，Opus 经 BLE 上传";
        case TSAIChatAudioInputOptionSCO:    return @"系统蓝牙耳机通话麦（HFP/SCO），需在 iOS 蓝牙中配对";
        case TSAIChatAudioInputOptionPhone:  return @"对着手机说话";
        case TSAIChatAudioInputOptionAuto:
        default:                             return @"耳机优先，没连就用手机";
    }
}

+ (NSString *)codeForInputOption:(TSAIChatAudioInputOption)option {
    switch (option) {
        case TSAIChatAudioInputOptionDevice: return @"Opus";
        case TSAIChatAudioInputOptionSCO:    return @"SCO";
        case TSAIChatAudioInputOptionPhone:  return @"BuiltInMic";
        case TSAIChatAudioInputOptionAuto:
        default:                             return @"Automatic";
    }
}

+ (NSString *)symbolForInputOption:(TSAIChatAudioInputOption)option {
    switch (option) {
        case TSAIChatAudioInputOptionDevice: return @"earbuds.case.fill";
        case TSAIChatAudioInputOptionSCO:    return @"headphones";
        case TSAIChatAudioInputOptionPhone:  return @"iphone";
        case TSAIChatAudioInputOptionAuto:
        default:                             return @"arrow.triangle.2.circlepath";
    }
}

+ (NSString *)titleForOutputOption:(TSAIChatAudioOutputOption)option {
    switch (option) {
        case TSAIChatAudioOutputOptionA2DP:   return @"耳机";
        case TSAIChatAudioOutputOptionPhone:  return @"手机播放器";
        case TSAIChatAudioOutputOptionSystem: return @"跟随系统";
        case TSAIChatAudioOutputOptionNone:   return @"不播放语音";
        case TSAIChatAudioOutputOptionDevice:
        default:                              return @"耳机仓";
    }
}

+ (NSString *)shortTitleForOutputOption:(TSAIChatAudioOutputOption)option {
    switch (option) {
        case TSAIChatAudioOutputOptionA2DP:   return @"耳机";
        case TSAIChatAudioOutputOptionPhone:  return @"手机";
        case TSAIChatAudioOutputOptionSystem: return @"系统";
        case TSAIChatAudioOutputOptionNone:   return @"不播放";
        case TSAIChatAudioOutputOptionDevice:
        default:                              return @"耳机仓";
    }
}

+ (NSString *)subtitleForOutputOption:(TSAIChatAudioOutputOption)option {
    switch (option) {
        case TSAIChatAudioOutputOptionA2DP:   return @"系统蓝牙音频（A2DP），需在 iOS 蓝牙中配对";
        case TSAIChatAudioOutputOptionPhone:  return @"手机扬声器外放";
        case TSAIChatAudioOutputOptionSystem: return @"跟随系统当前媒体输出";
        case TSAIChatAudioOutputOptionNone:   return @"只看文字回答";
        case TSAIChatAudioOutputOptionDevice:
        default:                              return @"PCM 经 BLE 推给耳机仓播放";
    }
}

+ (NSString *)codeForOutputOption:(TSAIChatAudioOutputOption)option {
    switch (option) {
        case TSAIChatAudioOutputOptionA2DP:   return @"A2DP";
        case TSAIChatAudioOutputOptionPhone:  return @"BuiltInSpeaker";
        case TSAIChatAudioOutputOptionSystem: return @"SystemDefault";
        case TSAIChatAudioOutputOptionNone:   return @"None";
        case TSAIChatAudioOutputOptionDevice:
        default:                              return @"Opus";
    }
}

+ (NSString *)symbolForOutputOption:(TSAIChatAudioOutputOption)option {
    switch (option) {
        case TSAIChatAudioOutputOptionA2DP:   return @"headphones";
        case TSAIChatAudioOutputOptionPhone:  return @"speaker.wave.2.fill";
        case TSAIChatAudioOutputOptionSystem: return @"arrow.triangle.2.circlepath";
        case TSAIChatAudioOutputOptionNone:   return @"speaker.slash.fill";
        case TSAIChatAudioOutputOptionDevice:
        default:                              return @"earbuds.case.fill";
    }
}

#pragma mark - 属性读取

// 只缓存硬件状态，读写选项都使用当前线路保存的偏好。
- (TSAIChatAudioInputOption)input {
    return self.savedPreference ? self.savedPreference.input : _input;
}

// 播放选择在设置面板中即时生效。
- (TSAIChatAudioOutputOption)output {
    return self.savedPreference ? self.savedPreference.output : _output;
}

// 畅聊与无快照的入口仍读取实时能力。
- (NSArray<TSAIAudioRouteCapability *> *)routeCapabilities {
    return self.capturedRoutes ?: [[self class] chatCapabilities];
}

// 优先使用本次采集的系统连接状态。
- (BOOL)bluetoothConnected {
    return self.capturedRoutes ? self.capturedBluetooth : [[self class] isSystemBluetoothAudioConnected];
}

// 已取得快照时，空状态也不能重新访问系统端口。
- (TSAIEarbudsMicrophoneStatus *)microphoneStatus {
    return self.capturedRoutes ? self.capturedMicrophone : [[self class] earbudsMicrophoneStatus];
}

// 保留耳机权限待确认时的选择入口。
- (BOOL)earbudsMicrophoneSelectable {
    return self.capturedRoutes ? [TSAIEarbudsMicrophoneUI isSelectableStatus:self.capturedMicrophone]
                               : [[self class] isEarbudsMicrophoneSelectable];
}

@end
