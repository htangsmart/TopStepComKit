//
//  TSFitAudioProbe.m
//  TopStepComKit-Git
//

#import "TSFitAudioProbe.h"

static const NSUInteger TSFitBytesPerSecond = 32000;
static const NSUInteger TSFitCaptureLimit = TSFitBytesPerSecond * 15;

typedef NS_ENUM(NSUInteger, TSFitProbePhase) {
    TSFitProbeIdle,
    TSFitProbeOpeningInput,
    TSFitProbeListening,
    TSFitProbeAwaitingRelease,
    TSFitProbeClosingInput,
    TSFitProbeOpeningOutput,
    TSFitProbeWriting,
    TSFitProbeDraining,
    TSFitProbeClosingOutput,
};

@interface TSFitAudioProbe ()
// 仅通过此对象访问设备，所有状态切换串行在主线程执行。
@property (nonatomic, strong) id<TSFitAudioTransport> transport;
// 连接、命令与音频事件的代次分别隔离断链、迟到回执与跨轮数据。
@property (nonatomic, assign) NSUInteger link;
@property (nonatomic, assign) NSUInteger command;
@property (atomic, assign, readwrite) NSUInteger captureGeneration;
// 当前阶段与操作提示。
@property (nonatomic, assign) TSFitProbePhase phase;
@property (nonatomic, copy, readwrite) NSString *statusText;
// 原始增量在松手时冻结，后续取消和迟到数据不再修改快照。
@property (nonatomic, strong) NSMutableData *input;
@property (nonatomic, copy, readwrite) NSData *capturedPCM;
// 启动未返回时也要记住用户已经松手或主动停止。
@property (nonatomic, assign) BOOL released;
@property (nonatomic, assign) BOOL stopping;
@property (nonatomic, assign) BOOL inputEnded;
// 设备发出正常停止通知后，整段结束事件可能稍后才到。
@property (nonatomic, assign) BOOL waitingForTail;
// 用单调时钟测量命令延迟，系统时间调整不影响结果。
@property (nonatomic, assign) NSTimeInterval releasedAt;
@end

@implementation TSFitAudioProbe

#pragma mark - 生命周期

// 只记录起始连接，不发出设备命令。
- (instancetype)initWithTransport:(id<TSFitAudioTransport>)transport {
    self = [super init];
    if (self) {
        _transport = transport;
        _link = transport.connectionGeneration;
        _capturedPCM = NSData.data;
        _autoReplay = YES;
        _statusText = @"待验证";
    }
    return self;
}

#pragma mark - 公开方法

// 纯播放与本轮回放使用同一个原生播放流程。
- (void)playSample:(NSData *)pcm {
    if (![self canStart]) return;
    [self startOutput:[pcm copy] source:@"独立播放"];
}

// 首包可能比启动回执先到，先准备接收缓冲区。
- (void)beginCapture {
    if (![self canStart]) return;
    self.captureGeneration++;
    self.capturedPCM = NSData.data;
    self.input = [NSMutableData data];
    self.inputEnded = NO;
    self.waitingForTail = NO;
    self.released = NO;
    self.stopping = NO;
    [self setPhase:TSFitProbeOpeningInput message:@"请求 AIAsking 拾音"];
    [self observe:YES];
    NSUInteger generation = self.captureGeneration;
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 15 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        TSFitAudioProbe *probe = weakSelf;
        if (generation == probe.captureGeneration && [probe inputActive] && !probe.released && !probe.stopping) {
            [probe recordEvent:@"达到 15 秒上限，停止采集"];
            [probe stop];
        }
    });
    [self.transport startAsking:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        if (!success) {
            probe.capturedPCM = NSData.data;
            [probe end:@"拾音启动失败"];
        } else if (probe.inputEnded) {
            [probe inputClosed];
        } else if (probe.waitingForTail) {
            [probe setPhase:TSFitProbeListening message:@"正常停止，等待尾帧"];
        } else if (probe.released || probe.stopping) {
            [probe closeInput];
        } else {
            [probe setPhase:TSFitProbeListening message:@"设备已确认拾音，松手结束"];
        }
    }]];
}

// 松手立即封口。尚在握手时等启动成功后再取消，不能取消其他所有者。
- (void)releaseCapture {
    if (![self inputActive] || self.released || self.stopping || ![self sameLink]) return;
    self.releasedAt = NSProcessInfo.processInfo.systemUptime;
    self.released = YES;
    self.capturedPCM = self.input;
    self.input = nil;
    [self recordEvent:[NSString stringWithFormat:@"松手封存 %lu B（%.3f 秒）",
                       (unsigned long)self.capturedBytes, self.capturedBytes / (double)TSFitBytesPerSecond]];
    if (self.waitingForTail) {
        [self recordEvent:@"已封存，等上行结束，不再接收尾帧"];
    } else if (self.phase == TSFitProbeAwaitingRelease) {
        [self inputClosed];
    } else if (self.phase == TSFitProbeListening) {
        [self closeInput];
    } else {
        [self recordEvent:@"等待拾音启动回执，随后释放"];
    }
}

