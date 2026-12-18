//
//  TSRealtimeLogTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Device/DeviceLog/TSRealtimeLogVC.h"

@interface TSRealtimeLogVC (Testing)
@property (nonatomic, readonly) UIButton *sourceButton;
@property (nonatomic, readonly) UIButton *captureButton;
@property (nonatomic, readonly) UITextView *previewView;
@property (nonatomic, readonly) UILabel *statusLabel;
@end

// 允许先交付数据，再分别交付启动、终态和停止完成回调。
@interface TSRealtimeLogStub : NSObject
@property (nonatomic, assign) TSPeripheralRealtimeLogTypes types;
@property (nonatomic, assign) TSPeripheralRealtimeLogState realtimeLogState;
@property (nonatomic, assign) NSUInteger stopRequests;
@property (nonatomic, copy) TSPeripheralRealtimeLogDataBlock dataHandler;
@property (nonatomic, copy) TSPeripheralRealtimeLogEventBlock eventHandler;
@property (nonatomic, copy) TSCompletionBlock stopCompletion;
@end

@implementation TSRealtimeLogStub

- (void)startRealtimeLogWithTypes:(TSPeripheralRealtimeLogTypes)types
                      dataHandler:(TSPeripheralRealtimeLogDataBlock)dataHandler
                     eventHandler:(TSPeripheralRealtimeLogEventBlock)eventHandler {
    self.types = types;
    self.dataHandler = dataHandler;
    self.eventHandler = eventHandler;
}

- (void)stopRealtimeLogWithCompletion:(TSCompletionBlock)completion {
    self.stopRequests++;
    self.stopCompletion = completion;
}

@end

@interface TSRealtimeLogTests : XCTestCase
@property (nonatomic, strong) TSRealtimeLogStub *provider;
@end

@implementation TSRealtimeLogTests

// 只接收模式禁止下发控制命令，且先于 Started 到达的数据也要显示。
- (void)testReceiveOnlyDisplaysEarlyDataAndStopsOnce {
    TSRealtimeLogVC *panel = [self panelWithCapability:TSPeripheralRealtimeLogCapabilityReceiveOnly];
    XCTAssertFalse(panel.sourceButton.enabled);
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(self.provider.types, TSPeripheralRealtimeLogTypeNone);
    NSData *payload = [@"设备在线\n" dataUsingEncoding:NSUTF8StringEncoding];
    self.provider.dataHandler(@"device", [payload subdataWithRange:NSMakeRange(0, 2)]);
    self.provider.dataHandler(@"device", [payload subdataWithRange:NSMakeRange(2, payload.length - 2)]);
    self.provider.eventHandler(@"device", TSPeripheralRealtimeLogEventStarted, nil);
    [self waitForUI];
    [panel stopCapture];
    [panel stopCapture];
    XCTAssertEqual(self.provider.stopRequests, 1u);
    self.provider.eventHandler(@"device", TSPeripheralRealtimeLogEventStopped, nil);
    [self waitForUI];
    XCTAssertFalse(panel.captureButton.enabled);
    self.provider.stopCompletion(YES, nil);
    [self waitForUI];
    XCTAssertEqualObjects(panel.previewView.text, @"设备在线\n");
    XCTAssertTrue(panel.captureButton.enabled);
    XCTAssertFalse(panel.sourceButton.enabled);
}

