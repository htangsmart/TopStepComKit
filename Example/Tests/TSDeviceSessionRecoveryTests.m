//
//  TSDeviceSessionRecoveryTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import <objc/runtime.h>
#import "../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../TopStepComKit-Git/Source/Ble/TSDeviceBindingStore.h"

// 通过协调器实际使用的连接状态入口驱动重连。
@interface TSDeviceCoordinator (SessionRecoveryTesting)
// 投递本次初始化对应的状态。
- (void)handleConnectionState:(TSBleConnectionState)state error:(NSError *)error sdkGeneration:(NSUInteger)generation;
// 以注入的连接器交付初始化结果。
- (void)handleInitializationResult:(BOOL)success
                             error:(NSError *)error
                           sdkType:(TSSDKType)sdkType
                     sdkGeneration:(NSUInteger)generation;
@end

// 提供一条不依赖蓝牙的在线连接。
@interface TSRecoveryConnector : NSObject
// 捕获 SDK 结果以控制状态监听和请求完成的先后顺序。
@property (nonatomic, copy) TSCompletionBlock connectionResult;
@property (nonatomic, copy) TSCompletionBlock disconnectResult;
@property (nonatomic, copy) TSCompletionBlock unbindResult;
@property (nonatomic, assign) NSUInteger connectCount;
@property (nonatomic, assign) NSUInteger disconnectCount;
@property (nonatomic, assign) BOOL offline;
@property (nonatomic, assign) NSUInteger scanCount;
@property (nonatomic, copy) TSBleConnectionStateBlock listener;
@property (nonatomic, copy) TSBleConnectionStateBlock stateQuery;
@end

@implementation TSRecoveryConnector

// 控制器完成准备时始终可以访问设备。
- (BOOL)isConnected {
    return !self.offline;
}

// 验证非 Fit 平台的扫描桥接传参和完成原因。
- (void)startSearchPeripheralWithParam:(TSPeripheralScanParam *)param
                   discoverPeripheral:(TSScanDiscoveryBlock)discover
                           completion:(TSScanCompletionBlock)completion {
    self.scanCount += 1;
    completion(eTSScanCompleteReasonTimeout, nil);
}

// 不发真实连接。
- (void)connectWithPeripheral:(TSPeripheral *)peripheral
                       param:(TSPeripheralConnectParam *)param
                  completion:(TSCompletionBlock)completion {
    self.connectCount += 1;
    self.connectionResult = completion;
}

// 模拟注册状态监听。
- (void)registerConnectionStateDidChanged:(TSBleConnectionStateBlock)listener {
    self.listener = listener;
}

// 让测试决定何时交付初始化查询。
- (void)getConnectState:(TSBleConnectionStateBlock)callback {
    self.stateQuery = callback;
}

// 由测试控制物理释放时机。
- (void)disconnectCompletion:(TSCompletionBlock)completion {
    self.disconnectCount += 1;
    self.disconnectResult = completion;
}

// 保留当前解绑操作。
- (void)unbindPeripheralCompletion:(TSCompletionBlock)completion {
    self.unbindResult = completion;
}

@end

// 不接触真实账号和偏好设置。
@interface TSRecoveryBindingStore : TSDeviceBindingStore
@property (nonatomic, strong) TSDeviceBindingRecord *record;
@property (nonatomic, assign) BOOL failSave;
@end

@implementation TSRecoveryBindingStore

// 返回测试中的唯一绑定。
- (TSDeviceBindingRecord *)bindingRecord {
    return self.record;
}

// 模拟落盘成功或失败。
- (void)saveBindingRecord:(TSDeviceBindingRecord *)record {
    if (!self.failSave) {
        self.record = record;
    }
}

// 模拟清除本地绑定。
- (void)clearBindingRecord {
    self.record = nil;
}

@end

