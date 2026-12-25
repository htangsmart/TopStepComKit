//
//  TSAIChatDeviceSessionCoordinator.m
//  TopStepComKit_Example
//
//  Created by Codex on 2026/8/26.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSAIChatDeviceSessionCoordinator.h"

#import <TopStepAIKit/TopStepAIKit.h>
#import <TopStepComKit/TopStepComKit.h>

#import "TSAIChatAudioPreference.h"
#import "TSAIChatIntentCoordinator.h"
#import "TSDeviceCoordinator.h"

NSNotificationName const TSAIChatDeviceSessionDidRequestPresentationNotification =
    @"TSAIChatDeviceSessionDidRequestPresentationNotification";
NSNotificationName const TSAIChatDeviceSessionDidChangeNotification =
    @"TSAIChatDeviceSessionDidChangeNotification";
NSNotificationName const TSAIChatDeviceSessionDidReceiveContentNotification =
    @"TSAIChatDeviceSessionDidReceiveContentNotification";
NSNotificationName const TSAIChatDeviceSessionDidReceiveEventNotification =
    @"TSAIChatDeviceSessionDidReceiveEventNotification";
NSNotificationName const TSAIChatDeviceSessionDidCompleteNotification =
    @"TSAIChatDeviceSessionDidCompleteNotification";
NSNotificationName const TSAIChatDeviceSessionDidIgnoreDeviceRequestNotification =
    @"TSAIChatDeviceSessionDidIgnoreDeviceRequestNotification";

NSString * const TSAIChatDeviceSessionPhaseUserInfoKey = @"TSAIChatDeviceSessionPhase";
NSString * const TSAIChatDeviceSessionContentUserInfoKey = @"TSAIChatDeviceSessionContent";
NSString * const TSAIChatDeviceSessionEventUserInfoKey = @"TSAIChatDeviceSessionEvent";
NSString * const TSAIChatDeviceSessionReportUserInfoKey = @"TSAIChatDeviceSessionReport";
NSString * const TSAIChatDeviceSessionErrorUserInfoKey = @"TSAIChatDeviceSessionError";

static const NSUInteger kTSAIChatDeviceSessionMaximumHistoryCount = 200;
static TSAIChatDeviceSessionCoordinator *gTSAIChatDeviceSessionCoordinator = nil;

/// 等待 App 处理定位意图的时长（秒）
static const NSTimeInterval kTSAIChatIntentActionTimeout = 30.0;
// 接口违反返回任务标识契约时，等待真实错误回调的最长时间
static const NSTimeInterval kTSAIChatMissingTaskCompletionTimeout = 10.0;

@interface TSAIChatDeviceSessionCoordinator ()

// 当前会话状态机
@property (nonatomic, strong) TSAIChatDeviceSessionState *sessionState;
// 当前绑定的 Context
@property (nonatomic, strong, nullable) TSAIContext *context;
// App 最近一次提供的位置（绑定 Context 时补发）
@property (nonatomic, strong, nullable) CLLocation *cachedLocation;
// 是否显式设置过位置（含 nil 清除）
@property (nonatomic, assign) BOOL hasCachedLocation;
// 当前绑定的助手
@property (nonatomic, strong, nullable) id<TSAIAssistantInterface> assistant;
// 绑定代次隔离已在主队列排队的旧设备事件。
@property (nonatomic, assign) NSUInteger bindingGeneration;
// 每轮至多向旧服务发送一次停止命令。
@property (nonatomic, assign) BOOL stopRequested;
// 当前云端任务标识
@property (nonatomic, copy, nullable, readwrite) NSString *currentTaskId;
// 下一次设备请求使用的配置
@property (nonatomic, strong, readwrite) TSAIChatConfig *config;
// 当前会话非音频内容
@property (nonatomic, strong) NSMutableArray<TSAIChatContent *> *mutableContentHistory;
// 当前会话事件
@property (nonatomic, strong) NSMutableArray<TSAIChatEvent *> *mutableEventHistory;
// 最近一次最终报告
@property (nonatomic, strong, nullable, readwrite) TSAIChatReport *lastReport;
// 最近一次完成错误
@property (nonatomic, strong, nullable, readwrite) NSError *lastError;
// 当前会话是否由设备发起
@property (nonatomic, assign) BOOL currentSessionDeviceInitiated;
// 当前会话实际使用的配置
@property (nonatomic, strong, nullable, readwrite) TSAIChatConfig *activeSessionConfig;
// 待启动会话的配置（beginSession 前设置）
@property (nonatomic, strong, nullable) TSAIChatConfig *pendingSessionConfig;
// 当前会话的麦克风是否已出数据（InputReady）
@property (nonatomic, assign, readwrite, getter=isInputReady) BOOL inputReady;
// 当前会话开始启动的时刻（systemUptime，日志用）
@property (nonatomic, assign) NSTimeInterval sessionBeginUptime;
// 当前代次是否已交付最终结果
@property (nonatomic, assign) BOOL completionDelivered;
// 鉴权丢失引起停止时保留原因，避免被普通取消覆盖
@property (nonatomic, strong, nullable) NSError *authorizationTerminationError;
// 返回空任务但尚未回调错误时的兜底计时器
@property (nonatomic, strong, nullable) NSTimer *missingTaskCompletionTimer;

