//
//  TSFitNativeAudioTransport.m
//  TopStepComKit-Git_Example
//

#import "TSFitAudioProbe.h"

#if __has_include(<FitCloudKit/FitCloudKit.h>) && __has_include(<TopStepFitKit/TSFitAIEventSource.h>)
#import <FitCloudKit/FitCloudKit.h>
#import <TopStepFitKit/TSFitAIEventSource.h>

#import "TSAIAudioRecordSessionCoordinator.h"
#import "TSAIChatDeviceSessionCoordinator.h"
#import "TSAIQADeviceSessionCoordinator.h"
#import "TSDeviceCoordinator.h"

@interface TSFitNativeAudioTransport : NSObject <TSFitAudioTransport, TSFitAIEventListener>

// 状态机持有传输对象，反向不延长状态机生命周期。
@property (nonatomic, weak) TSFitAudioProbe *probe;
// 每段活动独立订阅 App 业务通知，禁止迟到通知停止下一段活动。
@property (atomic, strong) NSObject *activity;
// 在主线程冻结拾音代次，发布线程仅复制此快照。
@property (atomic, strong) NSNumber *observedCapture;
@end

@implementation TSFitAudioProbe (Native)

#pragma mark - 公开方法

// 全进程共享同一条原生指令链，页面退出不会丢失等待中的取消回执。
+ (TSFitAudioProbe *)sharedProbe {
    static TSFitAudioProbe *probe;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        TSFitNativeAudioTransport *transport = [[TSFitNativeAudioTransport alloc] init];
        probe = [[TSFitAudioProbe alloc] initWithTransport:transport];
        transport.probe = probe;
    });
    return probe;
}

@end

@implementation TSFitNativeAudioTransport

#pragma mark - 公开方法

// 仅面向已经完成初始化的 FIT 设备，其他平台不调用 FitCloudKit。
- (BOOL)ready {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    return snapshot.activeSDKType == eTSSDKTypeFIT && snapshot.isReady &&
        [FitCloudKit isConnected] && [FitCloudKit isDeviceReady];
}

// 播放能力独立于 AI 授权与拾音能力。
- (BOOL)playbackSupported {
    return self.ready && [FitCloudKit allConfig].firmware.allowOpusAudioPlayback;
}

// 同一设备重连也必须隔离上一轮数据。
- (NSUInteger)connectionGeneration {
    return [TSDeviceCoordinator sharedInstance].snapshot.connectionGeneration;
}

// 只在测试活动期间关注 App 业务抢占。原生问答监听范围更小，仅覆盖拾音。
- (void)setObserving:(BOOL)observing {
    NSNotificationCenter *center = [NSNotificationCenter defaultCenter];
    if (!observing) {
        self.activity = nil;
        [self detachCapture];
        [center removeObserver:self];
        return;
    }
    if (self.activity) { return; }
    self.activity = [[NSObject alloc] init];
    for (NSNotificationName name in @[TSAIChatDeviceSessionDidChangeNotification,
                                      TSAIAudioRecordSessionDidChangeNotification,
                                      TSAIQADeviceSessionDidChangeNotification]) {
        [center addObserver:self selector:@selector(businessDidChange:) name:name object:nil];
    }
}

// 设备首包可能早于启动回执，必须先完成监听再发命令。
- (void)startAsking:(TSFitProbeCompletion)completion {
    if (![self canStartWithCompletion:completion]) { return; }
    self.observedCapture = @(self.probe.captureGeneration);
    [[TSFitAIEventSource sharedInstance] addListener:self];
    FitCloudCompletionHandler reply = [self replyForCommand:@"设备拾音启动" completion:completion];
    [FitCloudKit startAIAskingVoiceSessionWithCompletion:^(BOOL success,
            FitCloudAIDeviceSideStartFailureReason reason, NSError *error) {
        if (!success && !error) {
            dispatch_async(dispatch_get_main_queue(), ^{
                completion(NO, [NSString stringWithFormat:@"设备拒绝拾音，原因码 %ld", (long)reason]);
            });
            return;
        }
        reply(success, error);
    }];
}

