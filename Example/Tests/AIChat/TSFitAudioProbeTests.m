//
//  TSFitAudioProbeTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import <AVFoundation/AVFoundation.h>
#import "../../TopStepComKit-Git/Source/Device/AIKit/FitAudioProbe/TSFitAudioProbeVC.h"

#import "../../TopStepComKit-Git/Source/Device/AIKit/FitAudioProbe/TSFitAudioProbe.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/FitAudioProbe/TSFitAudioSample.h"

// 只替代设备传输层，按需投递回执，不连接真机或启动系统音频。
@interface TSFitProbeTestTransport : NSObject <TSFitAudioTransport>
@property (nonatomic, assign) BOOL ready;
@property (nonatomic, assign) BOOL playbackSupported;
@property (nonatomic, assign) NSUInteger connectionGeneration;
// 模拟传输层在方法返回前同步回调。
@property (nonatomic, assign) BOOL immediate;
// 保留完整的命令顺序、数据快照和待投递的回执。
@property (nonatomic, strong) NSMutableArray<NSString *> *commands;
@property (nonatomic, strong) NSMutableArray<NSData *> *payloads;
@property (nonatomic, strong) NSMutableDictionary<NSString *, TSFitProbeCompletion> *pending;
@end

@implementation TSFitProbeTestTransport

#pragma mark - 生命周期

// 默认连接一台支持播放的设备。
- (instancetype)init {
    self = [super init];
    if (self) {
        _ready = YES;
        _playbackSupported = YES;
        _connectionGeneration = 1;
        _commands = [NSMutableArray array];
        _payloads = [NSMutableArray array];
        _pending = [NSMutableDictionary dictionary];
    }
    return self;
}

#pragma mark - 私有方法

// 先记录命令，再回调，便于检查回调内重入的完整时序。
- (void)record:(NSString *)command completion:(TSFitProbeCompletion)completion {
    [self.commands addObject:command];
    if (self.immediate) {
        completion(YES, nil);
    } else {
        self.pending[command] = [completion copy];
    }
}

#pragma mark - TSFitAudioTransport

- (void)startAsking:(TSFitProbeCompletion)completion {
    [self record:@"ask" completion:completion];
}

- (void)cancelAsking:(TSFitProbeCompletion)completion {
    [self record:@"cancelAsk" completion:completion];
}

- (void)startPlayback:(TSFitProbeCompletion)completion {
    [self record:@"play" completion:completion];
}

- (void)appendPCM:(NSData *)pcm completion:(TSFitProbeCompletion)completion {
    [self.payloads addObject:[pcm copy]];
    [self record:@"append" completion:completion];
}

- (void)finishPlayback:(TSFitProbeCompletion)completion {
    [self record:@"finish" completion:completion];
}

- (void)cancelPlayback:(TSFitProbeCompletion)completion {
    [self record:@"cancelPlay" completion:completion];
}

@end

@interface TSFitAudioProbeTests : XCTestCase
@property (nonatomic, strong) TSFitProbeTestTransport *transport;
@property (nonatomic, strong) TSFitAudioProbe *probe;
// 固定的 16 位二进制标记，用于区分先后数据包。
@property (nonatomic, copy) NSData *firstPacket;
@property (nonatomic, copy) NSData *secondPacket;
@end

@implementation TSFitAudioProbeTests

#pragma mark - 生命周期

- (void)setUp {
    [super setUp];
    XCTAssertTrue(NSThread.isMainThread);
    self.transport = [[TSFitProbeTestTransport alloc] init];
    self.probe = [[TSFitAudioProbe alloc] initWithTransport:self.transport];
    const uint16_t first[] = {0x0102, 0x0304};
    const uint16_t second[] = {0x0506, 0x0708};
    self.firstPacket = [NSData dataWithBytes:first length:sizeof(first)];
    self.secondPacket = [NSData dataWithBytes:second length:sizeof(second)];
}

- (void)tearDown {
    [self.transport.pending removeAllObjects];
    self.probe = nil;
    self.transport = nil;
    [super tearDown];
}

#pragma mark - 私有方法

// 缺少预期回执时直接报告对应命令，避免空 block 造成测试进程崩溃。
- (void)replyTo:(NSString *)command success:(BOOL)success {
    TSFitProbeCompletion reply = self.transport.pending[command];
    XCTAssertNotNil(reply, @"没有等待 %@ 回执，实际命令 %@", command, self.transport.commands);
    [self.transport.pending removeObjectForKey:command];
    if (reply) reply(success, success ? nil : @"设备拒绝请求");
}