@end

@implementation TSAIChatDeviceSessionCoordinator

#pragma mark - 单例

/** 获取共享协调器 */
+ (instancetype)sharedInstance {
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        gTSAIChatDeviceSessionCoordinator = [[super allocWithZone:NULL] initPrivate];
    });
    return gTSAIChatDeviceSessionCoordinator;
}

/** 保证 alloc 仍返回共享实例 */
+ (instancetype)allocWithZone:(struct _NSZone *)zone {
    return [self sharedInstance];
}

/** 保证复制仍返回共享实例 */
- (id)copyWithZone:(NSZone *)zone {
    return self;
}

/** 保证可变复制仍返回共享实例 */
- (id)mutableCopyWithZone:(NSZone *)zone {
    return self;
}

#pragma mark - 生命周期

/** 初始化共享协调器 */
- (instancetype)initPrivate {
    self = [super init];
    if (self) {
        _sessionState = [[TSAIChatDeviceSessionState alloc] init];
        _config = [TSAIChatConfig defaultConfig];
        _config.audioRouteConfiguration = [TSAIAudioRouteConfiguration
            configurationWithInputChannel:TSAIAudioInputChannelOpus
                              outputChannel:TSAIAudioOutputChannelOpus
                     routeUnavailablePolicy:TSAIAudioRouteUnavailablePolicyFail];
        _mutableContentHistory = [NSMutableArray array];
        _mutableEventHistory = [NSMutableArray array];
    }
    return self;
}

#pragma mark - 公开方法

/** 绑定已完成最终鉴权的 AI Context */
- (void)bindAuthenticatedContext:(TSAIContext *)context {
    if (![NSThread isMainThread]) {
        __weak typeof(self) weakSelf = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf bindAuthenticatedContext:context];
        });
        return;
    }
    if (!context || context != [self currentAIContext] || context.state != TSAIContextStateActive ||
        context.authorizationState != TSAIAuthorizationStateAuthenticated) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] bind ignored: context is not authenticated");
        return;
    }

    id<TSAIAssistantInterface> assistant = context.assistant;
    if (!assistant) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] bind ignored: assistant route is unavailable");
        return;
    }

    if (self.context && (self.context != context || self.assistant != assistant)) {
        [self detachContextForOrigin:TSAIChatDeviceSessionEndOriginRuntimeError];
        // 完成通知期间外部可能已重新绑定更新的 Context。
        if (self.context || context != [self currentAIContext]) return;
    }
    self.context = context;
    self.assistant = assistant;
    if (self.hasCachedLocation) {
        [context updateCurrentLocation:self.cachedLocation];
    }

    __weak typeof(self) weakSelf = self;
    // 仅解绑时切换代次，启动会话时重复绑定同一设备不能丢弃已排队的结束事件。
    NSUInteger binding = self.bindingGeneration;
    [assistant registerOnAIChatDeviceEvent:^(TSAIChatDeviceEvent event) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.bindingGeneration != binding ||
                strongSelf.context != [strongSelf currentAIContext]) return;
            [strongSelf handleDeviceEvent:event];
        });
    }];
    TSLog(@"[TSAIChatDeviceSessionCoordinator] device event listener registered");
    [self postPhaseDidChange];
}

/** 解绑失活的 Context */
- (void)unbindContext:(TSAIContext *)context {
    if (![NSThread isMainThread]) {
        __weak typeof(self) weakSelf = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf unbindContext:context];
        });
        return;
    }
    if (context && context != self.context) return;
    [self detachContextForOrigin:TSAIChatDeviceSessionEndOriginBleDisconnected];
    TSLog(@"[TSAIChatDeviceSessionCoordinator] context unbound");
    [self postPhaseDidChange];
}

/** 检查当前 Context 的真实鉴权，不依赖尚未绑定的 Assistant */
- (NSError *)startAvailabilityError {
    TSAIContext *context = [self currentAIContext];
    NSError *authorizationError = [self authorizationErrorForContext:context];
    if (authorizationError) {
        return authorizationError;
    }
    if (context.state != TSAIContextStateActive) {
        return [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeContextInactive
                               userInfo:@{NSLocalizedDescriptionKey: @"AI 尚未就绪",
                                          NSLocalizedRecoverySuggestionErrorKey: @"请等待 AI 初始化完成后重试。"}];
    }
    if (!context.assistant) {
        return [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeProviderUnavailable
                               userInfo:@{NSLocalizedDescriptionKey: @"AI 服务暂不可用",
                                          NSLocalizedRecoverySuggestionErrorKey: @"请稍后重试。"}];
    }
    return nil;
}

