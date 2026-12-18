//  TSDeviceLogTests.m — TopStepComKit-Git_Tests

#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../../TopStepComKit-Git/Source/Device/DeviceLog/TSDeviceLogVC.h"
#import "../../TopStepComKit-Git/Source/Device/DeviceLog/TSRealtimeLogVC.h"
#import "../../TopStepComKit-Git/Source/Device/DeviceRootVC/TSDeviceMenuBuilder.h"

@interface TSDeviceLogVC (Testing)
@property (nonatomic, readonly) UISegmentedControl *logTabs;
@property (nonatomic, readonly) UIButton *statusButton;
@property (nonatomic, readonly) UIScrollView *historyScrollView;
- (void)applyConnection:(TSDeviceConnectionSnapshot *)connection;
@end

@interface TSRealtimeLogVC (DeviceLogTesting)
@property (nonatomic, readonly) UIButton *captureButton;
@end

// 手动交付能力结果，允许在查询期间检查历史列表或断开连接。
@interface TSDeviceLogProviderStub : NSObject
@property (nonatomic, assign, getter=isSupport) BOOL history;
@property (nonatomic, assign) NSUInteger listRequests;
@property (nonatomic, assign) NSUInteger stopRequests;
@property (nonatomic, copy) TSPeripheralRealtimeLogCapabilityBlock pendingQuery;
@end

@implementation TSDeviceLogProviderStub
- (void)fetchPeripheralLogList:(TSPeripheralLogListBlock)completion {
    self.listRequests++;
    completion(@[], nil);
}
- (void)queryRealtimeLogCapabilityWithCompletion:(TSPeripheralRealtimeLogCapabilityBlock)completion {
    self.pendingQuery = completion;
}
- (void)startRealtimeLogWithTypes:(TSPeripheralRealtimeLogTypes)types
                      dataHandler:(TSPeripheralRealtimeLogDataBlock)dataHandler
                     eventHandler:(TSPeripheralRealtimeLogEventBlock)eventHandler {}
- (void)stopRealtimeLogWithCompletion:(TSCompletionBlock)completion {
    self.stopRequests++;
    if (completion) {
        completion(YES, nil);
    }
}
@end

@interface TSDeviceLogTests : XCTestCase
@property (nonatomic, strong) TSDeviceLogProviderStub *provider;
@end

@implementation TSDeviceLogTests
- (void)testMenuRequiresReadyConnectionAndEitherCapability {
    [self withProvider:^{
        XCTAssertFalse([self menuEnabledWhenReady:YES realtime:NO]);
        XCTAssertTrue([self menuEnabledWhenReady:YES realtime:YES]);
        self.provider.history = YES;
        XCTAssertTrue([self menuEnabledWhenReady:YES realtime:NO]);
        XCTAssertTrue([self menuEnabledWhenReady:YES realtime:YES]);
        XCTAssertFalse([self menuEnabledWhenReady:NO realtime:YES]);
    }];
}

- (void)testHistoryLoadsBeforeRealtimeIsKnownAndRemainsAvailable {
    TSDeviceLogVC *page = [self openPageWithHistory:YES];
    XCTAssertEqual(self.provider.listRequests, 1u);
    XCTAssertFalse(page.historyScrollView.hidden);
    [self finishQuery:TSPeripheralRealtimeLogCapabilityUnsupported error:nil];
    XCTAssertTrue([page.logTabs isEnabledForSegmentAtIndex:0]);
    XCTAssertFalse([page.logTabs isEnabledForSegmentAtIndex:1]);
    XCTAssertEqual(page.logTabs.selectedSegmentIndex, 0);
}

- (void)testReceiveOnlySelectsRealtimeWithoutFetchingHistory {
    TSDeviceLogVC *page = [self openPageWithHistory:NO];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityReceiveOnly error:nil];
    XCTAssertEqual(self.provider.listRequests, 0u);
    XCTAssertFalse([page.logTabs isEnabledForSegmentAtIndex:0]);
    XCTAssertTrue([page.logTabs isEnabledForSegmentAtIndex:1]);
    XCTAssertEqual(page.logTabs.selectedSegmentIndex, 1);
    XCTAssertTrue(page.historyScrollView.hidden);
    XCTAssertEqual(page.childViewControllers.count, 1u);
}

- (void)testRetryEnablesRealtimeWithoutReloadingHistory {
    TSDeviceLogVC *page = [self openPageWithHistory:YES];
    NSError *error = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut
                                     userInfo:@{NSLocalizedDescriptionKey: @"Timeout"}];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityUnsupported error:error];
    XCTAssertTrue([page.logTabs isEnabledForSegmentAtIndex:1]);
    page.logTabs.selectedSegmentIndex = 1;
    [page.logTabs sendActionsForControlEvents:UIControlEventValueChanged];
    XCTAssertFalse(page.statusButton.hidden);
    XCTAssertTrue(page.statusButton.enabled);
    [page.statusButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityReceiveAndControl error:nil];
    XCTAssertTrue(page.statusButton.hidden);
    XCTAssertEqual(page.childViewControllers.count, 1u);
    XCTAssertEqual(self.provider.listRequests, 1u);
}