// 不触碰应用单例，使用同一台设备并由测试决定各轮准备的完成顺序。
@interface TSRecoveryCoordinator : TSDeviceCoordinator
// 目标设备在重连前后保持不变。
@property (nonatomic, strong) TSPeripheral *device;
// 按发起顺序收集校时回调。
@property (nonatomic, strong) NSMutableArray<dispatch_block_t> *preparations;
// 允许在发布通知的同步调用栈重入。
@property (nonatomic, copy) dispatch_block_t onSnapshot;
@property (nonatomic, strong) TSRecoveryConnector *activeTestConnector;
@end

@implementation TSRecoveryCoordinator

#pragma mark - 生命周期

// 为每个测试创建独立实例，避免修改真实连接和监听。
+ (instancetype)allocWithZone:(struct _NSZone *)zone {
    return class_createInstance(self, 0);
}

#pragma mark - 私有方法

// 启动时使用独立连接器。
- (id<TSBleConnectInterface>)activeConnector {
    return (id<TSBleConnectInterface>)self.activeTestConnector;
}

// 不覆盖真实启动偏好。
- (void)rememberActiveSDKType:(TSSDKType)sdkType {
}

// 不向应用里的设备页面广播模拟状态。
- (void)postSnapshotDidChange {
    if (self.onSnapshot) {
        self.onSnapshot();
    }
}

// 保存回调供测试按指定顺序交付。
- (void)prepareDeviceWithCompletion:(dispatch_block_t)completion {
    [self.preparations addObject:[completion copy]];
}

// 重连时继续返回同一个对象，排除因设备标识变化而误通过。
- (TSPeripheral *)connectedPeripheralOrTarget:(TSPeripheral *)target {
    return self.device;
}

@end

// 验证同设备重连能让原弹幕索引与绿联配置使用的会话同时失效。
@interface TSDeviceSessionRecoveryTests : XCTestCase
// 独立协调器。
@property (nonatomic, strong) TSRecoveryCoordinator *coordinator;
@property (nonatomic, strong) TSRecoveryConnector *connector;
@property (nonatomic, strong) TSRecoveryBindingStore *store;
@end

@implementation TSDeviceSessionRecoveryTests

#pragma mark - 生命周期

// 从 SDK 已经初始化且设备尚未就绪开始。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.coordinator = [[TSRecoveryCoordinator alloc] init];
    self.coordinator.device = [[TSPeripheral alloc] init];
    self.coordinator.preparations = [NSMutableArray array];
    TSDeviceConnectionSnapshot *initial = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                                                           activeSDKType:eTSSDKTypeFIT
                                                                         connectionState:eTSBleStateDisconnected
                                                                              peripheral:nil
                                                                                   error:nil
                                                                              hasBinding:NO
                                                                            sessionReady:NO
                                                                    connectionGeneration:0];
    [self.coordinator setValue:initial forKey:@"snapshot"];
    self.connector = [[TSRecoveryConnector alloc] init];
    self.coordinator.activeTestConnector = self.connector;
    self.store = [[TSRecoveryBindingStore alloc] init];
    [self.coordinator setValue:self.connector forKey:@"connector"];
    [self.coordinator setValue:self.store forKey:@"bindingStore"];
}

#pragma mark - 连接状态回归

// 快速重连只收到认证中和已连接，也必须重新准备并递增业务连接序号。
- (void)testAuthenticationInvalidatesReadySessionForSameDevice {
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    self.coordinator.preparations.firstObject();
    TSDeviceConnectionSnapshot *original = self.coordinator.snapshot;
    XCTAssertTrue(original.isReady);
    [self publish:eTSBleStateAuthenticating];
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.snapshot.peripheral, original.peripheral);
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, original.connectionGeneration + 1);
}

// 旧连接的迟到校时回调不占用新连接，也不能提前完成新一轮准备。
- (void)testOldCompletionCannotFinishOrBlockNewPreparation {
    [self publish:eTSBleStateConnected];
    [self publish:eTSBleStateDisconnected];
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    self.coordinator.preparations.firstObject();
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, 1u);
    self.coordinator.preparations.firstObject();
    self.coordinator.preparations.lastObject();
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, 1u);
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
}

#pragma mark - 私有方法

