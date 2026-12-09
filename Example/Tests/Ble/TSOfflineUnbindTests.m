#import <XCTest/XCTest.h>
#import <objc/runtime.h>
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceBindingStore.h"
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"

@interface TSOfflineUnbindBindingStore : TSDeviceBindingStore
/** 当前测试的绑定记录 */
@property (nonatomic, strong) TSDeviceBindingRecord *record;
@end

@implementation TSOfflineUnbindBindingStore
- (TSDeviceBindingRecord *)bindingRecord { return self.record; }
- (void)clearBindingRecord { self.record = nil; }
@end

@interface TSOfflineUnbindConnector : NSObject
/** 由测试控制断开结果的回调 */
@property (nonatomic, copy) TSCompletionBlock confirmDisconnect;
@end

@implementation TSOfflineUnbindConnector
- (void)disconnectCompletion:(TSCompletionBlock)completion {
    self.confirmDisconnect = completion;
}
@end

@interface TSOfflineUnbindTests : XCTestCase
@property (nonatomic, strong) TSDeviceCoordinator *coordinator;
@property (nonatomic, strong) TSOfflineUnbindConnector *connector;
@property (nonatomic, strong) TSOfflineUnbindBindingStore *store;
@end

@implementation TSOfflineUnbindTests

/** 使用独立协调器与内存绑定记录，避免触碰宿主应用的设备与偏好 */
- (void)setUp {
    [super setUp];
    self.coordinator = class_createInstance(TSDeviceCoordinator.class, 0);
    self.connector = [[TSOfflineUnbindConnector alloc] init];
    self.store = [[TSOfflineUnbindBindingStore alloc] init];
    self.store.record = [[TSDeviceBindingRecord alloc] init];
    self.store.record.sdkType = eTSSDKTypeFIT;
    [self.coordinator setValue:self.connector forKey:@"connector"];
    [self.coordinator setValue:self.store forKey:@"bindingStore"];
}

/** 模拟当前 FIT 设备正在连接，或刚超时正在等待重试 */
- (void)setConnectionState:(TSBleConnectionState)state {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeFIT connectionState:state peripheral:nil error:nil hasBinding:YES
        sessionReady:NO connectionGeneration:0];
    [self.coordinator setValue:snapshot forKey:@"snapshot"];
}

/** 只有断开成功后才能广播绑定清除，通知观察者此时应能看到最终快照 */
- (void)verifyUnbindFromState:(TSBleConnectionState)state {
    [self setConnectionState:state];
    XCTestExpectation *finished = [self expectationWithDescription:@"Offline unbind completed"];
    __block NSUInteger notifications = 0;
    id observer = [NSNotificationCenter.defaultCenter addObserverForName:TSDeviceBindingDidClearNotification
        object:self.coordinator queue:nil usingBlock:^(NSNotification *note) {
        notifications += 1;
        XCTAssertNil(self.store.record);
        XCTAssertFalse(self.coordinator.snapshot.hasBinding);
        XCTAssertEqual(self.coordinator.snapshot.connectionState, eTSBleStateDisconnected);
    }];
    [self.coordinator clearLocalBindingWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        XCTAssertNil(error);
        XCTAssertEqual(notifications, 1u);
        [finished fulfill];
    }];
    XCTAssertNotNil(self.store.record);
    XCTAssertEqual(notifications, 0u);
    XCTAssertNotNil(self.connector.confirmDisconnect);
    if (self.connector.confirmDisconnect) {
        self.connector.confirmDisconnect(YES, nil);
    }
    [self waitForExpectations:@[finished] timeout:1.0];
    [NSNotificationCenter.defaultCenter removeObserver:observer];
}

/** FIT 正在回连时，应先取消活动请求 */
- (void)testUnbindDuringReconnect {
    XCTestExpectation *cancelled = [self expectationWithDescription:@"Pending reconnect cancelled"];
    TSCompletionBlock connectCompletion = ^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        XCTAssertEqual(error.code, TSDeviceCoordinatorErrorOperationCancelled);
        [cancelled fulfill];
    };
    [self.coordinator setValue:connectCompletion forKey:@"pendingConnectCompletion"];
    [self.coordinator setValue:@YES forKey:@"connectionOperationInProgress"];
    [self verifyUnbindFromState:eTSBleStateConnecting];
    [self waitForExpectations:@[cancelled] timeout:1.0];
}

/** 快照已经断开时，仍要取消待执行的下一次回连 */
- (void)testUnbindBetweenRetries {
    [self verifyUnbindFromState:eTSBleStateDisconnected];
}

/** 失败时保留绑定，新的解绑请求可重试，上一轮的迟到回调必须无效 */
- (void)testFailedDisconnectPreservesBindingForRetry {
    [self setConnectionState:eTSBleStateDisconnected];
    NSError *failure = [NSError errorWithDomain:@"TSOfflineUnbindTest" code:1
                                       userInfo:@{NSLocalizedDescriptionKey: @"Disconnect failed"}];
    TSDeviceBindingRecord *originalBinding = self.store.record;
    XCTestExpectation *failed = [self expectationWithDescription:@"Disconnect failure returned"];
    [self.coordinator clearLocalBindingWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        XCTAssertEqualObjects(error, failure);
        XCTAssertEqual(self.store.record, originalBinding);
        [failed fulfill];
    }];
    TSCompletionBlock firstAttempt = self.connector.confirmDisconnect;
    XCTAssertNotNil(firstAttempt);
    if (!firstAttempt) return;
    firstAttempt(NO, failure);
    [self waitForExpectations:@[failed] timeout:1.0];

    XCTestExpectation *retried = [self expectationWithDescription:@"Second disconnect confirmed"];
    [self.coordinator clearLocalBindingWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        XCTAssertNil(self.store.record);
        [retried fulfill];
    }];
    firstAttempt(YES, nil);
    dispatch_async(dispatch_get_main_queue(), ^{
        XCTAssertEqual(self.store.record, originalBinding);
        self.connector.confirmDisconnect(YES, nil);
    });
    [self waitForExpectations:@[retried] timeout:1.0];
}

@end