#pragma mark - 纯播放

// 每一步都等上一步回执，忙碌时重复操作不得替换内容或另开会话。
- (void)testSampleRequiresEveryAcknowledgementAndRejectsConcurrentRequests {
    [self.probe playSample:self.firstPacket];
    [self.probe playSample:self.secondPacket];
    [self.probe beginCapture];
    [self.probe replay];
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"play"]));
    [self replyTo:@"play" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"append"]));
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    [self replyTo:@"append" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"append", @"finish"]));
    XCTAssertTrue(self.probe.busy);
    [self replyTo:@"finish" success:YES];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.probe.capturedPCM.length, 0u);
}

// 离线、没有播放能力或没有内容均不应触发播放命令。
- (void)testUnavailablePlaybackAndEmptyInputsDoNotTouchTransport {
    self.transport.ready = NO;
    [self.probe playSample:self.firstPacket];
    [self.probe beginCapture];
    self.transport.ready = YES;
    self.transport.playbackSupported = NO;
    [self.probe playSample:self.firstPacket];
    self.transport.playbackSupported = YES;
    [self.probe playSample:NSData.data];
    [self.probe replay];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.transport.commands.count, 0u);
}

// 开始播放失败后不继续写入，下一次请求仍可同步完成。
- (void)testFailedPlaybackStartLeavesNoPayloadAndAllowsRetry {
    [self.probe playSample:self.firstPacket];
    [self replyTo:@"play" success:NO];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.transport.payloads.count, 0u);
    self.transport.immediate = YES;
    [self.probe playSample:self.secondPacket];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.secondPacket]));
    XCTAssertEqualObjects(self.transport.commands.lastObject, @"finish");
    XCTAssertFalse(self.probe.busy);
}

// 写入期间停止只发一次取消。新一轮开始后收到上轮写入成功，也不能提交结束命令。
- (void)testStopDuringAppendIgnoresOldAcknowledgementInNextPlayback {
    [self.probe playSample:self.firstPacket];
    [self replyTo:@"play" success:YES];
    TSFitProbeCompletion lateAppend = self.transport.pending[@"append"];
    XCTAssertNotNil(lateAppend);
    [self.probe stop];
    [self.probe stop];
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"append", @"cancelPlay"]));
    [self replyTo:@"cancelPlay" success:YES];
    XCTAssertFalse(self.probe.busy);
    [self.probe playSample:self.secondPacket];
    [self replyTo:@"play" success:YES];
    if (lateAppend) lateAppend(YES, nil);
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"append", @"cancelPlay", @"play", @"append"]));
    [self replyTo:@"append" success:YES];
    [self replyTo:@"finish" success:YES];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket, self.secondPacket]));
    XCTAssertFalse(self.probe.busy);
}

#pragma mark - 按住拾音与回放

// 松手封口，取消成功后才能自动回放，后续手动重播也只能读到本轮封口前的内容。
- (void)testReleaseFreezesPacketsAndReplaysOnlyAfterCancelAcknowledgement {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe beginCapture];
    [self.probe playSample:self.secondPacket];
    [self.probe receivePCM:self.secondPacket];
    [self.probe releaseCapture];
    [self.probe releaseCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe replay];
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    NSMutableData *expected = [self.firstPacket mutableCopy];
    [expected appendData:self.secondPacket];
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk", @"play"]));
    [self replyTo:@"play" success:YES];
    [self replyTo:@"append" success:YES];
    [self replyTo:@"finish" success:YES];
    XCTAssertEqualObjects(self.probe.capturedPCM, expected);
    XCTAssertFalse(self.probe.busy);
    self.transport.immediate = YES;
    [self.probe replay];
    XCTAssertEqualObjects(self.transport.payloads, (@[expected, expected]));
    XCTAssertFalse(self.probe.busy);
}

// 真机可能先上报首包再返回启动成功。早松手不能跳过启动或取消回执。
- (void)testReleaseBeforeStartKeepsOnlyPacketsBeforeRelease {
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self.probe receivePCM:self.secondPacket];
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    [self replyTo:@"ask" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    self.transport.immediate = YES;
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk", @"play", @"append", @"finish"]));
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 设备自然结束已经释放询问通道，仍须等用户松手才回放，且不再发送取消。
- (void)testNaturalEndWhileHeldWaitsForReleaseWithoutCancelling {
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe captureEnded];
    [self.probe receivePCM:self.secondPacket];
    [self.probe replay];
    [self.probe playSample:self.secondPacket];
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    [self.probe releaseCapture];
    [self.probe releaseCapture];
    [self.probe captureEnded];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"play", @"append", @"finish"]));
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 首包未到即松手，之后的上行不能用于回放。
- (void)testEmptyCaptureDoesNotPlayLatePackets {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe releaseCapture];
    [self.probe receivePCM:self.secondPacket];
    [self replyTo:@"cancelAsk" success:YES];
    [self.probe replay];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertEqual(self.probe.capturedPCM.length, 0u);
    XCTAssertFalse(self.probe.busy);
}

