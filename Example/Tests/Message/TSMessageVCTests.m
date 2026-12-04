//
//  TSMessageVCTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../../TopStepComKit-Git/Source/Device/Message/TSMessageSwitchCell.h"
#import "../../TopStepComKit-Git/Source/Device/Message/TSMessageVC.h"

@interface TSMessageVC (Testing)
- (void)ts_startSession:(TSDeviceConnectionSnapshot *)snapshot service:(id<TSMessageInterface>)service;
@end

@protocol TSMessageHeaderTestActions <NSObject>
- (void)onMasterSwitchChanged:(UISwitch *)sender;
@end

// 测试按需交付 BLE 回调，可模拟在途写入、设备上报与旧会话。
@interface TSMessageTestService : NSObject <TSMessageInterface>
@property (nonatomic, copy) TSMessageListBlock support;
@property (nonatomic, copy) TSMessageListBlock read;
@property (nonatomic, copy) TSMessageListBlock notify;
@property (nonatomic, copy) TSCompletionBlock written;
@property (nonatomic, copy) NSDictionary *payload;
@property (nonatomic, assign) NSUInteger reads;
@end

@implementation TSMessageTestService
- (BOOL)isSupport { return YES; }
- (BOOL)isSupportMessage:(TSMessageModel *)message { return YES; }
- (void)getSupportMessageList:(TSMessageListBlock)completion { self.support = completion; }
- (void)registerMessageDidChanged:(TSMessageListBlock)callback { self.notify = callback; }
- (void)getEnabledMessageList:(TSMessageListBlock)completion {
    self.reads++;
    self.read = completion;
}
- (void)setEnabledMessageList:(NSArray<TSMessageModel *> *)messages completion:(TSCompletionBlock)completion {
    NSMutableDictionary *values = [NSMutableDictionary dictionary];
    for (TSMessageModel *model in messages) values[@(model.type)] = @(model.isEnable);
    self.payload = values;
    self.written = completion;
}
@end

// 记录界面反馈，断言成功提示只在设备状态吻合后出现。
@interface TSMessageTestPage : TSMessageVC
@property (nonatomic, strong) NSNumber *toastResult;
@end

@implementation TSMessageTestPage
- (void)ts_showToast:(NSString *)message success:(BOOL)success {
    self.toastResult = @(success);
}
@end

@interface TSMessageVCTests : XCTestCase
@property (nonatomic, strong) TSMessageTestPage *page;
@property (nonatomic, strong) TSMessageTestService *service;
@end

@implementation TSMessageVCTests

// 每次使用真实页面和独立的设备接口。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.page = [TSMessageTestPage new];
    [self.page loadViewIfNeeded];
    self.service = [TSMessageTestService new];
}

// 等待当前回调更新主线程上的控件。
- (void)drainMainQueue {
    XCTestExpectation *drained = [self expectationWithDescription:@"main queue"];
    dispatch_async(dispatch_get_main_queue(), ^{ [drained fulfill]; });
    [self waitForExpectations:@[drained] timeout:2];
}

// 建立仅支持短信的 NPK 应用能力；电话由独立字段表示。
- (void)startPlatform:(TSSDKType)platform {
    TSPeripheral *device = [TSPeripheral new];
    device.capability = [TSPeripheralCapability new];
    device.capability.messageAbility = [TSMessageAbility abilityWithOriginData:nil
        convertedTypes:[NSIndexSet indexSetWithIndex:TSMessage_Messages]];
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:platform connectionState:eTSBleStateConnected peripheral:device error:nil
        hasBinding:YES sessionReady:YES connectionGeneration:1];
    [self.page ts_startSession:snapshot service:self.service];
    if (platform == eTSSDKTypeFIT) {
        self.service.support(@[[TSMessageModel modelWithType:TSMessage_Phone enable:YES],
                               [TSMessageModel modelWithType:TSMessage_Messages enable:YES]], nil);
        [self drainMainQueue];
    }
}

// 返回设置快照，允许空字典表示 Fit 全关。
- (void)completeRead:(NSDictionary<NSNumber *, NSNumber *> *)values {
    NSMutableArray *models = [NSMutableArray array];
    for (NSNumber *type in values) {
        [models addObject:[TSMessageModel modelWithType:type.integerValue enable:values[type].boolValue]];
    }
    self.service.read(models, nil);
    [self drainMainQueue];
}

- (UISwitch *)master { return [self.page valueForKeyPath:@"headerView.masterSwitch"]; }
- (UITableView *)table { return [self.page valueForKey:@"tableView"]; }
- (TSMessageSwitchCell *)row:(NSInteger)row {
    return (TSMessageSwitchCell *)[self.page tableView:self.table cellForRowAtIndexPath:[NSIndexPath indexPathForRow:row inSection:0]];
}
- (void)toggleAll:(BOOL)enabled {
    id<TSMessageHeaderTestActions> header = [self.page valueForKey:@"headerView"];
    NSArray *actions = [self.master actionsForTarget:header forControlEvent:UIControlEventValueChanged];
    XCTAssertTrue([actions containsObject:NSStringFromSelector(@selector(onMasterSwitchChanged:))]);
    self.master.on = enabled;
    [header onMasterSwitchChanged:self.master];
}