// 与启动资格检查读取同一上下文，不单独注册 SDK 监听。
- (TSAIAuthorizationState)currentAuthorizationState {
    TSAIContext *context = [self currentAIContext];
    return context ? context.authorizationState : TSAIAuthorizationStateDisconnected;
}

/** 鉴权变化只由 AppDelegate 的现有监听转发，不覆盖 SDK 的单个监听槽 */
- (void)authorizationDidChangeForContext:(TSAIContext *)context {
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{ [self authorizationDidChangeForContext:context]; });
        return;
    }
    if (context != [self currentAIContext]) {
        return;
    }
    NSError *error = [self authorizationErrorForContext:context];
    if (error && self.context == context && [self isSessionActive]) {
        self.authorizationTerminationError = error;
        self.inputReady = NO;
        [self.sessionState markClosedByDeviceWithOrigin:TSAIChatDeviceSessionEndOriginRuntimeError];
        [self stopCurrentCloudTask];
    }
    [self postPhaseDidChange];
}

/** 更新下一次会话的配置 */
- (void)updateConfig:(TSAIChatConfig *)config {
    if (!config) {
        return;
    }
    self.config = config;
}

/** 由 App 发起对话，启动资格与设备同步交由 Assistant Adapter */
- (void)startSessionFromApp {
    [self startSessionFromAppWithConfig:[self sessionConfigForMode:TSAIChatConversationModeContinuous
                                                        voiceInput:YES
                                                endsInputOnSilence:YES]];
}

/** 以指定配置由 App 发起对话 */
- (void)startSessionFromAppWithConfig:(TSAIChatConfig *)config {
    if (![NSThread isMainThread]) {
        __weak typeof(self) weakSelf = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf startSessionFromAppWithConfig:config];
        });
        return;
    }
    self.pendingSessionConfig = [config copy];
    [self beginSessionDeviceInitiated:NO];
}

/** 结束本次输入（按住说话松手） */
- (void)finishInputFromApp {
    NSString *taskId = self.currentTaskId;
    if (taskId.length == 0 || !self.assistant) {
        return;
    }
    TSLog(@"[TSAIChatDeviceSessionCoordinator] finish input: taskId=%@", taskId);
    [self.assistant finishChatInputWithTaskId:taskId];
}

/** 向当前会话发送文字提问 */
- (BOOL)sendTextFromApp:(NSString *)text {
    NSString *taskId = self.currentTaskId;
    if (taskId.length == 0 || !self.assistant || text.length == 0) {
        return NO;
    }
    BOOL accepted = [self.assistant sendChatText:text taskId:taskId];
    TSLog(@"[TSAIChatDeviceSessionCoordinator] send text: taskId=%@, accepted=%d", taskId, accepted);
    return accepted;
}

/** 重发等待客户端补充信息的轮次 */
- (BOOL)replayPendingIntentRoundFromApp:(NSString *)text {
    NSString *taskId = self.currentTaskId;
    if (taskId.length == 0 || !self.assistant || text.length == 0) {
        return NO;
    }
    BOOL accepted = [self.assistant replayPendingIntentRoundWithText:text taskId:taskId];
    TSLog(@"[TSAIChatDeviceSessionCoordinator] replay pending intent round: taskId=%@, textLength=%lu, accepted=%d",
          taskId, (unsigned long)text.length, accepted);
    return accepted;
}

/** 更新 AI 上下文中的用户位置：本地缓存，Context 已绑定时立即转发 */
- (void)updateCurrentLocationFromApp:(nullable CLLocation *)location {
    self.cachedLocation = location;
    self.hasCachedLocation = YES;
    TSAIContext *context = self.context;
    TSLog(@"[TSAIChatDeviceSessionCoordinator] update location: hasLocation=%d, hasContext=%d",
          location != nil, context != nil);
    [context updateCurrentLocation:location];
}

/** 打断 AI 回复播放 */
- (void)interruptPlaybackFromApp {
    NSString *taskId = self.currentTaskId;
    if (taskId.length == 0 || !self.assistant) {
        return;
    }
    TSLog(@"[TSAIChatDeviceSessionCoordinator] interrupt playback: taskId=%@", taskId);
    [self.assistant interruptChatPlaybackWithTaskId:taskId];
}

/** 是否有会话在启动中或进行中 */
- (BOOL)isSessionActive {
    if (self.currentTaskId.length > 0 || self.missingTaskCompletionTimer) {
        return YES;
    }
    TSAIChatDeviceSessionPhase phase = self.sessionState.phase;
    return phase == TSAIChatDeviceSessionPhaseStartRequested ||
           phase == TSAIChatDeviceSessionPhaseActive;
}

/** 已绑定的耳机是否连接就绪 */
- (BOOL)isHeadsetConnected {
    return [TSDeviceCoordinator sharedInstance].snapshot.isReady;
}

/** 当前会话是否由设备发起 */
- (BOOL)activeSessionDeviceInitiated {
    return self.currentSessionDeviceInitiated && [self isSessionActive];
}