// 使用统一 Demo 用户和测试设备发起显式连接。
- (void)connectWithCompletion:(TSCompletionBlock)completion {
    self.coordinator.device.systemInfo.mac = @"00:01:02:03:04:05";
    TSPeripheralConnectParam *param = [TSPeripheralConnectParam paramWithUserId:TSDemoDefaultUserIdentifier];
    [self.coordinator connectPeripheral:self.coordinator.device param:param completion:completion];
}

// 模拟初始化完成，只使用内存绑定和假连接器。
- (void)startFromBindingPaused:(BOOL)paused user:(NSString *)user {
    [self startFromBindingPaused:paused user:user sdkType:eTSSDKTypeFIT];
}

// 用平台原本的重连规则初始化。
- (void)startFromBindingPaused:(BOOL)paused user:(NSString *)user sdkType:(TSSDKType)sdkType {
    TSDeviceBindingRecord *binding = [[TSDeviceBindingRecord alloc] init];
    binding.sdkType = sdkType;
    binding.userIdentifier = user;
    binding.macAddress = @"00:01:02:03:04:05";
    binding.automaticReconnectPaused = paused;
    self.store.record = binding;
    TSDeviceConnectionSnapshot *snapshot =
        [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateInitializing
                                           activeSDKType:sdkType
                                         connectionState:eTSBleStateDisconnected
                                              peripheral:nil
                                                   error:nil
                                              hasBinding:YES
                                            sessionReady:NO
                                    connectionGeneration:0];
    [self.coordinator setValue:snapshot forKey:@"snapshot"];
    [self.coordinator setValue:nil forKey:@"connector"];
    [self.coordinator setValue:@1 forKey:@"sdkGeneration"];
    [self.coordinator handleInitializationResult:YES error:nil sdkType:sdkType sdkGeneration:1];
}

// 等待已排队的主线程事件，避免使用固定延时。
- (void)drainMainQueue {
    XCTestExpectation *drained = [self expectationWithDescription:@"main queue drained"];
    dispatch_async(dispatch_get_main_queue(), ^{
        [drained fulfill];
    });
    [self waitForExpectations:@[drained] timeout:1];
}

// 使用初始化后的第一代 SDK 投递连接事件。
- (void)publish:(TSBleConnectionState)state {
    [self.coordinator handleConnectionState:state error:nil sdkGeneration:0];
}

#pragma mark - 跨请求与授权回归

// 其他平台还在准备时先收到解绑断开，解绑命令必须独立结束并释放占用。
- (void)testNpkDisconnectBeforeUnbindResponseReleasesOperation {
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier sdkType:eTSSDKTypeTPB];
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.connector.connectCount, 1u);
    self.connector.listener(eTSBleStateConnected, nil);
    self.connector.connectionResult(YES, nil);
    XCTestExpectation *unbound = [self expectationWithDescription:@"unbind is independent"];
    [self.coordinator unbindWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        [unbound fulfill];
    }];
    self.connector.listener(eTSBleStateDisconnected, nil);
    self.connector.unbindResult(YES, nil);
    [self waitForExpectations:@[unbound] timeout:1];
    self.coordinator.preparations.firstObject();
    XCTAssertNil(self.store.record);
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    XCTAssertEqual(self.connector.connectCount, 2u);
}

// 其他平台的失败请求不能为随后的独立连接保存绑定。
- (void)testFirmwarePlatformDoesNotReuseFailedBindingIntent {
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier sdkType:eTSSDKTypeFW];
    [self.store clearBindingRecord];
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    self.connector.listener(eTSBleStateDisconnected, nil);
    self.connector.connectionResult(NO, nil);
    self.connector.listener(eTSBleStateConnected, nil);
    self.coordinator.preparations.lastObject();
    XCTAssertNil(self.store.record);
}