// 只接收本轮、松手前的完整采样点，限制长按造成的内存增长。
- (void)receivePCM:(NSData *)pcm {
    if (!self.input || self.inputEnded || self.released || self.stopping || !pcm.length || ![self sameLink]) return;
    if (pcm.length % sizeof(int16_t) != 0 || pcm.length > TSFitCaptureLimit - self.input.length) {
        [self recordEvent:@"PCM 格式异常或超过 15 秒，停止验证"];
        [self stop];
        return;
    }
    BOOL first = !self.input.length;
    NSUInteger previous = self.input.length;
    [self.input appendData:pcm];
    if (first) {
        [self recordEvent:@"收到第一包 PCM"];
    } else if (self.onUpdate && previous / 3200 != self.input.length / 3200) {
        self.onUpdate(nil);
    }
}

// 对齐 FitKit 保留 3 秒尾帧的规则，仍以松手为本轮音频截点。
- (void)captureFinishing {
    if (![self inputActive] || self.waitingForTail || self.inputEnded || ![self sameLink]) return;
    self.waitingForTail = YES;
    [self recordEvent:@"收到正常停止，等待上行结束"];
    if (self.phase == TSFitProbeListening) [self setPhase:TSFitProbeListening message:@"等待设备尾帧"];
    NSUInteger generation = self.captureGeneration;
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        TSFitAudioProbe *probe = weakSelf;
        if (generation != probe.captureGeneration || !probe.waitingForTail || ![probe sameLink]) return;
        probe.waitingForTail = NO;
        [probe captureInterrupted:@"等待上行结束超时，禁止自动回放"];
    });
}

// 自然结束和主动取消回执是两个不同事件。取消已发出时不抢先启动播放。
- (void)captureEnded {
    if (![self inputActive] || self.inputEnded || ![self sameLink]) return;
    self.waitingForTail = NO;
    self.inputEnded = YES;
    [self recordEvent:@"设备上报上行结束"];
    if (self.phase == TSFitProbeListening) [self inputClosed];
}

// 设备中断不算成功，不能自动回放。
- (void)captureInterrupted:(NSString *)reason {
    if (![self inputActive] && self.phase != TSFitProbeClosingInput) return;
    [self recordEvent:reason];
    self.stopping = YES;
    if (self.phase != TSFitProbeClosingInput) [self end:@"设备已中断拾音"];
}

// 不允许使用前一台设备的音频。
- (void)replay {
    if ([self canStart]) [self startOutput:self.capturedPCM source:@"手动重播"];
}

// 只有已经取得通道的阶段才能发取消，重复调用不重复下发。
- (void)stop {
    if (!self.busy || ![self sameLink] || self.stopping) return;
    self.stopping = YES;
    [self recordEvent:@"停止本次验证，禁止自动回放"];
    switch (self.phase) {
        case TSFitProbeListening:
            if (!self.waitingForTail) [self closeInput];
            break;
        case TSFitProbeAwaitingRelease: [self end:@"已停止"]; break;
        case TSFitProbeWriting:
        case TSFitProbeDraining: [self closeOutput]; break;
        default: break;
    }
}

// 断开或换代作废所有回执，不能把取消发到下一台设备。
- (void)connectionChanged {
    NSUInteger current = self.transport.connectionGeneration;
    if (current != self.link || (!self.ready && (self.busy || self.capturedBytes))) {
        self.link = current;
        self.capturedPCM = NSData.data;
        [self end:@"连接已改变，已清除采集内容"];
    } else if (self.onUpdate) {
        self.onUpdate(nil);
    }
}

// 页面退出时停止并立即释放音频，即使设备还在握手。
- (void)discardAudio {
    [self stop];
    self.input = nil;
    self.capturedPCM = NSData.data;
    if (self.onUpdate) self.onUpdate(nil);
}

// 诊断记录由页面持有，不写入业务日志。
- (void)recordEvent:(NSString *)event {
    if (self.onUpdate) self.onUpdate(event);
}

#pragma mark - 私有方法

// 仅验证期间订阅，页面退出或操作完成后解除。
- (void)observe:(BOOL)enabled {
    if ([self.transport respondsToSelector:@selector(setObserving:)]) {
        [self.transport setObserving:enabled];
    }
}

// 同一时刻只允许一个命令，令牌在回执被消费时立即失效。
- (void)setPhase:(TSFitProbePhase)phase message:(NSString *)message {
    self.command++;
    self.phase = phase;
    self.statusText = message;
    [self recordEvent:message];
}

// 结束时保留已经封存的音频，允许人工复核。
- (void)end:(NSString *)message {
    self.captureGeneration++;
    self.input = nil;
    self.stopping = NO;
    self.releasedAt = 0;
    [self observe:NO];
    [self setPhase:TSFitProbeIdle message:message];
}

// 初始化前检测换机，避免把缓存带给下一台设备。
- (BOOL)canStart {
    return [self sameLink] && !self.busy;
}