/** 以基础配置 + 音频偏好构造一次会话的配置 */
- (TSAIChatConfig *)sessionConfigForMode:(TSAIChatConversationMode)mode
                              voiceInput:(BOOL)voiceInput
                      endsInputOnSilence:(BOOL)endsInputOnSilence {
    return [self sessionConfigForPreference:[TSAIChatAudioPreference preferenceForConversationMode:mode]
                                 voiceInput:voiceInput endsInputOnSilence:endsInputOnSilence];
}

// 配置与页面预检共用同一份路由信息。
- (TSAIChatConfig *)sessionConfigForPreference:(TSAIChatAudioPreference *)preference
                                   voiceInput:(BOOL)voiceInput
                           endsInputOnSilence:(BOOL)endsInputOnSilence {
    TSAIChatConversationMode mode = preference.conversationMode;
    TSAIChatConfig *config = [(self.config ?: [TSAIChatConfig defaultConfig]) copy];
    config.conversationMode = mode;
    config.endsInputOnSilence = endsInputOnSilence;
    config.maximumInputDuration = 60;
    config.audioRouteConfiguration = voiceInput ? [self voiceRouteForPreference:preference]
                                                : [self textRouteForPreference:preference];
    config.enableVoiceOutput = config.audioRouteConfiguration.outputChannel != TSAIAudioOutputChannelNone;
    // 仅畅聊请求打开设备对话，分阶段单轮只独立使用设备播放。
    config.opensDeviceChatSession = mode == TSAIChatConversationModeContinuous;
    // 定位意图需要覆盖「系统权限弹窗 + 一次定位 + 逆地理」，比 SDK 默认 20s 再宽一些
    config.intentActionTimeout = kTSAIChatIntentActionTimeout;
    return config;
}

// 分阶段单轮每次传入自动拾音与指定播放，其余线路保留原路由策略。
- (TSAIAudioRouteConfiguration *)voiceRouteForPreference:(TSAIChatAudioPreference *)preference {
    BOOL headset = [self isHeadsetConnected];
    TSAIAudioInputChannel input = [preference inputChannelWithHeadset:headset];
    TSAIAudioOutputChannel output = [preference outputChannelWithHeadset:headset];
    if (input == TSAIAudioInputChannelSCO && output == TSAIAudioOutputChannelA2DP) {
        // 同一副耳机采音并播放时使用双向通话路由。
        output = TSAIAudioOutputChannelSCO;
    } else if (!preference.usesExplicitRoutes && input == TSAIAudioInputChannelBuiltInMic &&
               output == TSAIAudioOutputChannelA2DP) {
        output = TSAIAudioOutputChannelSystemDefault;
    }
    TSAIAudioRouteUnavailablePolicy policy = preference.usesExplicitRoutes
        ? TSAIAudioRouteUnavailablePolicyFail : TSAIAudioRouteUnavailablePolicyUseAutomaticRoute;
    return [TSAIAudioRouteConfiguration configurationWithInputChannel:input
                                                        outputChannel:output
                                               routeUnavailablePolicy:policy];
}

// 文字轮只申请播放通道，不受麦克风设置和拾音权限影响。
- (TSAIAudioRouteConfiguration *)textRouteForPreference:(TSAIChatAudioPreference *)preference {
    BOOL headset = [self isHeadsetConnected];
    TSAIAudioOutputChannel output = [preference outputChannelWithHeadset:headset];
    if (!preference.usesExplicitRoutes &&
        (output == TSAIAudioOutputChannelOpus || output == TSAIAudioOutputChannelA2DP)) {
        output = TSAIAudioOutputChannelSystemDefault;
    }
    TSAIAudioRouteUnavailablePolicy policy = preference.usesExplicitRoutes
        ? TSAIAudioRouteUnavailablePolicyFail : TSAIAudioRouteUnavailablePolicyUseAutomaticRoute;
    return [TSAIAudioRouteConfiguration configurationWithInputChannel:TSAIAudioInputChannelNone
                                                        outputChannel:output
                                               routeUnavailablePolicy:policy];
}

/** 由 App 主动停止当前会话 */
- (void)stopSessionFromApp {
    if (![NSThread isMainThread]) {
        __weak typeof(self) weakSelf = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf stopSessionFromApp];
        });
        return;
    }
    [self.sessionState markClosedByDeviceWithOrigin:TSAIChatDeviceSessionEndOriginApp];
    [self postPhaseDidChange];
    [self stopCurrentCloudTask];
}

/** 判断当前对话接口是否就绪 */
- (BOOL)isChatInterfaceReady {
    return [self startAvailabilityError] == nil;
}

/** 返回当前阶段 */
- (TSAIChatDeviceSessionPhase)phase {
    return self.sessionState.phase;
}

/** 返回非音频内容历史快照 */
- (NSArray<TSAIChatContent *> *)contentHistory {
    return [self.mutableContentHistory copy];
}