// 非 Fit 请求在校时期间失败时，旧校时回调不能占用或完成下一次连接。
- (void)testNpkConnectionFailureDuringPreparationAllowsRetry {
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier sdkType:eTSSDKTypeTPB];
    [self.store clearBindingRecord];
    XCTestExpectation *failed = [self expectationWithDescription:@"first connection failed"];
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        [failed fulfill];
    }];
    self.connector.listener(eTSBleStateConnected, nil);
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    self.connector.connectionResult(NO, nil);
    [self waitForExpectations:@[failed] timeout:1];
    XCTAssertEqual(self.coordinator.snapshot.connectionState, eTSBleStateDisconnected);

    XCTestExpectation *ready = [self expectationWithDescription:@"retry ready"];
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        [ready fulfill];
    }];
    XCTAssertEqual(self.connector.connectCount, 2u);
    self.connector.listener(eTSBleStateConnected, nil);
    self.connector.connectionResult(YES, nil);
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    self.coordinator.preparations.firstObject();
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    XCTAssertNil(self.store.record);
    self.coordinator.preparations.lastObject();
    [self waitForExpectations:@[ready] timeout:1];
    XCTAssertTrue(self.coordinator.snapshot.isReady);
}

// Fit 断开后恢复已开始校时，原请求的失败只结束该次请求。
- (void)testFitLateFailureDuringRecoveryPreservesPreparation {
    XCTestExpectation *failed = [self expectationWithDescription:@"original request failed"];
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        [failed fulfill];
    }];
    [self publish:eTSBleStateDisconnected];
    [self publish:eTSBleStateConnected];
    self.connector.connectionResult(NO, nil);
    [self waitForExpectations:@[failed] timeout:1];
    XCTAssertEqual(self.coordinator.snapshot.connectionState, eTSBleStateConnected);
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    self.coordinator.preparations.firstObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqualObjects(self.store.record.macAddress, self.coordinator.device.systemInfo.mac);
}

// 正常非 Fit 扫描、启动重连与断开失败不能改变原在线会话。
- (void)testNpkScanAndFailedDisconnectPreserveSession {
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier sdkType:eTSSDKTypeTPB];
    XCTestExpectation *scan = [self expectationWithDescription:@"scan"];
    [self.coordinator startScanWithParam:[TSPeripheralScanParam new] discoverPeripheral:^(TSPeripheral *peripheral) {}
                             completion:^(TSScanCompletionReason reason, NSError *error) {
        XCTAssertEqual(reason, eTSScanCompleteReasonTimeout);
        [scan fulfill];
    }];
    [self waitForExpectations:@[scan] timeout:1];
    XCTAssertEqual(self.connector.scanCount, 1u);
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    [self drainMainQueue];
    self.coordinator.device.systemInfo.mac = self.store.record.macAddress;
    self.connector.listener(eTSBleStateConnected, nil);
    self.connector.connectionResult(YES, nil);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTestExpectation *failed = [self expectationWithDescription:@"disconnect rejected"];
    [self.coordinator disconnectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        [failed fulfill];
    }];
    self.connector.disconnectResult(NO, nil);
    [self waitForExpectations:@[failed] timeout:1];
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertFalse(self.store.record.automaticReconnectPaused);
}

// C 先到、S4 稍后到时以实际就绪来完成准备，不要在同栈误判断开。
- (void)testCompletionBeforeConnectedListenerWaitsForReadiness {
    XCTestExpectation *ready = [self expectationWithDescription:@"state follows completion"];
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        [ready fulfill];
    }];
    self.connector.offline = YES;
    self.connector.connectionResult(YES, nil);
    self.connector.offline = NO;
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    [self waitForExpectations:@[ready] timeout:1];
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
}

// OFF 的完成晚于新一轮 S1 到达时，禁止旧结果把恢复流程打回断开。
- (void)testLateFailureCannotReplaceNewerConnectingState {
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateDisconnected];
    [self publish:eTSBleStateConnecting];
    self.connector.connectionResult(NO, nil);
    XCTAssertEqual(self.coordinator.snapshot.connectionState, eTSBleStateConnecting);
}

