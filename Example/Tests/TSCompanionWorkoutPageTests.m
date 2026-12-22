//
//  TSCompanionWorkoutPageTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import "TSCompanionWorkoutVC.h"
#import "TSDeviceCoordinator.h"

@interface TSCompanionWorkoutVC (WorkoutTesting)
// 注入就绪连接和替身，避免测试接触真实手表。
- (void)applyConnection:(TSDeviceConnectionSnapshot *)snapshot provider:(id<TSCompanionWorkoutInterface>)provider;
// 同一外设断开后重用原对象。
@property (nonatomic, strong, readonly) TSDeviceConnectionSnapshot *connection;
// 核对用户手动重新查询的入口。
@property (nonatomic, strong, readonly) UIButton *queryButton;
// 读取已确认会话。
@property (nonatomic, strong, readonly) TSCompanionWorkoutInfoModel *workoutInfo;
// 核对实际展示内容。
@property (nonatomic, strong, readonly) UITextView *resultTextView;
// 核对开始入口。
@property (nonatomic, strong, readonly) UIButton *startButton;
// 核对暂停入口。
@property (nonatomic, strong, readonly) UIButton *pauseButton;
// 核对恢复入口。
@property (nonatomic, strong, readonly) UIButton *resumeButton;
// 核对结束入口。
@property (nonatomic, strong, readonly) UIButton *stopButton;
- (void)startWorkout;
- (void)pauseWorkout;
- (void)resumeWorkout;
- (void)stopWorkout;
@end

// 模拟单槽监听并由测试精确安排应答和设备通知的顺序。
@interface TSWorkoutPageDevice : NSObject
// 单个设备事件监听。
@property (nonatomic, copy) TSCompanionWorkoutEventBlock listener;
// 设备实时读数监听。
@property (nonatomic, copy) TSCompanionWorkoutPeriodicReportBlock report;
// 挂起的查询。
@property (nonatomic, copy) TSCompanionWorkoutInfoCompletionBlock query;
// 挂起的控制应答。
@property (nonatomic, copy) TSCompletionBlock reply;
// 最后发出的运动指令。
@property (nonatomic, strong) TSCompanionWorkoutEventModel *command;
// 控制请求总数。
@property (nonatomic, assign) NSUInteger sends;
@end

@implementation TSWorkoutPageDevice

// 设备支持手机发起互联。
- (BOOL)isSupport { return YES; }

// 提供页面需要的能力。
- (TSCompanionWorkoutCapabilitiesModel *)capabilities {
    TSCompanionWorkoutCapabilitiesModel *model = [TSCompanionWorkoutCapabilitiesModel new];
    model.companionWorkoutSupported = YES;
    return model;
}

// 新监听覆盖旧监听，传 nil 注销。
- (void)registerWorkoutEventDidChanged:(TSCompanionWorkoutEventBlock)block { self.listener = block; }

// 实时数据和状态分开注册。
- (void)registerPeriodicReportDataDidChanged:(TSCompanionWorkoutPeriodicReportBlock)block { self.report = block; }

// 暂存当前查询。
- (void)queryWorkoutInfoWithCompletion:(TSCompanionWorkoutInfoCompletionBlock)completion { self.query = completion; }

// 保存控制参数，模拟异步应答。
- (void)sendWorkoutEvent:(TSCompanionWorkoutEventModel *)event completion:(TSCompletionBlock)completion {
    self.command = event;
    self.reply = completion;
    self.sends++;
}

// 生成手表运动通知。
- (void)notify:(TSCompanionWorkoutEvent)action type:(TSSportTypeEnum)type startTime:(NSTimeInterval)startTime {
    TSCompanionWorkoutEventModel *event = [TSCompanionWorkoutEventModel new];
    event.event = action;
    event.workoutType = type;
    event.workoutStartTime = startTime;
    if (self.listener) { self.listener(event); }
}

@end

@interface TSWorkoutTestPage : TSCompanionWorkoutVC
// 同一设备可先后被不同页面接管。
@property (nonatomic, strong) TSWorkoutPageDevice *device;
@end

@implementation TSWorkoutTestPage