/** 返回事件历史快照 */
- (NSArray<TSAIChatEvent *> *)eventHistory {
    return [self.mutableEventHistory copy];
}

#pragma mark - 私有方法 - 设备事件

/** 当前有效 Context 是鉴权状态的唯一来源 */
- (TSAIContext *)currentAIContext {
    return [TSAIKit sharedInstance].activeContext;
}

/** 将未完成的鉴权状态保留为明确错误 */
- (NSError *)authorizationErrorForContext:(TSAIContext *)context {
    if (context && context.authorizationState == TSAIAuthorizationStateAuthenticated) {
        return nil;
    }
    NSString *body = @"请先连接设备并完成 AI 鉴权后重试。";
    if (context) {
        switch (context.authorizationState) {
            case TSAIAuthorizationStateAuthenticating:
                body = @"AI 正在鉴权，请稍候。";
                break;
            case TSAIAuthorizationStateFailed:
                body = @"AI 鉴权失败，请重新鉴权后重试。";
                break;
            case TSAIAuthorizationStateDisconnected:
                body = @"设备已断开，请连接设备并完成 AI 鉴权。";
                break;
            default:
                body = @"AI 尚未完成鉴权，请完成鉴权后重试。";
                break;
        }
    }
    return [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeAuthorizationRequired
                           userInfo:@{NSLocalizedDescriptionKey: @"AI 未鉴权",
                                      NSLocalizedRecoverySuggestionErrorKey: body}];
}

/** 处理设备侧 AI 对话事件 */
- (void)handleDeviceEvent:(TSAIChatDeviceEvent)event {
    switch (event) {
        case TSAIChatDeviceEventRequestStart:
            [self handleDeviceStartRequest];
            break;
        case TSAIChatDeviceEventRequestEnd:
            [self handleDeviceCloseWithOrigin:TSAIChatDeviceSessionEndOriginDevice];
            break;
        case TSAIChatDeviceEventInterrupted:
            [self handleDeviceCloseWithOrigin:TSAIChatDeviceSessionEndOriginDevice];
            break;
    }
}

/** 处理已通过 TopStepAIKit 精确门禁的设备启动请求：设备发起固定为 AI 畅聊，拾音与播放固定耳机仓 */
- (void)handleDeviceStartRequest {
    if ([self isSessionActive]) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] device start ignored: a session is already active");
        [[NSNotificationCenter defaultCenter]
            postNotificationName:TSAIChatDeviceSessionDidIgnoreDeviceRequestNotification
                          object:self];
        return;
    }
    // 耳机仓没有松手动作，静默即算说完；其余（超时、意图等待等）与 App 发起的畅聊一致
    TSAIChatConfig *config = [self sessionConfigForMode:TSAIChatConversationModeContinuous
                                             voiceInput:YES
                                     endsInputOnSilence:YES];
    // 路由直接固定为耳机仓（Opus / Opus），不依赖连接快照的时序；耳机仓播放不可用时由 SDK 自动回退
    config.audioRouteConfiguration = [TSAIAudioRouteConfiguration configurationWithInputChannel:TSAIAudioInputChannelOpus
                                                                                   outputChannel:TSAIAudioOutputChannelOpus
                                                                          routeUnavailablePolicy:TSAIAudioRouteUnavailablePolicyUseAutomaticRoute];
    config.enableVoiceOutput = YES;
    TSLog(@"[TSAIChatDeviceSessionCoordinator] device start: conversationMode=Continuous, input=Opus, output=Opus");
    self.pendingSessionConfig = config;
    [self beginSessionDeviceInitiated:YES];
}

/** 设备发起畅聊时把「AI 畅聊」线路的拾音 / 播放选为耳机仓：胶囊、选择面板与「重新开始」都与本次会话一致 */
- (void)selectCaseRouteForFlowLine {
    TSAIChatAudioPreference *preference =
        [TSAIChatAudioPreference preferenceForConversationMode:TSAIChatConversationModeContinuous];
    if (preference.input != TSAIChatAudioInputOptionDevice) {
        preference.input = TSAIChatAudioInputOptionDevice;
    }
    if (preference.output != TSAIChatAudioOutputOptionDevice) {
        preference.output = TSAIChatAudioOutputOptionDevice;
    }
}