// TC-RACE-004。Ready 监听中立即连接，较旧的初始化查询不应覆盖当前状态。
- (void)testReadyCallbackCanConnectBeforeStaleStartupQuery {
    __weak typeof(self) weakSelf = self;
    self.coordinator.onSnapshot = ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        strongSelf.coordinator.onSnapshot = nil;
        XCTAssertNotNil(strongSelf.connector.listener);
        [strongSelf connectWithCompletion:^(BOOL success, NSError *error) {}];
    };
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier];
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.connector.connectCount, 1u);
    XCTAssertEqual(self.coordinator.snapshot.connectionState, eTSBleStateConnecting);
}

// TC-FLOW-002。有效的启动绑定只触发一次恢复请求。
- (void)testStartupReconnectsOnceWithMatchingBinding {
    [self startFromBindingPaused:NO user:TSDemoDefaultUserIdentifier];
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.connector.connectCount, 1u);
}

// TC-FLOW-010。暂停标记跨初始化有效。
- (void)testPausedBindingDoesNotReconnectAtLaunch {
    [self startFromBindingPaused:YES user:TSDemoDefaultUserIdentifier];
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    self.connector.listener(eTSBleStateConnected, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.connector.connectCount, 0u);
    XCTAssertEqual(self.coordinator.preparations.count, 0u);
    XCTAssertTrue(self.store.record.automaticReconnectPaused);
}

// TC-FLOW-007。归属不明的绑定不得替换成 Demo 用户。
- (void)testDifferentUserIsNotRewrittenOnLaunch {
    [self startFromBindingPaused:NO user:@"another-user"];
    self.connector.stateQuery(eTSBleStateDisconnected, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.connector.connectCount, 0u);
    XCTAssertEqualObjects(self.store.record.userIdentifier, @"another-user");
}

// TC-RACE-012。解绑失败后已开启新操作，旧成功不得删除新记录。
- (void)testLateUnbindSuccessCannotClearNewBinding {
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    [self.coordinator unbindWithCompletion:^(BOOL success, NSError *error) {}];
    TSCompletionBlock oldResult = self.connector.unbindResult;
    oldResult(NO, nil);
    [self drainMainQueue];
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    [self.coordinator unbindWithCompletion:^(BOOL success, NSError *error) {}];
    oldResult(YES, nil);
    [self drainMainQueue];
    XCTAssertNotNil(self.store.record);
    self.connector.unbindResult(YES, nil);
    [self drainMainQueue];
    XCTAssertNil(self.store.record);
}

// TC-FLOW-008。显式请求失败后独立的蓝牙恢复仍须提交绑定。
- (void)testRecoveryAfterBluetoothOffSavesBindingWithoutCompletingOriginalTwice {
    XCTestExpectation *failure = [self expectationWithDescription:@"ordinary request fails once"];
    failure.assertForOverFulfill = YES;
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        XCTAssertEqual(error.code, 9201);
        [failure fulfill];
    }];
    NSError *off = [NSError errorWithDomain:@"TSBleErrorDomain" code:9201 userInfo:@{NSLocalizedDescriptionKey: @"Off"}];
    [self.coordinator handleConnectionState:eTSBleStateDisconnected error:off sdkGeneration:0];
    self.connector.connectionResult(NO, off);
    [self waitForExpectations:@[failure] timeout:1];
    XCTAssertNil(self.store.record);
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqualObjects(self.store.record.userIdentifier, TSDemoDefaultUserIdentifier);
    XCTAssertEqualObjects(self.store.record.macAddress, self.coordinator.device.systemInfo.mac);
    XCTAssertEqual(self.connector.connectCount, 1u);
}