// 页面进入时自动执行真实的监听和查询逻辑。
- (void)refreshConnection {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:eTSBleStateConnected peripheral:[TSPeripheral new]
        error:nil hasBinding:YES sessionReady:YES connectionGeneration:1];
    [self applyConnection:snapshot provider:(id)self.device];
}

@end

@interface TSCompanionWorkoutPageTests : XCTestCase
// 每个用例使用独立的模拟设备。
@property (nonatomic, strong) TSWorkoutPageDevice *device;
// 当前测试页面。
@property (nonatomic, strong) TSWorkoutTestPage *page;
@end

@implementation TSCompanionWorkoutPageTests

#pragma mark - 生命周期

// 由页面首次出现触发查询。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.device = [TSWorkoutPageDevice new];
    self.page = [self openPage];
}

// 移除测试页面的连接监听。
- (void)tearDown {
    [self.page beginAppearanceTransition:NO animated:NO];
    [self.page endAppearanceTransition];
    self.page = nil;
    self.device = nil;
    [super tearDown];
}

#pragma mark - 运动状态回归

// 两个页面先后查询，旧页延迟销毁不得解除新页的监听。
- (void)testPageHandoffPreservesNewSubscription {
    TSCompanionWorkoutInfoCompletionBlock oldQuery = self.device.query;
    TSWorkoutTestPage *previous = self.page;
    self.page = [self openPage];
    [self.device notify:TSCompanionWorkoutEventStart type:TSSportTypeOutdoorRunning startTime:0];
    oldQuery(nil, nil);
    [previous beginAppearanceTransition:NO animated:NO];
    [previous endAppearanceTransition];
    previous = nil;
    XCTAssertNotNil(self.device.report);
    [self.device notify:TSCompanionWorkoutEventPause type:TSSportTypeOutdoorRunning startTime:0];
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStatePaused);
    XCTAssertEqual(self.page.workoutInfo.initiator, TSCompanionWorkoutInitiatorDevice);
    XCTAssertFalse(self.page.resumeButton.enabled);
    [self.page resumeWorkout];
    XCTAssertEqual(self.device.sends, 0u);
}

// 既有会话不允许重复开始，继续沿用原标识暂停。
- (void)testDuplicateStartPreservesOriginalSession {
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    [self.page startWorkout];
    XCTAssertEqual(self.device.sends, 0u);
    [self.page pauseWorkout];
    XCTAssertEqual(self.device.sends, 1u);
    XCTAssertEqual(self.device.command.workoutStartTime, 42);
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventPause);
}

// 手表结束之前先忽略其他场次的停止通知。
- (void)testWatchStopClosesOnlyMatchingSession {
    self.device.query([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeBasketball startTime:43];
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeOutdoorRunning startTime:42];
    XCTAssertTrue(self.page.resumeButton.enabled);
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeBasketball startTime:42];
    [self.page resumeWorkout];
    XCTAssertNil(self.page.workoutInfo);
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertFalse(self.page.resumeButton.enabled);
    XCTAssertEqual(self.device.sends, 0u);
}

// 重连后等待新快照，旧连接通知及已结束的场次均不能再控制。
- (void)testReconnectedIdleDiscardsOldSession {
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    TSCompanionWorkoutEventBlock oldListener = self.device.listener;
    TSCompanionWorkoutInfoCompletionBlock oldQuery = self.device.query;
    TSDeviceConnectionSnapshot *connection = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:eTSBleStateConnected peripheral:[TSPeripheral new]
        error:nil hasBinding:YES sessionReady:YES connectionGeneration:2];
    [self.page applyConnection:connection provider:(id)self.device];
    XCTAssertNotEqual(oldQuery, self.device.query);
    XCTAssertFalse(self.page.startButton.enabled);
    XCTAssertFalse(self.page.stopButton.enabled);
    self.device.query(nil, nil);
    TSCompanionWorkoutEventModel *oldEvent = [TSCompanionWorkoutEventModel new];
    oldEvent.event = TSCompanionWorkoutEventStart;
    oldEvent.workoutType = TSSportTypeBasketball;
    oldEvent.workoutStartTime = 42;
    oldListener(oldEvent);
    [self.page stopWorkout];
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertNil(self.page.workoutInfo);
    XCTAssertEqual(self.device.sends, 0u);
}