/** 建立新对话，具体资格校验由 Assistant Adapter 在开始接口内完成 */
- (void)beginSessionDeviceInitiated:(BOOL)deviceInitiated {
    if (self.currentTaskId.length > 0 || self.missingTaskCompletionTimer) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] start ignored while the previous task is finishing");
        self.pendingSessionConfig = nil;
        return;
    }
    NSError *availabilityError = [self startAvailabilityError];
    if (!availabilityError) {
        [self bindAuthenticatedContext:[self currentAIContext]];
    }
    NSUInteger generation = 0;
    if (![self.sessionState beginDeviceStartWithGeneration:&generation]) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] duplicate start ignored: generation=%lu, phase=%ld",
              (unsigned long)self.sessionState.generation, (long)self.sessionState.phase);
        self.pendingSessionConfig = nil;
        return;
    }
    if (deviceInitiated) {
        // 设备发起已受理：AI 畅聊线路的拾音 / 播放同步选为耳机仓
        [self selectCaseRouteForFlowLine];
    }
    TSAIChatConfig *sessionConfig = self.pendingSessionConfig ?: [self.config copy];
    // 启动前把已知地名写进 initialPrompt：星芒只在会话 start 时读取位置上下文
    sessionConfig.initialPrompt =
        [TSAIChatIntentCoordinator initialPromptByAppendingLocationToPrompt:sessionConfig.initialPrompt];
    self.activeSessionConfig = sessionConfig;
    self.pendingSessionConfig = nil;
    self.currentTaskId = nil;
    self.lastReport = nil;
    self.lastError = nil;
    self.completionDelivered = NO;
    self.stopRequested = NO;
    self.authorizationTerminationError = nil;
    [self.missingTaskCompletionTimer invalidate];
    self.missingTaskCompletionTimer = nil;
    self.currentSessionDeviceInitiated = deviceInitiated;
    self.inputReady = NO;
    self.sessionBeginUptime = NSProcessInfo.processInfo.systemUptime;
    [self.mutableContentHistory removeAllObjects];
    [self.mutableEventHistory removeAllObjects];
    [self postPhaseDidChange];
    if (self.sessionState.generation != generation || self.completionDelivered) return;
    if (![self.sessionState canAcceptTaskForGeneration:generation]) {
        // 启动通知中同步取消，SDK 尚未受理，不会再有厂商回调。
        NSError *cancelled = [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeCancelled
            userInfo:@{NSLocalizedDescriptionKey: @"AI 对话启动已取消。"}];
        [self handleCompletionWithReport:nil error:cancelled generation:generation];
        return;
    }
    if (availabilityError) {
        [self handleCompletionWithReport:nil error:availabilityError generation:generation];
        return;
    }
    [self startCloudSessionForGeneration:generation];
}

/** 处理设备主动结束或中断 */
- (void)handleDeviceCloseWithOrigin:(TSAIChatDeviceSessionEndOrigin)origin {
    [self.sessionState markClosedByDeviceWithOrigin:origin];
    [self postPhaseDidChange];
    [self stopCurrentCloudTask];
}

#pragma mark - 私有方法 - 云端会话

/** 为指定设备请求启动云端会话 */
- (void)startCloudSessionForGeneration:(NSUInteger)generation {
    NSError *availabilityError = [self startAvailabilityError];
    if (availabilityError || !self.assistant || self.context != [self currentAIContext]) {
        NSError *error = availabilityError ?: [NSError errorWithDomain:TSAIErrorDomain
            code:TSAIErrorCodeProviderUnavailable
            userInfo:@{NSLocalizedDescriptionKey: @"AI 对话接口不可用，请稍后重试。"}];
        [self handleCompletionWithReport:nil error:error generation:generation];
        return;
    }
    TSAIChatConfig *chatConfig = self.activeSessionConfig ?: self.config ?: [TSAIChatConfig defaultConfig];
    id<TSAIAssistantInterface> assistant = self.assistant;
    __weak typeof(self) weakSelf = self;
    NSString *taskId = [assistant startChatWithConfig:chatConfig
                                            onContent:^(TSAIChatContent *content) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf handleContent:content generation:generation];
        });
    }
                                               onEvent:^(TSAIChatEvent *event) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf handleEvent:event generation:generation];
        });
    }
                                            completion:^(TSAIChatReport *report, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf handleCompletionWithReport:report
                                           error:error
                                      generation:generation];
        });
    }];

    // SDK 启动期间可能重入解绑并开始新任务，旧任务不得覆盖新标识或新增兜底计时器。
    if (self.sessionState.generation != generation || self.completionDelivered) {
        if (taskId.length) [assistant stopChatWithTaskId:taskId];
        return;
    }
    if (taskId.length == 0) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] empty taskId; awaiting original completion");
        self.missingTaskCompletionTimer = [NSTimer
            timerWithTimeInterval:kTSAIChatMissingTaskCompletionTimeout repeats:NO
            block:^(NSTimer *timer) {
                NSError *error = [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeInvalidResponse
                    userInfo:@{NSLocalizedDescriptionKey: @"AI 对话启动异常",
                               NSLocalizedRecoverySuggestionErrorKey: @"服务未返回任务或失败原因，请稍后重试。"}];
                [weakSelf handleCompletionWithReport:nil error:error generation:generation];
            }];
        [NSRunLoop.mainRunLoop addTimer:self.missingTaskCompletionTimer forMode:NSRunLoopCommonModes];
        return;
    }
    self.currentTaskId = taskId;
    if (![self.sessionState canAcceptTaskForGeneration:generation]) {
        [self stopCurrentCloudTask];
        TSLog(@"[TSAIChatDeviceSessionCoordinator] late task cancelled: generation=%lu",
              (unsigned long)generation);
        return;
    }
    TSLog(@"[TSAIChatDeviceSessionCoordinator] cloud task accepted: generation=%lu, taskId=%@",
          (unsigned long)generation, taskId);
}