// TC-RESET-009、TC-RACE-006。临时离线后重绑成功，同一设备的两个等待者各收到一次结果。
- (void)testTemporaryRebindDisconnectKeepsBothCallersUntilSessionReady {
    XCTestExpectation *ready = [self expectationWithDescription:@"both waiters"];
    ready.expectedFulfillmentCount = 2;
    ready.assertForOverFulfill = YES;
    TSCompletionBlock completion = ^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        XCTAssertNil(error);
        [ready fulfill];
    };
    [self connectWithCompletion:completion];
    [self publish:eTSBleStateDisconnected];
    [self connectWithCompletion:completion];
    [self publish:eTSBleStateConnected];
    self.connector.connectionResult(YES, nil);
    self.coordinator.preparations.lastObject();
    [self waitForExpectations:@[ready] timeout:1];
    XCTAssertEqual(self.connector.connectCount, 1u);
    XCTAssertTrue(self.coordinator.snapshot.isReady);
}

// SDK 已确认成功但连接监听未送达时，核对真实可用性后完成一次准备。
- (void)testConfirmedConnectionRecoversMissingStateNotification {
    XCTestExpectation *ready = [self expectationWithDescription:@"ready"];
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        [ready fulfill];
    }];
    self.connector.connectionResult(YES, nil);
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    self.coordinator.preparations.lastObject();
    [self waitForExpectations:@[ready] timeout:1];
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    XCTAssertTrue(self.coordinator.snapshot.isReady);
}

// TC-RACE-004。同步回调中断开后外层不能继续提交旧请求。
- (void)testSynchronousDisconnectBeforeSubmissionPreventsStaleConnect {
    XCTestExpectation *cancelled = [self expectationWithDescription:@"cancelled"];
    __weak TSRecoveryCoordinator *coordinator = self.coordinator;
    self.coordinator.onSnapshot = ^{
        coordinator.onSnapshot = nil;
        [coordinator disconnectWithCompletion:^(BOOL success, NSError *error) {}];
    };
    [self connectWithCompletion:^(BOOL success, NSError *error) {
        XCTAssertFalse(success);
        XCTAssertEqual(error.code, TSDeviceCoordinatorErrorOperationCancelled);
        [cancelled fulfill];
    }];
    [self waitForExpectations:@[cancelled] timeout:1];
    XCTAssertEqual(self.connector.connectCount, 0u);
    XCTAssertEqual(self.connector.disconnectCount, 1u);
    XCTAssertFalse(self.coordinator.snapshot.isReady);
}

// TC-FLOW-010、TC-RACE-010。持久化暂停早于调用底层，迟到的已连接不能激活会话。
- (void)testRepeatedDisconnectPersistsPauseAndReportsBothResults {
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    XCTestExpectation *released = [self expectationWithDescription:@"both disconnects finished"];
    released.expectedFulfillmentCount = 2;
    released.assertForOverFulfill = YES;
    TSCompletionBlock completion = ^(BOOL success, NSError *error) {
        XCTAssertTrue(success);
        [released fulfill];
    };
    [self.coordinator disconnectWithCompletion:completion];
    [self.coordinator disconnectWithCompletion:completion];
    XCTAssertTrue(self.store.record.automaticReconnectPaused);
    XCTAssertEqual(self.connector.disconnectCount, 1u);
    self.connector.disconnectResult(YES, nil);
    [self waitForExpectations:@[released] timeout:1];
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    [self.coordinator reconnectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.lastObject();
    XCTAssertFalse(self.store.record.automaticReconnectPaused);
    XCTAssertTrue(self.coordinator.snapshot.isReady);
}

// TC-EDGE-013。忘记设备后旧的准备结果不能重新创建绑定。
- (void)testForgetDuringClockSetupSuppressesLateSession {
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    [self.coordinator clearLocalBinding];
    self.coordinator.preparations.firstObject();
    [self publish:eTSBleStateConnected];
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    XCTAssertNil(self.store.record);
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
}

// TC-RACE-016。绑定写入失败时不发布可用会话，重新准备后恢复。
- (void)testFailedBindingSaveMustNotReportReady {
    self.store.failSave = YES;
    [self connectWithCompletion:^(BOOL success, NSError *error) {}];
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.firstObject();
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    XCTAssertNil(self.store.record);
    self.store.failSave = NO;
    [self publish:eTSBleStateConnected];
    self.coordinator.preparations.firstObject();
    XCTAssertNil(self.store.record);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, 1u);
}

@end