// 取消必须等待原生命令回执；场景退出和设备侧通知都不能替代它。
- (void)cancelAsking:(TSFitProbeCompletion)completion {
    [FitCloudKit cancelAIAskingVoiceSessionWithCompletion:
        [self replyForCommand:@"取消设备拾音" completion:completion]];
}

// 原生播放独立于问答，启动完成后才能写入数据。
- (void)startPlayback:(TSFitProbeCompletion)completion {
    [self detachCapture];
    if (![self canStartWithCompletion:completion]) { return; }
    if (!self.playbackSupported) {
        completion(NO, @"当前设备不支持 BLE 音频播放");
        return;
    }
    [FitCloudKit startPCMAudioPlaybackWithSampleRate:16000 channels:1 bitrate:32000
        completion:[self replyForCommand:@"设备播放启动" completion:completion]];
}

// 写入回执仅表示已接收。
- (void)appendPCM:(NSData *)pcm completion:(TSFitProbeCompletion)completion {
    [FitCloudKit appendPCMAudioData:pcm
        completion:[self replyForCommand:@"设备接收音频" completion:completion]];
}

// 等待设备确认播完。
- (void)finishPlayback:(TSFitProbeCompletion)completion {
    [FitCloudKit finishPCMAudioPlaybackWithCompletion:
        [self replyForCommand:@"设备播放结束" completion:completion]];
}

// 取消播放的回执与正常播完分开处理。
- (void)cancelPlayback:(TSFitProbeCompletion)completion {
    [FitCloudKit cancelPCMAudioPlaybackWithCompletion:
        [self replyForCommand:@"取消设备播放" completion:completion]];
}

#pragma mark - 私有方法

// 与页面可见性无关，暂停或正在收尾的录音也占用设备。
- (BOOL)businessActive {
    TSAIQADeviceSessionState state = [TSAIQADeviceSessionCoordinator sharedInstance].state;
    return [[TSAIChatDeviceSessionCoordinator sharedInstance] isSessionActive] ||
        [[TSAIAudioRecordSessionCoordinator sharedInstance].sessionState isActive] ||
        state == TSAIQADeviceSessionStatePreparing || state == TSAIQADeviceSessionStateListening ||
        state == TSAIQADeviceSessionStateAnswering || state == TSAIQADeviceSessionStateStopping;
}

// 拾音、直接播放和自动回放都要在发命令前复查。
- (BOOL)canStartWithCompletion:(TSFitProbeCompletion)completion {
    if (!self.ready) {
        completion(NO, @"请先连接已就绪的 FIT 设备");
        return NO;
    }
    [self setObserving:YES];
    if ([self businessActive]) {
        completion(NO, @"AI 对话、问答或录音正在使用设备");
        return NO;
    }
    return YES;
}

// 所有厂商回执统一交给主线程上的状态机处理。
- (FitCloudCompletionHandler)replyForCommand:(NSString *)command
                                 completion:(TSFitProbeCompletion)completion {
    return ^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (success && !error) {
                completion(YES, nil);
                return;
            }
            NSString *detail = error ? [NSString stringWithFormat:@"%@失败，%@（%ld）",
                command, error.localizedDescription, (long)error.code] :
                [command stringByAppendingString:@"失败"];
            completion(NO, detail);
        });
    };
}

// 注销前先使发布线程已投递但尚未执行的消息失效。
- (void)detachCapture {
    if (!self.observedCapture) { return; }
    self.observedCapture = nil;
    [[TSFitAIEventSource sharedInstance] removeListener:self];
}

// 事件源在发布线程同步回调，主线程签收时再验证拾音代次。
- (void)deliverCaptureEvent:(void (^)(TSFitAudioProbe *probe))event {
    NSNumber *generation = self.observedCapture;
    if (!generation) { return; }
    void (^deliver)(void) = ^{
        TSFitAudioProbe *probe = self.probe;
        if (self.observedCapture != generation || generation.unsignedIntegerValue != probe.captureGeneration) {
            return;
        }
        event(probe);
    };
    if (NSThread.isMainThread) deliver();
    else dispatch_async(dispatch_get_main_queue(), deliver);
}

#pragma mark - 事件回调