// 篮球场次在手表暂停，手机继续，再由手表结束。
- (void)testCrossDeviceControlKeepsWorkoutType {
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    [self.device notify:TSCompanionWorkoutEventPause type:TSSportTypeBasketball startTime:42];
    XCTAssertTrue(self.page.resumeButton.enabled);
    [self.page resumeWorkout];
    XCTAssertEqual(self.device.command.workoutType, TSSportTypeBasketball);
    XCTAssertEqual(self.device.command.workoutStartTime, 42);
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventResume);
    [self.device notify:TSCompanionWorkoutEventResume type:TSSportTypeBasketball startTime:42];
    XCTAssertTrue(self.page.pauseButton.enabled);
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeBasketball startTime:42];
    self.device.reply(YES, nil);
    XCTAssertNil(self.page.workoutInfo);
}

// 开始应答和实时数据晚于停止时，页面必须保持结束状态。
- (void)testLateStartReplyAndReportCannotReplaceStop {
    self.device.query(nil, nil);
    [self.page startWorkout];
    NSTimeInterval start = self.device.command.workoutStartTime;
    XCTAssertGreaterThan(start, 0);
    [self.device notify:TSCompanionWorkoutEventStart type:TSSportTypeOutdoorRunning startTime:start];
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeOutdoorRunning startTime:start];
    NSString *ended = self.page.resultTextView.text;
    XCTAssertTrue([ended containsString:@"已结束"]);
    self.device.reply(YES, nil);
    TSCompanionWorkoutDeviceReportModel *report = [TSCompanionWorkoutDeviceReportModel new];
    report.workoutStartTime = start;
    self.device.report(report);
    XCTAssertEqualObjects(self.page.resultTextView.text, ended);
    XCTAssertTrue(self.page.startButton.enabled);
}

// 开始被拒绝时，不提交新标识，也不自动重发控制。
- (void)testRejectedStartRequeriesInsteadOfRetrying {
    self.device.query(nil, nil);
    TSCompanionWorkoutInfoCompletionBlock original = self.device.query;
    [self.page startWorkout];
    [self.page startWorkout];
    self.device.reply(NO, nil);
    XCTAssertNotEqual(self.device.query, original);
    XCTAssertFalse(self.page.startButton.enabled);
    self.device.query(nil, nil);
    [self.page pauseWorkout];
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertNil(self.page.workoutInfo);
    XCTAssertEqual(self.device.sends, 1u);
}

// 漏收开始、迟到重复开始都应依据重新查询的状态决定按钮。
- (void)testUnexpectedEventsRequireFreshSnapshot {
    self.device.query(nil, nil);
    TSCompanionWorkoutInfoCompletionBlock original = self.device.query;
    [self.device notify:TSCompanionWorkoutEventPause type:TSSportTypeBasketball startTime:42];
    XCTAssertNotEqual(self.device.query, original);
    self.device.query([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    TSCompanionWorkoutInfoCompletionBlock paused = self.device.query;
    [self.device notify:TSCompanionWorkoutEventStart type:TSSportTypeBasketball startTime:42];
    XCTAssertNotEqual(self.device.query, paused);
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStatePaused);
    self.device.query([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    XCTAssertTrue(self.page.resumeButton.enabled);
}

#pragma mark - W30 用户旅程与状态冲突

// 从空闲开始跨端交替操作，继续指令必须沿用手机最初创建的会话。
- (void)testW30PhoneStartWatchPausePhoneResumeWatchStop {
    self.device.query(nil, nil);
    [self.page startWorkout];
    NSTimeInterval start = self.device.command.workoutStartTime;
    XCTAssertGreaterThan(start, 0);
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventStart);
    XCTAssertEqual(self.device.command.workoutType, TSSportTypeOutdoorRunning);
    XCTAssertNil(self.page.workoutInfo);
    TSCompletionBlock startReply = self.device.reply;
    [self.device notify:TSCompanionWorkoutEventStart type:TSSportTypeOutdoorRunning startTime:start];
    XCTAssertTrue(self.page.pauseButton.enabled);
    [self.device notify:TSCompanionWorkoutEventPause type:TSSportTypeOutdoorRunning startTime:start];
    startReply(YES, nil);
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStatePaused);
    XCTAssertEqual(self.page.workoutInfo.initiator, TSCompanionWorkoutInitiatorApp);
    XCTAssertTrue(self.page.resumeButton.enabled);
    [self.page resumeWorkout];
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventResume);
    XCTAssertEqual(self.device.command.workoutStartTime, start);
    XCTAssertEqual(self.device.command.workoutType, TSSportTypeOutdoorRunning);
    [self.device notify:TSCompanionWorkoutEventResume type:TSSportTypeOutdoorRunning startTime:start];
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStateActive);
    XCTAssertTrue(self.page.stopButton.enabled);
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeOutdoorRunning startTime:start];
    self.device.reply(YES, nil);
    XCTAssertNil(self.page.workoutInfo);
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertFalse(self.page.stopButton.enabled);
    XCTAssertEqual(self.device.sends, 2u);
}