// 允许下发时默认抓取全量日志，失败后可重新选来源并再次启动。
- (void)testControlModeShowsBinaryDataAndRecoversAfterFailure {
    TSRealtimeLogVC *panel = [self panelWithCapability:TSPeripheralRealtimeLogCapabilityReceiveAndControl];
    XCTAssertTrue(panel.sourceButton.enabled);
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(self.provider.types, TSPeripheralRealtimeLogTypeFullLog);
    XCTAssertFalse(panel.sourceButton.enabled);
    const uint8_t bytes[] = {0x00, 0xFF, 0x10};
    self.provider.dataHandler(@"device", [NSData dataWithBytes:bytes length:sizeof(bytes)]);
    NSError *error = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut
                                     userInfo:@{NSLocalizedDescriptionKey: @"Timeout"}];
    self.provider.eventHandler(@"device", TSPeripheralRealtimeLogEventFailed, error);
    [self waitForUI];
    XCTAssertTrue([panel.previewView.text containsString:@"00 FF 10"]);
    XCTAssertEqualObjects(panel.statusLabel.text, error.localizedDescription);
    XCTAssertTrue(panel.sourceButton.enabled);
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertFalse(panel.sourceButton.enabled);
    XCTAssertFalse([panel.previewView.text containsString:@"00 FF 10"]);
}

// 点击停止后，晚到的启动事件不能让按钮提前恢复。
- (void)testStopDuringStartupKeepsControlsLockedUntilCompletion {
    TSRealtimeLogVC *panel = [self panelWithCapability:TSPeripheralRealtimeLogCapabilityReceiveAndControl];
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    self.provider.eventHandler(@"device", TSPeripheralRealtimeLogEventStarted, nil);
    [self waitForUI];
    XCTAssertFalse(panel.captureButton.enabled);
    XCTAssertFalse(panel.sourceButton.enabled);
    self.provider.stopCompletion(YES, nil);
    [self waitForUI];
    XCTAssertTrue(panel.captureButton.enabled);
    XCTAssertTrue(panel.sourceButton.enabled);
}

// 持续收到数据时仅保留最后一段，并在停止前更新预览。
- (void)testLivePreviewKeepsRecentData {
    TSRealtimeLogVC *panel = [self panelWithCapability:TSPeripheralRealtimeLogCapabilityReceiveOnly];
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    self.provider.eventHandler(@"device", TSPeripheralRealtimeLogEventStarted, nil);
    NSPredicate *predicate = [NSPredicate predicateWithFormat:@"text ENDSWITH %@", @"Latest"];
    [self expectationForPredicate:predicate evaluatedWithObject:panel.previewView handler:nil];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
        NSString *large = [@"Old" stringByPaddingToLength:8192 withString:@"-" startingAtIndex:0];
        self.provider.dataHandler(@"device", [large dataUsingEncoding:NSUTF8StringEncoding]);
        self.provider.dataHandler(@"device", [@"Latest" dataUsingEncoding:NSUTF8StringEncoding]);
    });
    [self waitForExpectationsWithTimeout:3 handler:nil];
    XCTAssertFalse([panel.previewView.text containsString:@"Old"]);
    XCTAssertLessThanOrEqual(panel.previewView.text.length, 4096u);
}

// 其他界面正在抓取时不接管原会话，也不停止原会话。
- (void)testExistingCaptureIsNotTakenOver {
    TSRealtimeLogVC *panel = [self panelWithCapability:TSPeripheralRealtimeLogCapabilityReceiveAndControl];
    self.provider.realtimeLogState = TSPeripheralRealtimeLogStateRunning;
    [panel.captureButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    [panel stopCapture];
    XCTAssertNil(self.provider.dataHandler);
    XCTAssertEqual(self.provider.stopRequests, 0u);
}

#pragma mark - 私有方法

- (TSRealtimeLogVC *)panelWithCapability:(TSPeripheralRealtimeLogCapability)capability {
    self.provider = [TSRealtimeLogStub new];
    TSRealtimeLogVC *panel = [[TSRealtimeLogVC alloc] initWithPeripheralLog:(id)self.provider capability:capability];
    [panel loadViewIfNeeded];
    return panel;
}

- (void)waitForUI {
    XCTestExpectation *updated = [self expectationWithDescription:@"实时日志界面已更新"];
    dispatch_async(dispatch_get_main_queue(), ^{ [updated fulfill]; });
    [self waitForExpectationsWithTimeout:1 handler:nil];
}

@end