/** 处理当前会话的流式内容 */
- (void)handleContent:(TSAIChatContent *)content generation:(NSUInteger)generation {
    if (![self isCurrentCallbackTaskId:content.taskId generation:generation]) {
        return;
    }
    if (content.contentType != TSAIChatContentTypeAudioChunk) {
        [self.mutableContentHistory addObject:content];
        [self trimHistoryIfNeeded:self.mutableContentHistory];
    }
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSAIChatDeviceSessionDidReceiveContentNotification
                      object:self
                    userInfo:@{TSAIChatDeviceSessionContentUserInfoKey: content}];
}

/** 处理当前会话的状态事件 */
- (void)handleEvent:(TSAIChatEvent *)event generation:(NSUInteger)generation {
    if (![self isCurrentCallbackTaskId:event.taskId generation:generation]) {
        return;
    }
    [self.mutableEventHistory addObject:event];
    [self trimHistoryIfNeeded:self.mutableEventHistory];

    switch (event.eventType) {
        case TSAIChatEventTypeSessionStarted:
            [self handleSessionStartedForGeneration:generation];
            break;
        case TSAIChatEventTypeInputReady:
            [self handleInputReadyEvent:event];
            break;
        case TSAIChatEventTypeAutoEnding:
            break;
        case TSAIChatEventTypeNetworkError:
            [self.sessionState markClosedByDeviceWithOrigin:
                TSAIChatDeviceSessionEndOriginRuntimeError];
            [self postPhaseDidChange];
            [self stopCurrentCloudTask];
            break;
        case TSAIChatEventTypeBleDisconnected:
            [self.sessionState markClosedByDeviceWithOrigin:
                TSAIChatDeviceSessionEndOriginBleDisconnected];
            [self postPhaseDidChange];
            [self stopCurrentCloudTask];
            break;
        default:
            break;
    }

    if (self.sessionState.generation != generation || self.completionDelivered) return;
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSAIChatDeviceSessionDidReceiveEventNotification
                      object:self
                    userInfo:@{TSAIChatDeviceSessionEventUserInfoKey: event}];
}

/** 在 Adapter 完成本地启动与设备同步后激活 Demo 会话 */
- (void)handleSessionStartedForGeneration:(NSUInteger)generation {
    if (![self.sessionState markAIStartedForGeneration:generation]) {
        TSLog(@"[TSAIChatDeviceSessionCoordinator] stale SessionStarted ignored: generation=%lu",
              (unsigned long)generation);
        return;
    }
    [self postPhaseDidChange];
    if (self.currentSessionDeviceInitiated && [self.sessionState canAcceptTaskForGeneration:generation]) {
        [[NSNotificationCenter defaultCenter]
            postNotificationName:TSAIChatDeviceSessionDidRequestPresentationNotification
                          object:self];
    }
}

/** 麦克风已开始出数据：记录状态（事件随后照常转发给页面） */
- (void)handleInputReadyEvent:(TSAIChatEvent *)event {
    self.inputReady = YES;
    TSLog(@"[TSAIChatDeviceSessionCoordinator] input ready: taskId=%@, sinceBegin=%.0f ms",
          event.taskId, (NSProcessInfo.processInfo.systemUptime - self.sessionBeginUptime) * 1000.0);
}

/** 处理云端会话最终完成 */
- (void)handleCompletionWithReport:(TSAIChatReport *)report
                             error:(NSError *)error
                        generation:(NSUInteger)generation {
    if (self.sessionState.generation != generation || self.completionDelivered) {
        return;
    }
    NSString *completionTaskId = report.taskId ?: self.currentTaskId;
    if (completionTaskId.length > 0 && self.currentTaskId.length > 0 &&
        ![completionTaskId isEqualToString:self.currentTaskId]) {
        return;
    }

    self.completionDelivered = YES;
    [self.missingTaskCompletionTimer invalidate];
    self.missingTaskCompletionTimer = nil;
    BOOL cancelled = [error.domain isEqualToString:TSAIErrorDomain] && error.code == TSAIErrorCodeCancelled;
    NSError *authorizationError = self.authorizationTerminationError;
    if (!authorizationError && (!error || cancelled) && self.context && self.context == [self currentAIContext]) {
        // SDK 完成可能早于 AppDelegate 转发鉴权通知，仍按本会话 Context 的真实状态收口。
        authorizationError = [self authorizationErrorForContext:self.context];
    }
    if (authorizationError && cancelled) {
        NSMutableDictionary *userInfo = [authorizationError.userInfo mutableCopy];
        userInfo[NSUnderlyingErrorKey] = error;
        error = [NSError errorWithDomain:authorizationError.domain code:authorizationError.code userInfo:userInfo];
    } else if (!error) {
        error = authorizationError;
    }
    self.authorizationTerminationError = nil;

    TSAIChatDeviceSessionEndOrigin origin =
        [self completionOriginForReport:report error:error];
    [self.sessionState markClosedByDeviceWithOrigin:origin];
    // 先提交完整终态再通知，避免通知内启动的新会话被旧状态覆盖。
    self.lastReport = report;
    self.lastError = error;
    self.currentTaskId = nil;
    self.activeSessionConfig = nil;
    self.inputReady = NO;
    NSMutableDictionary *userInfo = [NSMutableDictionary dictionary];
    if (report) {
        userInfo[TSAIChatDeviceSessionReportUserInfoKey] = report;
    }
    if (error) {
        userInfo[TSAIChatDeviceSessionErrorUserInfoKey] = error;
    }
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSAIChatDeviceSessionDidCompleteNotification
                      object:self
                    userInfo:userInfo];
    if (self.sessionState.generation == generation) [self postPhaseDidChange];
    TSLog(@"[TSAIChatDeviceSessionCoordinator] cloud task completed: "
          @"generation=%lu, endReason=%ld, error=%@",
          (unsigned long)generation, (long)report.endReason, error.localizedDescription);
}

