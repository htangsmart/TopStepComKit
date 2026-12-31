#import <XCTest/XCTest.h>
#import <objc/runtime.h>
#import <TopStepAIKit/TopStepAIKit.h>

#import "../../TopStepComKit-Git/Source/Device/AIKit/AudioRecord/Session/TSAIAudioRecordSessionCoordinator.h"

#if defined(TSAI_HAS_RECORDING_PAUSE_EVENTS)

@interface TSAIAudioRecordSessionCoordinator (PauseEventTesting)
- (void)registerAudioRecordCallbacks;
@end

// 记录按键同步过程中是否重复发出了控制命令。
@interface TSRecordingEventSource : NSObject
// 当前上下文标识。
@property (nonatomic, copy) NSUUID *contextID;
// 保存真实协调器安装的事件回调。
@property (nonatomic, copy) TSAITransactionReply handler;
// 模拟手机采集器的暂停标志。
@property (nonatomic, assign) BOOL isPaused;
// App 发出的暂停指令次数。
@property (nonatomic, assign) NSUInteger pauseCommands;
// 由用例决定命令回调和状态通知的到达顺序。
@property (nonatomic, copy) TSAICompletionBlock pauseCompletion;
@end

@implementation TSRecordingEventSource

// 捕获本次订阅。
- (id)observeRecordingEventsForScope:(NSUUID *)contextID handler:(TSAITransactionReply)handler {
    self.handler = handler;
    return self;
}

// 允许协调器完成设备详情订阅。
- (id)observeRecordingDetailsForScope:(NSUUID *)contextID handler:(TSAIOperationReply)handler {
    return self;
}

// 暂存本次暂停的完成回调。
- (void)pauseRecordingForOperation:(id<TSAITransaction>)operation completion:(TSAICompletionBlock)completion {
    self.pauseCommands += 1;
    self.pauseCompletion = completion;
}

@end

// 构造与原操作绑定的独立报告。
@interface TSRecordingPauseReport : NSObject
// 发起操作的原凭证。
@property (nonatomic, strong) id<TSAITransaction> operation;
// 录音状态变更。
@property (nonatomic, assign) TSAIBusinessSignal signal;
// 当前操作阶段。
@property (nonatomic, assign) TSAIClaimStage stage;
// 操作错误。
@property (nonatomic, strong) NSError *error;
@end

@implementation TSRecordingPauseReport
@end

@interface TSAIAudioRecordPauseEventTests : XCTestCase
@end

@implementation TSAIAudioRecordPauseEventTests

// 创建独立协调器，避免改变宿主的录音会话。
- (TSAIAudioRecordSessionCoordinator *)coordinatorWithSource:(TSRecordingEventSource *)source
                                                  operation:(id<TSAITransaction>)operation {
    TSAIAudioRecordSessionCoordinator *coordinator = class_createInstance(TSAIAudioRecordSessionCoordinator.class, 0);
    TSAIAudioRecordSessionState *state = [[TSAIAudioRecordSessionState alloc] init];
    NSUInteger generation = [state beginWithSource:TSAIAudioRecordSessionSourceDevice scene:TSAIAudioRecordSceneOnSite];
    XCTAssertTrue([state markStartedForGeneration:generation]);
    source.contextID = NSUUID.UUID;
    [coordinator setValue:source forKey:@"context"];
    [coordinator setValue:source forKey:@"audioRecord"];
    [coordinator setValue:source forKey:@"appCapture"];
    [coordinator setValue:state forKey:@"sessionState"];
    [coordinator setValue:operation forKey:@"recordingOperation"];
    [coordinator registerAudioRecordCallbacks];
    XCTAssertNotNil(source.handler);
    return coordinator;
}