// 正常业务优先，停止测试时不接受或拒绝业务的设备请求。
- (void)businessDidChange:(NSNotification *)notification {
    NSObject *activity = self.activity;
    if (!activity) { return; }
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self.activity != activity || ![self businessActive]) { return; }
        [self.probe recordEvent:@"设备已被 AI 业务占用，停止音频测试"];
        [self.probe stop];
    });
}

// 只接收 FitKit 已归一化的增量，避免把完整结果重复追加。
- (void)fitAIEventSourceDidReceiveAIQuestionAnswerOpusData:(NSData *)opusData
                                                   pcmData:(NSData *)pcmData {
    if (!pcmData.length) { return; }
    NSData *packet = [pcmData copy];
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe receivePCM:packet];
    }];
}

// FitCloudKit 交付整段音频时已自然结束输入，FitKit 先派发剩余数据再派发此事件。
- (void)fitAIEventSourceDidStopAIQuestionAnswerVoice {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe captureEnded];
    }];
}

// 设备正常收尾仍可能补发尾帧，其他取消原因中断本轮。
- (void)fitAIEventSourceDidCancelAIQuestionAnswerWithReason:(FitCloudAIDeviceInterruptionReason)reason {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        if (reason == FitCloudAIDeviceInterruptionReasonNormal) {
            [probe captureFinishing];
            return;
        }
        [probe captureInterrupted:[NSString stringWithFormat:@"设备取消了拾音，原因码 %ld", (long)reason]];
    }];
}

// 设备主动请求退出业务会话。
- (void)fitAIEventSourceDidRequestExitAIQuestionAnswer {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe captureInterrupted:@"设备请求退出拾音"];
    }];
}

// 以下三个事件仅描述设备界面，不能据此判定拾音已启动或已完成。
- (void)fitAIEventSourceDidEnterAIQuestionAnswer {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe recordEvent:@"设备进入问答界面"];
    }];
}

// 设备退回上级界面。
- (void)fitAIEventSourceDidExitAIQuestionAnswer {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe recordEvent:@"设备退出问答界面"];
    }];
}

// 设备确认当前输入。
- (void)fitAIEventSourceDidConfirmAIQuestion {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe recordEvent:@"设备确认问答输入"];
    }];
}

// 连接以 Demo 的设备快照和原生就绪状态为准。
- (void)fitAIEventSourceDidConnectDeviceWithIdentifier:(NSString *)deviceIdentifier {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe connectionChanged];
    }];
}

// 在页面的连接通知到达前再次核对原生断开状态。
- (void)fitAIEventSourceDidDisconnectDevice {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe connectionChanged];
    }];
}

// 协议要求接收其他业务的通知，验证页不消费鉴权、聊天或录音数据。
- (void)fitAIEventSourceDidReceiveAuthenticationData:(NSData *)data {}
- (void)fitAIEventSourceDidReceiveChatSessionEvent:(TSFitAIChatSessionEvent)event {
    [self deliverCaptureEvent:^(TSFitAudioProbe *probe) {
        [probe recordEvent:[NSString stringWithFormat:@"收到设备 AI 对话事件码 %ld，请核对屏幕", (long)event]];
    }];
}
- (void)fitAIEventSourceDidReceiveChatOpusData:(NSData *)opusData pcmData:(NSData *)pcmData {}
- (void)fitAIEventSourceDidRequestStartAudioRecordingWithScene:(FitCloudAIAudioRecordingScene)scene
                                                   audioSource:(FitCloudAIAudioSource)audioSource {}
- (void)fitAIEventSourceDidRequestStopAudioRecordingWithScene:(FitCloudAIAudioRecordingScene)scene {}
- (void)fitAIEventSourceDidInterruptAudioRecordingWithScene:(FitCloudAIAudioRecordingScene)scene
                                                    reason:(FitCloudAIDeviceInterruptionReason)reason {}
- (void)fitAIEventSourceDidReceiveAudioRecordingOpusData:(NSData *)opusData pcmData:(NSData *)pcmData {}

@end

#else

@implementation TSFitAudioProbe (Native)

// 未集成 FIT 模块的 Demo 不触发任何设备操作。
+ (TSFitAudioProbe *)sharedProbe {
    return nil;
}

@end

#endif