/** 判断回调是否仍属于当前任务 */
- (BOOL)isCurrentCallbackTaskId:(NSString *)taskId generation:(NSUInteger)generation {
    if (self.sessionState.generation != generation || self.completionDelivered || self.authorizationTerminationError) {
        return NO;
    }
    if (taskId.length == 0 || self.currentTaskId.length == 0) {
        return NO;
    }
    return [taskId isEqualToString:self.currentTaskId];
}

/** 限制诊断历史条数 */
- (void)trimHistoryIfNeeded:(NSMutableArray *)history {
    if (history.count > kTSAIChatDeviceSessionMaximumHistoryCount) {
        [history removeObjectAtIndex:0];
    }
}

#pragma mark - 私有方法 - 清理与通知

// Context 脱离后不再依赖旧 Provider 回调。普通停止仍等待 SDK 给出真实结果。
- (void)detachContextForOrigin:(TSAIChatDeviceSessionEndOrigin)origin {
    self.bindingGeneration += 1;
    [self.assistant registerOnAIChatDeviceEvent:nil];
    NSUInteger generation = self.sessionState.generation;
    BOOL closing = self.activeSessionConfig && !self.completionDelivered;
    NSError *error = self.authorizationTerminationError ?: [self authorizationErrorForContext:self.context];
    [self.sessionState markClosedByDeviceWithOrigin:origin];
    [self stopCurrentCloudTask];
    self.context = nil;
    self.assistant = nil;
    if (!closing) return;
    if (!error) {
        error = [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeContextInactive
            userInfo:@{NSLocalizedDescriptionKey: @"当前 AI 会话已断开，请在重新连接后重试。"}];
    }
    [self handleCompletionWithReport:nil error:error generation:generation];
}

/** 停止当前云端任务 */
- (void)stopCurrentCloudTask {
    NSString *taskId = self.currentTaskId;
    if (taskId.length == 0 || !self.assistant || self.stopRequested) {
        return;
    }
    self.stopRequested = YES;
    TSLog(@"[TSAIChatDeviceSessionCoordinator] stop cloud task: taskId=%@", taskId);
    [self.assistant stopChatWithTaskId:taskId];
}

/** 根据最终报告计算终止来源 */
- (TSAIChatDeviceSessionEndOrigin)completionOriginForReport:(TSAIChatReport *)report
                                                     error:(NSError *)error {
    if (error) {
        return TSAIChatDeviceSessionEndOriginRuntimeError;
    }
    switch (report.endReason) {
        case TSAIChatEndReasonTimeout:
            return TSAIChatDeviceSessionEndOriginAutoTimeout;
        case TSAIChatEndReasonUserStop:
            return self.sessionState.origin == TSAIChatDeviceSessionEndOriginNone
                ? TSAIChatDeviceSessionEndOriginApp
                : self.sessionState.origin;
        case TSAIChatEndReasonCancelled:
        case TSAIChatEndReasonRoundCompleted:
        case TSAIChatEndReasonDialogExit:
            // 语音「退出对话」由 App 侧 SDK 结束，按 App 结束处理（会通知设备退出）
            return TSAIChatDeviceSessionEndOriginApp;
        case TSAIChatEndReasonError:
        case TSAIChatEndReasonUnknown:
        default:
            return TSAIChatDeviceSessionEndOriginRuntimeError;
    }
}

/** 发布当前阶段变化 */
- (void)postPhaseDidChange {
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSAIChatDeviceSessionDidChangeNotification
                      object:self
                    userInfo:@{
                        TSAIChatDeviceSessionPhaseUserInfoKey: @(self.sessionState.phase)
                    }];
}

@end