// 检查原订阅、主线程状态变更、采集开关及页面收到的快照。
- (void)testOnlyCurrentConfirmedRecordingControlsUpdateThePage {
    TSRecordingEventSource *source = [[TSRecordingEventSource alloc] init];
    id<TSAITransaction> operation = (id)[NSObject new];
    TSAIAudioRecordSessionCoordinator *coordinator = [self coordinatorWithSource:source operation:operation];
    TSAIAudioRecordSessionState *state = coordinator.sessionState;
    if (!source.handler) { return; }

    NSMutableArray<NSNumber *> *phases = [NSMutableArray array];
    id observer = [NSNotificationCenter.defaultCenter addObserverForName:TSAIAudioRecordSessionDidChangeNotification
        object:coordinator queue:nil usingBlock:^(NSNotification *note) {
            XCTAssertTrue(NSThread.isMainThread);
            TSAIAudioRecordSessionState *snapshot = note.userInfo[TSAIAudioRecordSessionStateUserInfoKey];
            [phases addObject:@(snapshot.phase)];
        }];
    TSRecordingPauseReport *report = [[TSRecordingPauseReport alloc] init];
    report.signal = TSAIBusinessSignalRecordingPaused;
    report.stage = TSAIClaimStageActive;
    report.operation = (id)[NSObject new];
    source.handler((id)report, nil);
    report.operation = operation;
    report.error = [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeCancelled
                                   userInfo:@{NSLocalizedDescriptionKey: @"操作已撤销"}];
    source.handler((id)report, nil);
    report.error = nil;
    XCTAssertEqual(phases.count, 0u);

    source.handler((id)report, nil);
    source.handler((id)report, nil);
    XCTAssertEqual(state.phase, TSAIAudioRecordSessionPhasePaused);
    XCTAssertTrue(source.isPaused);
    report.signal = TSAIBusinessSignalRecordingResumed;
    source.handler((id)report, nil);
    XCTAssertEqual(state.phase, TSAIAudioRecordSessionPhaseRecording);
    XCTAssertFalse(source.isPaused);
    XCTAssertTrue([state markStopRequestedForGeneration:state.generation]);
    report.signal = TSAIBusinessSignalRecordingPaused;
    source.handler((id)report, nil);
    XCTAssertEqual(state.phase, TSAIAudioRecordSessionPhaseStopping);
    XCTAssertFalse(source.isPaused);
    XCTAssertEqual(source.pauseCommands, 0u);
    XCTAssertEqualObjects(phases, (@[@(TSAIAudioRecordSessionPhasePaused), @(TSAIAudioRecordSessionPhaseRecording)]));
    [NSNotificationCenter.defaultCenter removeObserver:observer];
}

// App 暂停后，设备立即继续。迟到的 App 完成回调不得把页面切回暂停。
- (void)testLatePauseCompletionCannotUndoDeviceResume {
    TSRecordingEventSource *source = [[TSRecordingEventSource alloc] init];
    id<TSAITransaction> operation = (id)[NSObject new];
    TSAIAudioRecordSessionCoordinator *coordinator = [self coordinatorWithSource:source operation:operation];
    __block BOOL completed = NO;
    [coordinator pauseRecordingWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        XCTAssertNil(error);
        completed = YES;
    }];
    XCTAssertEqual(source.pauseCommands, 1u);
    XCTAssertNotNil(source.pauseCompletion);
    if (!source.handler || !source.pauseCompletion) { return; }
    TSRecordingPauseReport *report = [[TSRecordingPauseReport alloc] init];
    report.operation = operation;
    report.stage = TSAIClaimStageActive;
    report.signal = TSAIBusinessSignalRecordingPaused;
    source.handler((id)report, nil);
    XCTAssertTrue(source.isPaused);
    report.signal = TSAIBusinessSignalRecordingResumed;
    source.handler((id)report, nil);
    source.pauseCompletion(YES, nil);
    XCTAssertTrue(completed);
    XCTAssertFalse(source.isPaused);
    XCTAssertEqual(coordinator.sessionState.phase, TSAIAudioRecordSessionPhaseRecording);
    XCTAssertEqual(source.pauseCommands, 1u);
}

@end

#endif