// 手表未发变更通知时，每次应答都需查证，等待期间不得重复控制。
- (void)testW30PhoneControlsWithSnapshotsOnly {
    self.device.query(nil, nil);
    NSArray<NSNumber *> *actions = @[@(TSCompanionWorkoutEventStart), @(TSCompanionWorkoutEventPause),
                                     @(TSCompanionWorkoutEventResume), @(TSCompanionWorkoutEventStop)];
    NSArray<UIButton *> *buttons = @[self.page.startButton, self.page.pauseButton,
                                     self.page.resumeButton, self.page.stopButton];
    NSTimeInterval start = 0;
    for (NSUInteger index = 0; index < actions.count; index++) {
        TSCompanionWorkoutEvent action = actions[index].integerValue;
        TSCompanionWorkoutInfoCompletionBlock previous = self.device.query;
        XCTAssertTrue(buttons[index].enabled);
        [buttons[index] sendActionsForControlEvents:UIControlEventTouchUpInside];
        if (action == TSCompanionWorkoutEventStart) {
            start = self.device.command.workoutStartTime;
            XCTAssertGreaterThan(start, 0);
        }
        XCTAssertEqual(self.device.command.event, action);
        XCTAssertEqual(self.device.command.workoutStartTime, start);
        XCTAssertEqual(self.device.command.workoutType, TSSportTypeOutdoorRunning);
        XCTAssertFalse(buttons[index].enabled);
        [self.page stopWorkout];
        XCTAssertEqual(self.device.sends, index + 1);
        self.device.reply(YES, nil);
        XCTAssertNotEqual(previous, self.device.query);
        XCTAssertFalse(self.page.queryButton.enabled);
        XCTAssertFalse(self.page.startButton.enabled);
        XCTAssertFalse(self.page.stopButton.enabled);
        if (action == TSCompanionWorkoutEventStop) {
            self.device.query(nil, nil);
            XCTAssertNil(self.page.workoutInfo);
            XCTAssertTrue(self.page.startButton.enabled);
        } else {
            TSCompanionWorkoutInfoModel *info = [TSCompanionWorkoutInfoModel new];
            info.workoutType = TSSportTypeOutdoorRunning;
            info.workoutStartTime = start;
            info.initiator = TSCompanionWorkoutInitiatorApp;
            BOOL paused = action == TSCompanionWorkoutEventPause;
            info.state = paused ? TSCompanionWorkoutStatePaused : TSCompanionWorkoutStateActive;
            self.device.query(info, nil);
            XCTAssertEqual(self.page.resumeButton.enabled, paused);
            XCTAssertEqual(self.page.pauseButton.enabled, !paused);
            XCTAssertTrue(self.page.stopButton.enabled);
        }
    }
    XCTAssertEqual(self.device.sends, 4u);
}