// 除通知外，每次实际发送前再检查连接代次。
- (BOOL)sameLink {
    if (self.ready && self.link == self.transport.connectionGeneration) return YES;
    [self connectionChanged];
    return NO;
}

// 只处理本命令的回执。超时不能冒充成功或释放全局通道，迟到的启动成功仍须取消。
- (TSFitProbeCompletion)reply:(void (^)(TSFitAudioProbe *, BOOL))continuation {
    NSUInteger serial = self.command;
    __weak typeof(self) weakSelf = self;
    NSTimeInterval timeout = (self.phase == TSFitProbeDraining || self.phase == TSFitProbeWriting) ? 30 : 10;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(timeout * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        TSFitAudioProbe *probe = weakSelf;
        if (!probe || probe.command != serial || ![probe sameLink]) return;
        [probe stop];
        if (probe.command == serial) {
            probe.statusText = @"回执超时，等待设备确认或断开重连";
            [probe recordEvent:probe.statusText];
        }
    });
    return ^(BOOL success, NSString *detail) {
        TSFitAudioProbe *probe = weakSelf;
        if (!probe || probe.command != serial || ![probe sameLink]) return;
        probe.command++;
        [probe recordEvent:[NSString stringWithFormat:@"%@ · %@%@",
                            probe.statusText, success ? @"成功" : @"失败", detail.length ? [@" " stringByAppendingString:detail] : @""]];
        continuation(probe, success);
    };
}

// 包含设备已自然结束、仍在等待手指抬起的阶段。
- (BOOL)inputActive {
    return self.phase == TSFitProbeOpeningInput || self.phase == TSFitProbeListening || self.phase == TSFitProbeAwaitingRelease;
}

// 按下期间设备已自然结束，不应再次下发取消。
- (void)inputClosed {
    if (self.stopping) {
        [self end:@"已停止拾音"];
    } else if (!self.released) {
        [self setPhase:TSFitProbeAwaitingRelease message:@"上行已结束，请松手"];
    } else if (!self.capturedBytes) {
        [self end:@"松手前未收到 PCM，未播放"];
    } else if (!self.autoReplay || !self.playbackSupported) {
        [self end:@"已保留录音，可手动重播"];
    } else {
        [self startOutput:self.capturedPCM source:@"松手回放"];
    }
}

// 取消失败也保留快照，但禁止自动播放。
- (void)closeInput {
    [self setPhase:TSFitProbeClosingInput message:@"取消 AIAsking"];
    [self.transport cancelAsking:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        if (success) [probe inputClosed];
        else [probe end:@"取消失败，未自动播放，请检查设备状态"];
    }]];
}

// 原生 start、append、finish 各自的回执须分别记录。
- (void)startOutput:(NSData *)pcm source:(NSString *)source {
    if (!self.playbackSupported || !pcm.length || pcm.length % sizeof(int16_t) || pcm.length > TSFitCaptureLimit) {
        [self end:self.playbackSupported ? @"没有可播放的有效 PCM" : @"设备未声明独立播放能力"];
        return;
    }
    self.stopping = NO;
    [self observe:YES];
    NSString *delay = self.releasedAt > 0 ? [NSString stringWithFormat:@"，松手后 %.0f ms",
                       (NSProcessInfo.processInfo.systemUptime - self.releasedAt) * 1000] : @"";
    [self setPhase:TSFitProbeOpeningOutput message:[NSString stringWithFormat:@"%@ · 开始播放 %lu B%@",
                                                    source, (unsigned long)pcm.length, delay]];
    [self.transport startPlayback:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        if (!success) [probe end:@"设备播放启动失败"];
        else if (probe.stopping) [probe closeOutput];
        else [probe append:pcm];
    }]];
}

// 入队成功不能当作实际播放结束。
- (void)append:(NSData *)pcm {
    [self setPhase:TSFitProbeWriting message:@"提交 PCM"];
    [self.transport appendPCM:pcm completion:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        if (success) [probe finish];
        else [probe closeOutput];
    }]];
}

// 结束命令由设备确认后才能开始下一轮。
- (void)finish {
    [self setPhase:TSFitProbeDraining message:@"等待播放结束"];
    [self.transport finishPlayback:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        [probe end:success ? @"设备已确认播放结束" : @"播放结束未获确认，请检查设备状态"];
    }]];
}

// 主动停止和提交失败均等待原生取消回执。
- (void)closeOutput {
    [self setPhase:TSFitProbeClosingOutput message:@"取消播放"];
    [self.transport cancelPlayback:[self reply:^(TSFitAudioProbe *probe, BOOL success) {
        [probe end:success ? @"播放已取消" : @"取消播放失败，请检查设备状态"];
    }]];
}

#pragma mark - 属性

- (BOOL)busy { return self.phase != TSFitProbeIdle; }
- (BOOL)ready { return self.transport.ready; }
- (BOOL)playbackSupported { return self.ready && self.transport.playbackSupported; }
- (NSUInteger)capturedBytes { return self.input ? self.input.length : self.capturedPCM.length; }

@end