// Fit 全关时仍可编辑，提交后以设备读回为准。
- (void)testFitAllOffCanEnableAll {
    [self startPlatform:eTSSDKTypeFIT];
    [self completeRead:@{}];
    XCTAssertEqual([self.table numberOfRowsInSection:0], 2);
    XCTAssertTrue(self.master.enabled);
    XCTAssertFalse(self.master.isOn);
    [self toggleAll:YES];
    [self completeRead:@{}];
    NSDictionary *allOn = @{@(TSMessage_Phone): @YES, @(TSMessage_Messages): @YES};
    XCTAssertEqualObjects(self.service.payload, allOn);
    self.service.written(YES, nil);
    [self drainMainQueue];
    XCTAssertNil(self.page.toastResult);
    [self completeRead:allOn];
    XCTAssertEqualObjects(self.page.toastResult, @YES);
    XCTAssertTrue(self.master.isOn);
    XCTAssertTrue(self.master.enabled);
}

// 写入应答成功但设备仍返回全关时，显示真实状态并提示失败。
- (void)testFitDoesNotReportSuccessWhenReadbackDiffers {
    [self startPlatform:eTSSDKTypeFIT];
    [self completeRead:@{}];
    [self toggleAll:YES];
    [self completeRead:@{}];
    self.service.written(YES, nil);
    [self drainMainQueue];
    [self completeRead:@{}];
    XCTAssertEqualObjects(self.page.toastResult, @NO);
    XCTAssertFalse(self.master.isOn);
    XCTAssertTrue(self.master.enabled);
}

// 未取得状态前禁止写入，重试后同一页面可恢复。
- (void)testFailedReadCannotSubmitAnEmptyList {
    [self startPlatform:eTSSDKTypeFIT];
    self.service.read(nil, [NSError errorWithDomain:@"TSMessageTest" code:1 userInfo:nil]);
    [self drainMainQueue];
    XCTAssertFalse(self.master.enabled);
    [self toggleAll:YES];
    XCTAssertEqual(self.service.reads, 1u);
    XCTAssertNil(self.service.payload);
    XCTAssertNotNil(self.page.navigationItem.rightBarButtonItem);
    [self startPlatform:eTSSDKTypeFIT];
    [self completeRead:@{@(TSMessage_Phone): @YES}];
    XCTAssertTrue(self.master.enabled);
    XCTAssertFalse(self.master.isOn);
}

// 只操作当前行；保留隐藏位和写前刚改变的电话状态，失败后恢复。
- (void)testNpkSerializesChangesAndRestoresFailedWrite {
    [self startPlatform:eTSSDKTypeTPB];
    NSDictionary *initial = @{@(TSMessage_Phone): @NO, @(TSMessage_Messages): @NO, @(TSMessage_WeChat): @YES};
    [self completeRead:initial];
    XCTAssertEqual(self.table.numberOfSections, 1);
    XCTAssertEqual([self.table numberOfRowsInSection:0], 2);
    [self row:1].onSwitchChanged(YES);
    [self row:0].onSwitchChanged(YES);
    XCTAssertEqual(self.service.reads, 2u);
    XCTAssertFalse(self.master.enabled);
    TSMessageModel *phone = [TSMessageModel modelWithType:TSMessage_Phone enable:YES];
    self.service.notify(@[phone], nil);
    [self drainMainQueue];
    [self completeRead:initial];
    XCTAssertNil(self.service.payload);
    NSDictionary *latest = @{@(TSMessage_Phone): @YES, @(TSMessage_Messages): @NO, @(TSMessage_WeChat): @YES};
    [self completeRead:latest];
    NSDictionary *expected = @{@(TSMessage_Phone): @YES, @(TSMessage_Messages): @YES, @(TSMessage_WeChat): @YES};
    XCTAssertEqualObjects(self.service.payload, expected);
    self.service.written(NO, [NSError errorWithDomain:@"TSMessageTest" code:2 userInfo:nil]);
    [self drainMainQueue];
    [self completeRead:latest];
    XCTAssertTrue(self.master.enabled);
    UISwitch *smsSwitch = [[self row:1] valueForKey:@"toggle"];
    XCTAssertTrue(smsSwitch.enabled);
    XCTAssertFalse(smsSwitch.isOn);
    [self row:0].onSwitchChanged(NO);
    [self completeRead:latest];
    XCTAssertEqualObjects(self.service.payload, initial);
}

// 当前连接的设备上报刷新列表，上一连接的延迟上报无效。
- (void)testNpkAppliesOnlyCurrentDeviceEvents {
    [self startPlatform:eTSSDKTypeTPB];
    TSMessageListBlock stale = self.service.notify;
    [self startPlatform:eTSSDKTypeTPB];
    [self completeRead:@{@(TSMessage_Phone): @NO, @(TSMessage_Messages): @NO}];
    NSArray *models = @[[TSMessageModel modelWithType:TSMessage_Phone enable:YES],
                        [TSMessageModel modelWithType:TSMessage_Messages enable:YES]];
    stale(models, nil);
    [self drainMainQueue];
    XCTAssertFalse(self.master.isOn);
    self.service.notify(models, nil);
    [self drainMainQueue];
    XCTAssertTrue(self.master.isOn);
}
@end