// 手表抢先开始，本地运动从开始到结束都只允许查看，失败的手机请求不得自动重试。
- (void)testW30CompetingStartsKeepLocalWorkout {
    self.device.query(nil, nil);
    TSCompanionWorkoutInfoCompletionBlock initial = self.device.query;
    [self.page startWorkout];
    XCTAssertGreaterThan(self.device.command.workoutStartTime, 0);
    [self.device notify:TSCompanionWorkoutEventStart type:TSSportTypeBasketball startTime:0];
    self.device.reply(NO, nil);
    XCTAssertNotEqual(initial, self.device.query);
    TSCompanionWorkoutInfoModel *local = [TSCompanionWorkoutInfoModel new];
    local.initiator = TSCompanionWorkoutInitiatorDevice;
    local.workoutType = TSSportTypeBasketball;
    local.state = TSCompanionWorkoutStateActive;
    self.device.query(local, nil);
    XCTAssertFalse(self.page.startButton.enabled);
    XCTAssertFalse(self.page.pauseButton.enabled);
    [self.page startWorkout];
    [self.page pauseWorkout];
    [self.device notify:TSCompanionWorkoutEventPause type:TSSportTypeBasketball startTime:0];
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStatePaused);
    XCTAssertFalse(self.page.resumeButton.enabled);
    [self.page resumeWorkout];
    [self.device notify:TSCompanionWorkoutEventResume type:TSSportTypeBasketball startTime:0];
    XCTAssertEqual(self.page.workoutInfo.state, TSCompanionWorkoutStateActive);
    XCTAssertEqual(self.page.workoutInfo.initiator, TSCompanionWorkoutInitiatorDevice);
    XCTAssertEqual(self.page.workoutInfo.workoutStartTime, 0);
    XCTAssertFalse(self.page.stopButton.enabled);
    [self.page stopWorkout];
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeBasketball startTime:0];
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertNil(self.page.workoutInfo);
    XCTAssertEqual(self.device.sends, 1u);
}