// 启动失败不能继续取消或播放，不把失败轮的内容带入下一轮。
- (void)testRejectedCaptureAfterEarlyReleaseDoesNotLeakIntoRetry {
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self replyTo:@"ask" success:NO];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.secondPacket];
    [self.probe releaseCapture];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.secondPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 设备拒绝取消时不能启动自动回放，即使稍后收到自然结束通知。
- (void)testRejectedCancellationNeverStartsAutomaticPlayback {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self replyTo:@"cancelAsk" success:NO];
    [self.probe captureEnded];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertEqual(self.transport.payloads.count, 0u);
    XCTAssertFalse(self.probe.busy);
}

// 明确停止和松手提交语义不同，停止后再收到手势抬起也不自动播放。
- (void)testStopDuringCaptureCancelsWithoutAutomaticPlayback {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe stop];
    [self.probe releaseCapture];
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertFalse(self.probe.busy);
}

#pragma mark - 断链与跨轮恢复

// 断开时取消尚未回执。重连后同样处于等待取消阶段，旧回执不能误放行新轮次。
- (void)testOldCancellationCannotStartPlaybackOnReconnectedDevice {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    TSFitProbeCompletion oldCancellation = self.transport.pending[@"cancelAsk"];
    XCTAssertNotNil(oldCancellation);
    self.transport.ready = NO;
    [self.probe connectionChanged];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.probe.capturedPCM.length, 0u);
    self.transport.connectionGeneration += 1;
    self.transport.ready = YES;
    [self.probe connectionChanged];
    [self.probe replay];
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.secondPacket];
    [self.probe releaseCapture];
    if (oldCancellation) oldCancellation(YES, nil);
    XCTAssertTrue(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk", @"ask", @"cancelAsk"]));
    self.transport.immediate = YES;
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.secondPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 两次通知都显示已连接，但换代后旧回放缓存不可再投递给新设备。
- (void)testDeviceReplacementClearsCompletedCaptureEvenWhenReadyStaysTrue {
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    XCTAssertEqualObjects(self.probe.capturedPCM, self.firstPacket);
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    NSUInteger commandCount = self.transport.commands.count;
    self.transport.connectionGeneration += 1;
    [self.probe connectionChanged];
    [self.probe replay];
    XCTAssertEqual(self.probe.capturedPCM.length, 0u);
    XCTAssertEqual(self.transport.commands.count, commandCount);
    XCTAssertFalse(self.probe.busy);
}

// 新设备刚开始播放，旧设备的播放成功回执不能写入任何数据。
- (void)testReplacedDeviceStartReplyCannotAppendToNewPlayback {
    [self.probe playSample:self.firstPacket];
    TSFitProbeCompletion oldStart = self.transport.pending[@"play"];
    XCTAssertNotNil(oldStart);
    self.transport.connectionGeneration += 1;
    [self.probe connectionChanged];
    XCTAssertFalse(self.probe.busy);
    [self.probe playSample:self.secondPacket];
    if (oldStart) oldStart(YES, nil);
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"play"]));
    XCTAssertTrue(self.probe.busy);
    self.transport.immediate = YES;
    [self replyTo:@"play" success:YES];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.secondPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 旧设备断开后的上行与启动成功无法唤醒已经结束的拾音。
- (void)testDisconnectDuringEarlyReleaseDropsLateStartAndIncomingPackets {
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    self.transport.ready = NO;
    [self.probe connectionChanged];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.secondPacket];
    [self.probe captureEnded];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    XCTAssertEqual(self.probe.capturedPCM.length, 0u);
    XCTAssertFalse(self.probe.busy);
}

// 只拾音模式保留数据，不主动开启播放通道。
- (void)testCaptureOnlyCanReplayLaterAndDropSnapshotOnExit {
    self.transport.immediate = YES;
    self.probe.autoReplay = NO;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertEqualObjects(self.probe.capturedPCM, self.firstPacket);
    [self.probe replay];
    [self.probe discardAudio];
    [self.probe replay];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.probe.capturedBytes, 0u);
}