- (void)testDisconnectDiscardsPendingCapability {
    TSDeviceLogVC *page = [self openPageWithHistory:NO];
    [page applyConnection:[self snapshotReady:NO]];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityReceiveOnly error:nil];
    XCTAssertFalse([page.logTabs isEnabledForSegmentAtIndex:1]);
    XCTAssertEqual(page.childViewControllers.count, 0u);
}

// 没有一种日志可用时，页面不应发出文件请求或显示抓取面板。
- (void)testNeitherCapabilityLeavesBothTabsDisabled {
    TSDeviceLogVC *page = [self openPageWithHistory:NO];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityUnsupported error:nil];
    XCTAssertFalse([page.logTabs isEnabledForSegmentAtIndex:0]);
    XCTAssertFalse([page.logTabs isEnabledForSegmentAtIndex:1]);
    XCTAssertFalse(page.statusButton.hidden);
    XCTAssertFalse(page.statusButton.enabled);
    XCTAssertEqual(self.provider.listRequests, 0u);
    XCTAssertEqual(page.childViewControllers.count, 0u);
}

// 切回历史页应停止实时抓取，保留历史列表。
- (void)testSwitchingBackStopsCaptureAndPreservesHistory {
    TSDeviceLogVC *page = [self openPageWithHistory:YES];
    [self finishQuery:TSPeripheralRealtimeLogCapabilityReceiveAndControl error:nil];
    XCTAssertEqual(page.logTabs.selectedSegmentIndex, 0);
    page.logTabs.selectedSegmentIndex = 1;
    [page.logTabs sendActionsForControlEvents:UIControlEventValueChanged];
    TSRealtimeLogVC *panel = (TSRealtimeLogVC *)page.childViewControllers.firstObject;
    XCTAssertFalse(panel.view.hidden);
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    page.logTabs.selectedSegmentIndex = 0;
    [page.logTabs sendActionsForControlEvents:UIControlEventValueChanged];
    XCTAssertEqual(self.provider.stopRequests, 1u);
    XCTAssertTrue(panel.view.hidden);
    XCTAssertFalse(page.historyScrollView.hidden);
    XCTAssertEqual(self.provider.listRequests, 1u);
}

#pragma mark - 私有方法

// 只在同步读取接口期间注入，等待异步回调前恢复 SDK。
- (void)withProvider:(dispatch_block_t)work {
    self.provider = [TSDeviceLogProviderStub new];
    TopStepComKit *sdk = TopStepComKit.sharedInstance;
    id<TSPeripheralLogInterface> original = sdk.peripheralLog;
    @try {
        [sdk setValue:self.provider forKey:@"peripheralLog"];
        work();
    } @finally {
        [sdk setValue:original forKey:@"peripheralLog"];
    }
}

- (TSDeviceConnectionSnapshot *)snapshotReady:(BOOL)ready {
    return [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady activeSDKType:eTSSDKTypeTPB
        connectionState:ready ? eTSBleStateConnected : eTSBleStateDisconnected peripheral:ready ? [TSPeripheral new] : nil
        error:nil hasBinding:YES sessionReady:ready connectionGeneration:NSUIntegerMax];
}

- (BOOL)menuEnabledWhenReady:(BOOL)ready realtime:(BOOL)realtime {
    NSArray *sections = [TSDeviceMenuBuilder sectionDataWithSnapshot:[self snapshotReady:ready]
                                               realtimeLogSupported:realtime];
    NSPredicate *filter = [NSPredicate predicateWithFormat:@"vcName == %@", NSStringFromClass(TSDeviceLogVC.class)];
    NSArray<TSValueModel *> *entries = [sections[1] filteredArrayUsingPredicate:filter];
    XCTAssertEqual(entries.count, 1u);
    return entries.firstObject.enabled;
}

- (TSDeviceLogVC *)openPageWithHistory:(BOOL)history {
    TSDeviceLogVC *page = [TSDeviceLogVC new];
    [self withProvider:^{
        [page loadViewIfNeeded];
        self.provider.history = history;
        [page applyConnection:[self snapshotReady:YES]];
    }];
    return page;
}

// 让页面排入主队列的能力更新先完成。
- (void)finishQuery:(TSPeripheralRealtimeLogCapability)capability error:(NSError *)error {
    TSPeripheralRealtimeLogCapabilityBlock reply = self.provider.pendingQuery;
    XCTAssertNotNil(reply);
    if (!reply) return;
    self.provider.pendingQuery = nil;
    reply(capability, error);
    XCTestExpectation *updated = [self expectationWithDescription:@"日志分段已更新"];
    dispatch_async(dispatch_get_main_queue(), ^{ [updated fulfill]; });
    [self waitForExpectationsWithTimeout:1 handler:nil];
}

@end