// 暂停已应答但补查尚未返回，手表结束后，迟到的暂停快照不得让页面恢复控制。
- (void)testW30StopBeatsPauseConfirmation {
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    TSCompanionWorkoutInfoCompletionBlock initial = self.device.query;
    [self.page pauseWorkout];
    [self.page pauseWorkout];
    XCTAssertEqual(self.device.sends, 1u);
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventPause);
    self.device.reply(YES, nil);
    TSCompanionWorkoutInfoCompletionBlock stale = self.device.query;
    XCTAssertNotEqual(stale, initial);
    [self.device notify:TSCompanionWorkoutEventStop type:TSSportTypeBasketball startTime:42];
    stale([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    XCTAssertTrue([self.page.resultTextView.text containsString:@"已结束"]);
    XCTAssertTrue(self.page.startButton.enabled);
    XCTAssertFalse(self.page.resumeButton.enabled);
    XCTAssertNil(self.page.workoutInfo);
    [self.page resumeWorkout];
    XCTAssertEqual(self.device.sends, 1u);
}

// 继续的应答和自动查询都超时，只能手动查询，确认已继续后允许按原会话结束。
- (void)testW30TimeoutRequiresManualConfirmation {
    self.device.query([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    TSCompanionWorkoutInfoCompletionBlock initial = self.device.query;
    [self.page resumeWorkout];
    NSError *timeout = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut
        userInfo:@{NSLocalizedDescriptionKey: @"模拟超时"}];
    self.device.reply(NO, timeout);
    TSCompanionWorkoutInfoCompletionBlock automatic = self.device.query;
    XCTAssertNotEqual(initial, automatic);
    automatic(nil, timeout);
    XCTAssertTrue([self.page.resultTextView.text containsString:@"运动状态待确认"]);
    XCTAssertTrue(self.page.queryButton.enabled);
    XCTAssertFalse(self.page.startButton.enabled);
    XCTAssertFalse(self.page.resumeButton.enabled);
    XCTAssertFalse(self.page.stopButton.enabled);
    [self.page resumeWorkout];
    [self.page stopWorkout];
    XCTAssertEqual(self.device.sends, 1u);
    [self.page.queryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertNotEqual(self.device.query, automatic);
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    XCTAssertTrue(self.page.pauseButton.enabled);
    [self.page stopWorkout];
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventStop);
    XCTAssertEqual(self.device.command.workoutStartTime, 42);
    XCTAssertEqual(self.device.command.workoutType, TSSportTypeBasketball);
    XCTAssertEqual(self.device.sends, 2u);
}

// 断连前请求未完成，同一块手表重连后只接受新连接的事件与同场实时数据。
- (void)testW30ReconnectRejectsOldCallbacks {
    self.device.query([self basketballWithState:TSCompanionWorkoutStateActive], nil);
    TSCompanionWorkoutEventBlock oldListener = self.device.listener;
    TSCompanionWorkoutPeriodicReportBlock oldReport = self.device.report;
    [self.page pauseWorkout];
    TSCompletionBlock oldReply = self.device.reply;
    TSPeripheral *peripheral = self.page.connection.peripheral;
    TSDeviceConnectionSnapshot *offline = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:eTSBleStateDisconnected peripheral:peripheral
        error:nil hasBinding:YES sessionReady:NO connectionGeneration:1];
    [self.page applyConnection:offline provider:nil];
    XCTAssertNil(self.device.listener);
    XCTAssertNil(self.device.report);
    XCTAssertFalse(self.page.queryButton.enabled);
    XCTAssertTrue([self.page.resultTextView.text containsString:@"设备未就绪"]);
    TSDeviceConnectionSnapshot *ready = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:eTSBleStateConnected peripheral:peripheral
        error:nil hasBinding:YES sessionReady:YES connectionGeneration:2];
    [self.page applyConnection:ready provider:(id)self.device];
    XCTAssertFalse(self.page.startButton.enabled);
    XCTAssertFalse(self.page.stopButton.enabled);
    self.device.query([self basketballWithState:TSCompanionWorkoutStatePaused], nil);
    TSCompanionWorkoutDeviceReportModel *report = [TSCompanionWorkoutDeviceReportModel new];
    report.workoutStartTime = 42;
    report.numberOfSteps = @70;
    self.device.report(report);
    XCTAssertTrue(self.page.resumeButton.enabled);
    XCTAssertFalse([self.page.resultTextView.text containsString:@"steps="]);
    [self.page resumeWorkout];
    TSCompanionWorkoutInfoCompletionBlock latest = self.device.query;
    oldReply(YES, nil);
    XCTAssertEqual(self.device.query, latest);
    XCTAssertTrue([self.page.resultTextView.text containsString:@"等待设备确认"]);
    XCTAssertEqual(self.device.command.event, TSCompanionWorkoutEventResume);
    XCTAssertEqual(self.device.command.workoutStartTime, 42);
    [self.device notify:TSCompanionWorkoutEventResume type:TSSportTypeBasketball startTime:42];
    TSCompanionWorkoutEventModel *stop = [TSCompanionWorkoutEventModel new];
    stop.event = TSCompanionWorkoutEventStop;
    stop.workoutType = TSSportTypeBasketball;
    stop.workoutStartTime = 42;
    oldListener(stop);
    oldReport(report);
    report.workoutStartTime = 43;
    self.device.report(report);
    XCTAssertTrue(self.page.pauseButton.enabled);
    XCTAssertFalse([self.page.resultTextView.text containsString:@"steps="]);
    report.workoutStartTime = 42;
    report.numberOfSteps = @71;
    self.device.report(report);
    XCTAssertTrue([self.page.resultTextView.text containsString:@"steps=71"]);
    XCTAssertEqual(self.device.sends, 2u);
}

#pragma mark - 私有方法

// 使用独立设备打开一个新的控制页。
- (TSWorkoutTestPage *)openPage {
    TSWorkoutTestPage *page = [TSWorkoutTestPage new];
    page.device = self.device;
    [page loadViewIfNeeded];
    [page beginAppearanceTransition:YES animated:NO];
    [page endAppearanceTransition];
    XCTAssertNotNil(self.device.query);
    return page;
}

// 构造由手机发起且可在手表上操作的篮球会话。
- (TSCompanionWorkoutInfoModel *)basketballWithState:(TSCompanionWorkoutState)state {
    TSCompanionWorkoutInfoModel *info = [TSCompanionWorkoutInfoModel new];
    info.state = state;
    info.workoutType = TSSportTypeBasketball;
    info.workoutStartTime = 42;
    info.initiator = TSCompanionWorkoutInitiatorApp;
    return info;
}

@end