// 退出发生在握手期间，只在成功取得通道后才发出一次取消。
- (void)testExitWhileOpeningInputCancelsOnlyAfterOwnership {
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self.probe discardAudio];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    [self replyTo:@"ask" success:YES];
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertEqual(self.probe.capturedBytes, 0u);
    XCTAssertFalse(self.probe.busy);
}

// 等待播放启动时的停止不能影响外部已有的播放。
- (void)testStopWhileOpeningOutputCancelsOnlySuccessfulStart {
    [self.probe playSample:self.firstPacket];
    [self.probe stop];
    [self replyTo:@"play" success:NO];
    [self.probe playSample:self.secondPacket];
    [self.probe stop];
    [self replyTo:@"play" success:YES];
    [self replyTo:@"cancelPlay" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"play", @"cancelPlay"]));
    XCTAssertEqual(self.transport.payloads.count, 0u);
    XCTAssertFalse(self.probe.busy);
}

// 设备中止与正常结束的结果不同。
- (void)testInterruptionDoesNotReplay {
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe captureInterrupted:@"设备退出"];
    [self.probe releaseCapture];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    XCTAssertEqual(self.probe.capturedBytes, 0u);
}

// 取消期间收到设备退出不能绕过取消回执或自动开播。
- (void)testInterruptionWhileClosingKeepsCancellationLock {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self.probe captureInterrupted:@"设备中断"];
    [self.probe replay];
    XCTAssertTrue(self.probe.busy);
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertEqualObjects(self.probe.capturedPCM, self.firstPacket);
    XCTAssertFalse(self.probe.busy);
}

// 写入失败走取消，期间拒绝其他命令，不能继续 finish。
- (void)testAppendFailureRequiresCancellationAcknowledgement {
    [self.probe playSample:self.firstPacket];
    [self replyTo:@"play" success:YES];
    [self replyTo:@"append" success:NO];
    [self.probe beginCapture];
    XCTAssertTrue(self.probe.busy);
    [self replyTo:@"cancelPlay" success:YES];
    XCTAssertEqualObjects(self.transport.commands, (@[@"play", @"append", @"cancelPlay"]));
    XCTAssertFalse(self.probe.busy);
}

// 同一连接的连续两轮既不拼接上轮数据，也不复用本地样本。
- (void)testSampleBetweenTwoRendersKeepsLatestCaptureIndependent {
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self.probe playSample:self.secondPacket];
    [self.probe replay];
    [self.probe beginCapture];
    [self.probe receivePCM:self.secondPacket];
    [self.probe releaseCapture];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket, self.secondPacket, self.firstPacket, self.secondPacket]));
    XCTAssertEqualObjects(self.probe.capturedPCM, self.secondPacket);
}

// 文件导入仅验证二进制边界，不执行任何音频播放。
- (void)testRawImportIsByteExactAndRejectsEmptyOddOrOversizedFiles {
    NSURL *url = [[NSURL fileURLWithPath:NSTemporaryDirectory()] URLByAppendingPathComponent:
                  [NSUUID.UUID.UUIDString stringByAppendingPathExtension:@"pcm"]];
    @try {
        XCTAssertTrue([self.firstPacket writeToURL:url atomically:YES]);
        NSError *failure = nil;
        XCTAssertEqualObjects([TSFitAudioSample readPCMFromURL:url error:&failure], self.firstPacket);
        XCTAssertNil(failure);
        for (NSNumber *size in @[@0, @3, @480002]) {
            XCTAssertTrue([[NSMutableData dataWithLength:size.unsignedIntegerValue] writeToURL:url atomically:YES]);
            failure = nil;
            XCTAssertNil([TSFitAudioSample readPCMFromURL:url error:&failure]);
            XCTAssertTrue(failure.localizedDescription.length > 0);
        }
    } @finally {
        [NSFileManager.defaultManager removeItemAtURL:url error:nil];
    }
}

// 设备正常停止后可接收尾帧，松手封口后仅等结束事件。
- (void)testNormalStopBeforeReleasePreservesOnlyPreReleaseTail {
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe captureFinishing];
    [self.probe receivePCM:self.secondPacket];
    [self.probe releaseCapture];
    [self.probe receivePCM:self.secondPacket];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask"]));
    [self.probe captureEnded];
    NSMutableData *expected = self.firstPacket.mutableCopy;
    [expected appendData:self.secondPacket];
    XCTAssertEqualObjects(self.transport.payloads, (@[expected]));
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"play", @"append", @"finish"]));
    XCTAssertFalse(self.probe.busy);
}

// 如果是 App 先发取消，正常停止通知不能提前解锁或吞掉本轮回放。
- (void)testNormalStopDuringCancellationStillRequiresNativeAck {
    [self.probe beginCapture];
    [self replyTo:@"ask" success:YES];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    [self.probe captureFinishing];
    [self.probe captureEnded];
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    self.transport.immediate = YES;
    [self replyTo:@"cancelAsk" success:YES];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    XCTAssertFalse(self.probe.busy);
}

// 固件未声明独立播放能力时仍能单独验证拾音。
- (void)testCaptureWithoutPlaybackCapability {
    self.transport.playbackSupported = NO;
    self.transport.immediate = YES;
    [self.probe beginCapture];
    [self.probe receivePCM:self.firstPacket];
    [self.probe releaseCapture];
    XCTAssertEqualObjects(self.probe.capturedPCM, self.firstPacket);
    XCTAssertEqualObjects(self.transport.commands, (@[@"ask", @"cancelAsk"]));
    XCTAssertFalse(self.probe.busy);
}

// 使用全零缓冲验证声道和采样率转换，不采集或播放任何声音。
- (void)testSilentStereoWAVImportsAsMonoWithSameDuration {
    NSURL *url = [[NSURL fileURLWithPath:NSTemporaryDirectory()] URLByAppendingPathComponent:
                  [NSUUID.UUID.UUIDString stringByAppendingPathExtension:@"wav"]];
    @try {
        @autoreleasepool {
            AVAudioFormat *format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:48000 channels:2];
            AVAudioPCMBuffer *silence = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:4800];
            silence.frameLength = silence.frameCapacity;
            for (NSUInteger channel = 0; channel < format.channelCount; channel++) {
                memset(silence.floatChannelData[channel], 0, silence.frameLength * sizeof(float));
            }
            NSError *error = nil;
            NSMutableDictionary *settings = format.settings.mutableCopy;
            settings[AVLinearPCMIsNonInterleaved] = @NO;
            AVAudioFile *writer = [[AVAudioFile alloc] initForWriting:url settings:settings error:&error];
            XCTAssertTrue([writer writeFromBuffer:silence error:&error]);
            XCTAssertNil(error);
        }
        NSError *error = nil;
        NSData *converted = [TSFitAudioSample readPCMFromURL:url error:&error];
        XCTAssertNil(error);
        XCTAssertEqualObjects(converted, [NSMutableData dataWithLength:3200]);
    } @finally {
        [NSFileManager.defaultManager removeItemAtURL:url error:nil];
    }
}

// 通过实际按钮驱动假设备，校验按住时按钮仍可收到松手、取消及退出。
- (void)testPageHandlesPressReleaseCancellationAndExit {
    self.transport.immediate = YES;
    TSFitAudioProbeVC *page = [[TSFitAudioProbeVC alloc] init];
    [page loadViewIfNeeded];
    [page setValue:self.probe forKey:@"probe"];
    [page beginAppearanceTransition:YES animated:NO];
    [page endAppearanceTransition];
    XCTAssertEqual(self.transport.commands.count, 0u);
    UIButton *hold = [page valueForKey:@"holdButton"];
    UIButton *replay = [page valueForKey:@"replayButton"];
    XCTAssertTrue(hold.enabled);
    XCTAssertFalse(replay.enabled);
    [hold sendActionsForControlEvents:UIControlEventTouchDown];
    XCTAssertTrue(hold.enabled);
    [self.probe receivePCM:self.firstPacket];
    [hold sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket]));
    XCTAssertTrue(replay.enabled);
    [hold sendActionsForControlEvents:UIControlEventTouchDown];
    [self.probe receivePCM:self.secondPacket];
    [hold sendActionsForControlEvents:UIControlEventTouchCancel];
    XCTAssertEqual(self.transport.payloads.count, 1u);
    UISwitch *automatic = [page valueForKey:@"automatic"];
    automatic.on = NO;
    [automatic sendActionsForControlEvents:UIControlEventValueChanged];
    [hold sendActionsForControlEvents:UIControlEventTouchDown];
    [self.probe receivePCM:self.secondPacket];
    [hold sendActionsForControlEvents:UIControlEventTouchUpOutside];
    XCTAssertEqual(self.transport.payloads.count, 1u);
    XCTAssertTrue(replay.enabled);
    [replay sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqualObjects(self.transport.payloads, (@[self.firstPacket, self.secondPacket]));
    [page beginAppearanceTransition:NO animated:NO];
    [page endAppearanceTransition];
    XCTAssertFalse(self.probe.busy);
    XCTAssertEqual(self.probe.capturedBytes, 0u);
}

@end
