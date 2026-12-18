//
//  TSDeviceCoordinator.m
//  TopStepComKit_Example
//
//  Created by Codex on 2026/8/30.
//

#import "TSDeviceCoordinator.h"

#import <TargetConditionals.h>

#import "TSDeviceBindingStore.h"
#import "TSDeviceConnectionWorkflow.h"
#import "TSAIProviderSelection.h"

NSString * const TSDemoDefaultUserIdentifier = @"demo_user_001";
NSErrorDomain const TSDeviceCoordinatorErrorDomain = @"com.topstep.demo.device-coordinator";
NSNotificationName const TSDeviceConnectionSnapshotDidChangeNotification =
    @"TSDeviceConnectionSnapshotDidChangeNotification";
NSNotificationName const TSDeviceBindingDidClearNotification = @"TSDeviceBindingDidClearNotification";
NSString * const TSDeviceConnectionSnapshotUserInfoKey = @"TSDeviceConnectionSnapshotUserInfoKey";
NSNotificationName const TSDemoCameraActionDidReceiveNotification = @"TSDemoCameraActionDidReceiveNotification";
NSString * const TSDemoCameraActionUserInfoKey = @"TSDemoCameraActionUserInfoKey";

static NSString * const kTSLastInitializedSDKTypeKey = @"TSLastInitializedSDKType";
static NSString * const kTSPreferredSDKTypeKey = @"TSPreferredSDKType";
static NSTimeInterval const kTSDisconnectConfirmationTimeout = 30.0;
static NSString * const kTSDemoSDKLicense = @"abcdef1234567890abcdef1234567890";

@interface TSDeviceCoordinator ()

/** 最近一次设备连接快照 */
@property (nonatomic, strong, readwrite) TSDeviceConnectionSnapshot *snapshot;
/** 绑定记录存储 */
@property (nonatomic, strong) TSDeviceBindingStore *bindingStore;
/** 当前进程的连接器 */
@property (nonatomic, strong, nullable) id<TSBleConnectInterface> connector;
/** 等待当前初始化完成的回调 */
@property (nonatomic, strong) NSMutableArray *initializationCompletions;
/** 当前连接请求设备 */
@property (nonatomic, strong, nullable) TSPeripheral *pendingPeripheral;
/** 当前连接请求参数 */
@property (nonatomic, strong, nullable) TSPeripheralConnectParam *pendingConnectParam;
/** 当前连接请求结果回调 */
@property (nonatomic, copy, nullable) TSCompletionBlock pendingConnectCompletion;
/** 是否有连接请求正在执行 */
@property (nonatomic, assign) BOOL connectionOperationInProgress;
/** 是否正在等待当前连接器确认主动断开 */
@property (nonatomic, assign) BOOL disconnectInProgress;
/** 是否正在准备连接后会话 */
@property (nonatomic, assign) BOOL sessionPreparationInProgress;
/** 是否已启动首选 SDK 初始化 */
@property (nonatomic, assign) BOOL started;
/** 当前 SDK 初始化代次 */
@property (nonatomic, assign) NSUInteger sdkGeneration;
/** 当前连接请求代次 */
@property (nonatomic, assign) NSUInteger connectionOperationGeneration;
/** 当前连接状态代次 */
@property (nonatomic, assign) NSUInteger connectionStateGeneration;
/** 成功连接会话代次 */
@property (nonatomic, assign) NSUInteger connectionGeneration;
/** 已触发自动重连的 SDK 初始化代次 */
@property (nonatomic, assign) NSUInteger automaticReconnectGeneration;
/** 当前相机监听来源，避免多个页面覆盖 SDK 的单一回调 */
@property (nonatomic, strong, nullable) id<TSCameraInterface> cameraEventSource;
/** 相机监听所属的成功连接代次 */
@property (nonatomic, assign) NSUInteger cameraEventGeneration;

- (void)handleInitializationResult:(BOOL)success
                             error:(nullable NSError *)error
                           sdkType:(TSSDKType)sdkType
                     sdkGeneration:(NSUInteger)sdkGeneration;
- (void)finishInitializationCompletions:(BOOL)success error:(nullable NSError *)error;
- (void)bindActiveConnectorForSDKGeneration:(NSUInteger)sdkGeneration;
- (void)handleConnectionState:(TSBleConnectionState)connectionState
                        error:(nullable NSError *)error
                sdkGeneration:(NSUInteger)sdkGeneration;
- (void)prepareConnectedSessionIfNeeded;
- (void)finishPendingConnection:(BOOL)success error:(nullable NSError *)error;
- (void)publishConnectionState:(TSBleConnectionState)connectionState
                    peripheral:(nullable TSPeripheral *)peripheral
                  sessionReady:(BOOL)sessionReady
                         error:(nullable NSError *)error;
- (void)postSnapshotDidChange;
- (TSDeviceConnectionSnapshot *)snapshotWithSDKState:(TSDemoSDKState)sdkState
                                       activeSDKType:(TSSDKType)activeSDKType
                                     connectionState:(TSBleConnectionState)connectionState
                                          peripheral:(nullable TSPeripheral *)peripheral
                                        sessionReady:(BOOL)sessionReady
                                               error:(nullable NSError *)error;
- (TSKitConfigOptions *)configOptionsForSDKType:(TSSDKType)sdkType;
- (NSError *)coordinatorErrorWithCode:(TSDeviceCoordinatorErrorCode)code
                          description:(NSString *)description;
- (void)complete:(nullable TSCompletionBlock)completion
         success:(BOOL)success
           error:(nullable NSError *)error;

@end

static TSDeviceCoordinator *deviceCoordinator = nil;

@implementation TSDeviceCoordinator

#pragma mark - 生命周期

/** 获取共享协调器 */
+ (instancetype)sharedInstance {
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        deviceCoordinator = [[super allocWithZone:NULL] init];
    });
    return deviceCoordinator;
}

/** 保证 alloc 仍返回共享协调器 */
+ (instancetype)allocWithZone:(struct _NSZone *)zone {
    return [self sharedInstance];
}

/** 保证复制仍返回共享协调器 */
- (id)copyWithZone:(NSZone *)zone {
    return self;
}

/** 保证可变复制仍返回共享协调器 */
- (id)mutableCopyWithZone:(NSZone *)zone {
    return self;
}

/** 初始化协调器快照 */
- (instancetype)init {
    self = [super init];
    if (self) {
        _bindingStore = [[TSDeviceBindingStore alloc] init];
        _initializationCompletions = [NSMutableArray array];
        _snapshot = [self snapshotWithSDKState:TSDemoSDKStateIdle
                                 activeSDKType:eTSSDKTypeUnknow
                               connectionState:eTSBleStateDisconnected
                                    peripheral:nil
                                  sessionReady:NO
                                         error:nil];
    }
    return self;
}

#pragma mark - 公开方法

/** 启动并初始化当前进程唯一的 SDK Provider */
- (void)start {
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self start];
        });
        return;
    }
    if (self.started) {
        return;
    }
    self.started = YES;
    TSSDKType sdkType = [self preferredSDKType];
    [self initializeSDKType:sdkType completion:^(BOOL success, NSError *error) {
        if (!success) {
            TSLog(@"[TSDeviceCoordinator] 启动初始化失败: %@", error.localizedDescription);
        }
    }];
}

/** 返回当前 Demo 安全可用的 SDK 类型 */
- (NSArray<NSNumber *> *)availableSDKTypes {
#if TARGET_OS_SIMULATOR
    return @[@(eTSSDKTypeFIT)];
#else
    return @[@(eTSSDKTypeFIT), @(eTSSDKTypeFW), @(eTSSDKTypeTPB), @(eTSSDKTypeBuds)];
#endif
}

/** 返回是否存在绑定记录 */
- (BOOL)hasBinding {
    return [self.bindingStore bindingRecord] != nil;
}

/** 返回绑定记录的 SDK 类型 */
- (TSSDKType)boundSDKType {
    return [self.bindingStore bindingRecord].sdkType;
}

/** 选择绑定类型、用户偏好、上次成功类型或首个可用类型 */
- (TSSDKType)preferredSDKType {
    NSArray<NSNumber *> *availableTypes = [self availableSDKTypes];
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (record) {
        return record.sdkType;
    }
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    if ([defaults objectForKey:kTSPreferredSDKTypeKey]) {
        TSSDKType preferredType = (TSSDKType)[defaults integerForKey:kTSPreferredSDKTypeKey];
        if ([availableTypes containsObject:@(preferredType)]) {
            return preferredType;
        }
    }
    if ([defaults objectForKey:kTSLastInitializedSDKTypeKey]) {
        TSSDKType lastType = (TSSDKType)[defaults integerForKey:kTSLastInitializedSDKTypeKey];
        if ([availableTypes containsObject:@(lastType)]) {
            return lastType;
        }
    }
    return availableTypes.count > 0 ?
        (TSSDKType)availableTypes.firstObject.unsignedIntegerValue : eTSSDKTypeUnknow;
}

/** 初始化或立即切换到指定 SDK 类型 */
- (void)initializeSDKType:(TSSDKType)sdkType completion:(TSCompletionBlock)completion {
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self initializeSDKType:sdkType completion:completion];
        });
        return;
    }
    if (![[self availableSDKTypes] containsObject:@(sdkType)]) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorProviderUnavailable
                                            description:@"The selected SDK Provider is unavailable"];
        [self complete:completion success:NO error:error];
        return;
    }
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (record && record.sdkType != sdkType) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                            description:@"Unbind the current device before activating another SDK Provider"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (self.snapshot.sdkState == TSDemoSDKStateReady) {
        if (self.snapshot.activeSDKType == sdkType) {
            [self complete:completion success:YES error:nil];
            return;
        }
    }
    if (self.snapshot.sdkState == TSDemoSDKStateInitializing) {
        if (self.snapshot.activeSDKType != sdkType) {
            NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                                description:@"Wait for the current SDK initialization to finish"];
            [self complete:completion success:NO error:error];
        } else if (completion) {
            [self.initializationCompletions addObject:[completion copy]];
        }
        return;
    }
    if (self.connectionOperationInProgress || self.sessionPreparationInProgress || self.disconnectInProgress ||
        self.snapshot.connectionState != eTSBleStateDisconnected) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"Disconnect the current device before switching SDK Provider"];
        [self complete:completion success:NO error:error];
        return;
    }

    if (completion) {
        [self.initializationCompletions addObject:[completion copy]];
    }
    self.sdkGeneration += 1;
    NSUInteger sdkGeneration = self.sdkGeneration;
    if (self.snapshot.sdkState != TSDemoSDKStateIdle) {
        [self.connector stopSearchPeripheral];
        self.connector = nil;
    }
    self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateInitializing
                                 activeSDKType:sdkType
                               connectionState:eTSBleStateDisconnected
                                    peripheral:nil
                                  sessionReady:NO
                                         error:nil];
    [self postSnapshotDidChange];

    __weak typeof(self) weakSelf = self;
    [[TopStepComKit sharedInstance] initSDKWithConfigOptions:[self configOptionsForSDKType:sdkType]
                                                  completion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf handleInitializationResult:success
                                           error:error
                                         sdkType:sdkType
                                   sdkGeneration:sdkGeneration];
        });
    }];
}

/** 通过当前进程的连接器开始扫描 */
- (void)startScanWithParam:(TSPeripheralScanParam *)param
        discoverPeripheral:(TSScanDiscoveryBlock)discoverPeripheral
                completion:(TSScanCompletionBlock)completion {
    if (self.snapshot.sdkState != TSDemoSDKStateReady || !self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"Initialize an SDK Provider before scanning"];
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(eTSScanCompleteReasonSystemError, error);
        });
        return;
    }
    NSUInteger sdkGeneration = self.sdkGeneration;
    __weak typeof(self) weakSelf = self;
    [self.connector startSearchPeripheralWithParam:param
                                discoverPeripheral:^(TSPeripheral *peripheral) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration) {
                return;
            }
            discoverPeripheral(peripheral);
        });
    }
                                        completion:^(TSScanCompletionReason reason, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration) {
                return;
            }
            completion(reason, error);
        });
    }];
}

/** 停止当前扫描 */
- (void)stopScan {
    [self.connector stopSearchPeripheral];
}

// 创建连接参数时为 Buds 提供专用扩展对象。
- (TSPeripheralConnectParam *)connectionParametersWithUserIdentifier:(NSString *)userIdentifier {
    if (self.snapshot.activeSDKType == eTSSDKTypeBuds) {
        return [TSPeripheralConnectParam paramWithUserId:userIdentifier
                                                authCode:nil
                                              extraParam:[[TSBudsConnectExtraParam alloc] init]];
    }
    return [TSPeripheralConnectParam paramWithUserId:userIdentifier];
}

/** 通过唯一连接通道发起连接 */
- (void)connectPeripheral:(TSPeripheral *)peripheral
                    param:(TSPeripheralConnectParam *)param
               completion:(TSCompletionBlock)completion {
    if (self.snapshot.sdkState != TSDemoSDKStateReady || !self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The SDK is not ready"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (self.connectionOperationInProgress || self.sessionPreparationInProgress || self.disconnectInProgress) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"Another connection operation is in progress"];
        [self complete:completion success:NO error:error];
        return;
    }
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    TSSDKType activeType = self.snapshot.activeSDKType;
    if (record && record.sdkType != activeType) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                            description:@"The binding belongs to another SDK Provider"];
        [self complete:completion success:NO error:error];
        return;
    }

#if TS_BUDS_AI_INTEGRATION_AVAILABLE
    // 建连前仅准备项目参数，当前设备就绪后再按其上报的方案激活 AI。
    if (activeType == eTSSDKTypeBuds) {
        NSError *preparationError = [TSAIProviderSelection prepareBudsConnectionParameters:param
                                                                        projectIdentifier:peripheral.projectInfo.projectId];
        if (preparationError != nil) {
            [self complete:completion success:NO error:preparationError];
            return;
        }
    }
#endif
    self.pendingPeripheral = peripheral;
    self.pendingConnectParam = param;
    self.pendingConnectCompletion = [completion copy];
    self.connectionOperationInProgress = YES;
    [self publishConnectionState:eTSBleStateConnecting
                      peripheral:peripheral
                    sessionReady:NO
                           error:nil];

    NSUInteger sdkGeneration = self.sdkGeneration;
    self.connectionOperationGeneration += 1;
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    __weak typeof(self) weakSelf = self;
    [self.connector connectWithPeripheral:peripheral param:param completion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration ||
                strongSelf.connectionOperationGeneration != operationGeneration ||
                !strongSelf.connectionOperationInProgress) {
                return;
            }
            if (success) {
                [strongSelf logConnectedPeripheral:[TopStepComKit sharedInstance].connectedPeripheral ?: peripheral
                                            source:@"connectWithPeripheral 回调成功"];
                [strongSelf prepareConnectedSessionIfNeeded];
            } else {
                NSError *connectionError = error ?:
                    [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                                               description:@"The SDK connection request failed"];
                [strongSelf publishConnectionState:eTSBleStateDisconnected
                                         peripheral:nil
                                       sessionReady:NO
                                              error:connectionError];
                [strongSelf finishPendingConnection:NO error:connectionError];
            }
        });
    }];
}

/** 仅取消参数实例匹配的待完成请求，保留已就绪的设备会话 */
- (BOOL)cancelPendingConnectionWithParam:(TSPeripheralConnectParam *)param {
    if (!self.connectionOperationInProgress || self.pendingConnectParam != param || self.snapshot.isReady) {
        return NO;
    }
    [self disconnectWithCompletion:^(BOOL success, NSError *error) {
        TSLog(@"[TSDeviceCoordinator] 取消连接结果: %d, error: %@", success, error.localizedDescription);
    }];
    return YES;
}

/** 使用持久化绑定记录重连 */
- (void)reconnectWithCompletion:(TSCompletionBlock)completion {
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (!record) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingMissing
                                            description:@"No persisted device binding exists"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (self.snapshot.sdkState != TSDemoSDKStateReady ||
        self.snapshot.activeSDKType != record.sdkType) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"Initialize the bound SDK Provider before reconnecting"];
        [self complete:completion success:NO error:error];
        return;
    }

    if (![record.userIdentifier isEqualToString:TSDemoDefaultUserIdentifier]) {
        record.userIdentifier = TSDemoDefaultUserIdentifier;
        [self.bindingStore saveBindingRecord:record];
    }
    TSPeripheral *peripheral = [[TSPeripheral alloc] init];
    peripheral.systemInfo.mac = record.macAddress;
    peripheral.projectInfo.projectId = record.projectIdentifier;
    TSPeripheralConnectParam *param = [self connectionParametersWithUserIdentifier:TSDemoDefaultUserIdentifier];
    [self connectPeripheral:peripheral param:param completion:completion];
}

/** 主动断开并保留绑定记录 */
- (void)disconnectWithCompletion:(TSCompletionBlock)completion {
    [self disconnectClearingLocalBinding:NO completion:completion];
}

/** 在线解绑设备；离线场景由页面显式选择是否忘记本地绑定 */
- (void)unbindWithCompletion:(TSCompletionBlock)completion {
    if (self.disconnectInProgress) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"Wait for the current disconnection to finish"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (!self.connector || ![self.connector isConnected]) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorDeviceNotConnected
                                            description:@"Connect the device before unbinding it"];
        [self complete:completion success:NO error:error];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self.connector unbindPeripheralCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (success) {
                [strongSelf finishClearingLocalBinding];
            }
            [strongSelf complete:completion success:success error:error];
        });
    }];
}

/** 即使处于两次回连之间，也要让连接器确认已取消回连 */
- (void)clearLocalBindingWithCompletion:(TSCompletionBlock)completion {
    [self disconnectClearingLocalBinding:YES completion:completion];
}

#pragma mark - SDK 初始化处理

/** 处理当前 SDK 初始化结果 */
- (void)handleInitializationResult:(BOOL)success
                             error:(NSError *)error
                           sdkType:(TSSDKType)sdkType
                     sdkGeneration:(NSUInteger)sdkGeneration {
    if (self.sdkGeneration != sdkGeneration ||
        self.snapshot.sdkState != TSDemoSDKStateInitializing ||
        self.snapshot.activeSDKType != sdkType) {
        return;
    }
    if (!success) {
        NSError *initializationError = error ?:
            [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                               description:@"SDK initialization failed"];
        self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateFailed
                                     activeSDKType:sdkType
                                   connectionState:eTSBleStateDisconnected
                                        peripheral:nil
                                      sessionReady:NO
                                             error:initializationError];
        [self postSnapshotDidChange];
        [self finishInitializationCompletions:NO error:initializationError];
        return;
    }

    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    [defaults setInteger:sdkType forKey:kTSLastInitializedSDKTypeKey];
    [defaults setInteger:sdkType forKey:kTSPreferredSDKTypeKey];
    self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateReady
                                 activeSDKType:sdkType
                               connectionState:eTSBleStateDisconnected
                                    peripheral:nil
                                  sessionReady:NO
                                         error:nil];
    [self postSnapshotDidChange];
    [self bindActiveConnectorForSDKGeneration:sdkGeneration];
    if (!self.connector) {
        [self finishInitializationCompletions:NO error:self.snapshot.error];
        return;
    }
    TSKitConfigOptions *options = [TopStepComKit sharedInstance].kitOption;
    TSLog(@"[TSDeviceCoordinator] SDK 初始化成功，TSKitConfigOptions = %@", options.debugDescription);
    TSLog(@"[TSDeviceCoordinator] fileTransferBatteryConfig = %@", options.fileTransferBatteryConfig.debugDescription);
    [self finishInitializationCompletions:YES error:nil];
}

/** 完成并清理等待中的初始化回调 */
- (void)finishInitializationCompletions:(BOOL)success error:(NSError *)error {
    NSArray *completions = [self.initializationCompletions copy];
    [self.initializationCompletions removeAllObjects];
    for (TSCompletionBlock completion in completions) {
        [self complete:completion success:success error:error];
    }
}

/** 绑定当前进程连接器的唯一全局状态监听 */
- (void)bindActiveConnectorForSDKGeneration:(NSUInteger)sdkGeneration {
    self.connector = [TopStepComKit sharedInstance].bleConnector;
    if (!self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The active Provider did not create a BLE connector"];
        self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateFailed
                                     activeSDKType:self.snapshot.activeSDKType
                                   connectionState:eTSBleStateDisconnected
                                        peripheral:nil
                                      sessionReady:NO
                                             error:error];
        [self postSnapshotDidChange];
        return;
    }

    __weak typeof(self) weakSelf = self;
    [self.connector registerConnectionStateDidChanged:^(TSBleConnectionState connectionState, NSError *error) {
        // 在主线程收到重连事件时立即作废旧快照，避免排队的删除或保存先执行。
        dispatch_block_t publish = ^{
            [weakSelf handleConnectionState:connectionState
                                      error:error
                              sdkGeneration:sdkGeneration];
        };
        if (NSThread.isMainThread) {
            publish();
        } else {
            dispatch_async(dispatch_get_main_queue(), publish);
        }
    }];
    NSUInteger initialStateGeneration = self.connectionStateGeneration;
    [self.connector getConnectState:^(TSBleConnectionState connectionState, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            // 初始化查询不能覆盖监听已收到的更新。
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration ||
                strongSelf.connectionStateGeneration != initialStateGeneration) {
                return;
            }
            [strongSelf handleConnectionState:connectionState
                                        error:error
                                sdkGeneration:sdkGeneration];
            TSDeviceBindingRecord *record = [strongSelf.bindingStore bindingRecord];
            BOOL shouldReconnect = connectionState == eTSBleStateDisconnected &&
                record && record.sdkType == strongSelf.snapshot.activeSDKType &&
                strongSelf.automaticReconnectGeneration != sdkGeneration;
            if (shouldReconnect) {
                strongSelf.automaticReconnectGeneration = sdkGeneration;
                [strongSelf reconnectWithCompletion:^(BOOL success, NSError *reconnectError) {
                    TSLog(@"[TSDeviceCoordinator] 自动重连结果: %d, error: %@",
                          success,
                          reconnectError.localizedDescription);
                }];
            }
        });
    }];
}

#pragma mark - 连接状态与会话

/** 串行执行主动断开，仅在连接器确认成功后提交离线解绑 */
- (void)disconnectClearingLocalBinding:(BOOL)clearBinding completion:(TSCompletionBlock)completion {
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self disconnectClearingLocalBinding:clearBinding completion:completion];
        });
        return;
    }
    if (!self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The SDK connector is unavailable"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (self.disconnectInProgress) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"Wait for the current disconnection to finish"];
        [self complete:completion success:NO error:error];
        return;
    }

    self.disconnectInProgress = YES;
    self.connectionOperationGeneration += 1;
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    self.sessionPreparationInProgress = NO;
    if (self.connectionOperationInProgress) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationCancelled
                                            description:@"The connection operation was cancelled"];
        [self finishPendingConnection:NO error:error];
    }

    __weak typeof(self) weakSelf = self;
    TSCompletionBlock finishDisconnect = ^(BOOL success, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf.disconnectInProgress || strongSelf.connectionOperationGeneration != operationGeneration) {
            return;
        }
        strongSelf.disconnectInProgress = NO;
        if (success && clearBinding) {
            [strongSelf finishClearingLocalBinding];
        } else if (success) {
            [strongSelf publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:nil];
        } else {
            error = error ?: [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                                                       description:@"The SDK could not disconnect the device"];
            [strongSelf prepareConnectedSessionIfNeeded];
        }
        [strongSelf complete:completion success:success error:error];
    };
    // 部分连接器在没有外设时不回调；超时保留绑定，迟到的回调也不能删除它。
    NSTimer *timeout = [NSTimer scheduledTimerWithTimeInterval:kTSDisconnectConfirmationTimeout repeats:NO
                                                         block:^(NSTimer *timer) {
        NSError *error = [weakSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorDisconnectTimedOut
                                                description:@"The SDK did not confirm disconnection in time"];
        finishDisconnect(NO, error);
    }];
    [self.connector disconnectCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [timeout invalidate];
            finishDisconnect(success && !error, error);
        });
    }];
}

/** 更新绑定记录和快照后，再通知页面可以切换设备 */
- (void)finishClearingLocalBinding {
    [self.bindingStore clearBindingRecord];
    [self publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:nil];
    [[NSNotificationCenter defaultCenter] postNotificationName:TSDeviceBindingDidClearNotification object:self];
}

// 连接完成时优先采用 SDK 的当前设备，尚未更新时保留本次请求的目标。
- (nullable TSPeripheral *)connectedPeripheralOrTarget:(nullable TSPeripheral *)target {
    return [TopStepComKit sharedInstance].connectedPeripheral ?: target;
}

/** 处理连接状态并丢弃旧 SDK 初始化代次事件 */
- (void)handleConnectionState:(TSBleConnectionState)connectionState
                        error:(NSError *)error
                sdkGeneration:(NSUInteger)sdkGeneration {
    if (self.sdkGeneration != sdkGeneration ||
        self.snapshot.sdkState != TSDemoSDKStateReady) {
        return;
    }
    TSPeripheral *peripheral = connectionState == eTSBleStateConnected ?
        [self connectedPeripheralOrTarget:self.pendingPeripheral] : self.pendingPeripheral;
    BOOL preserveSession = connectionState == eTSBleStateConnected && self.snapshot.sessionReady;
    [self publishConnectionState:connectionState
                      peripheral:connectionState == eTSBleStateDisconnected ? nil : peripheral
                    sessionReady:preserveSession
                           error:error];
    if (connectionState == eTSBleStateDisconnected && self.connectionOperationInProgress) {
        NSError *connectionError = error ?:
            [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                               description:@"The connection ended before the device session became ready"];
        [self finishPendingConnection:NO error:connectionError];
    }
    if (connectionState == eTSBleStateConnected) {
        [self logConnectedPeripheral:peripheral source:@"连接状态回调 eTSBleStateConnected"];
        [self prepareConnectedSessionIfNeeded];
    }
}

/** 连接成功后打印 TSPeripheral 信息，source 标识触发来源 */
- (void)logConnectedPeripheral:(TSPeripheral *)peripheral source:(NSString *)source {
    TSLog(@"[TSDeviceCoordinator] ===== 连接成功 [%@] =====", source);
    if (!peripheral) {
        TSLog(@"[TSDeviceCoordinator] TSPeripheral 为空");
        return;
    }
    TSLog(@"[TSDeviceCoordinator] TSPeripheral: %@", peripheral.debugDescription);
}

// 发起本轮设备校时，完成后在主线程核对连接代次。
- (void)prepareDeviceWithCompletion:(dispatch_block_t)completion {
    [TSDeviceConnectionWorkflow prepareConnectedDeviceWithCompletion:completion];
}

/** 完成连接后的统一会话准备并提交绑定记录 */
- (void)prepareConnectedSessionIfNeeded {
    if (self.disconnectInProgress || self.sessionPreparationInProgress || self.snapshot.sessionReady ||
        self.snapshot.sdkState != TSDemoSDKStateReady ||
        self.snapshot.connectionState != eTSBleStateConnected) {
        return;
    }
    self.sessionPreparationInProgress = YES;
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    NSUInteger sdkGeneration = self.sdkGeneration;
    NSUInteger connectionStateGeneration = self.connectionStateGeneration;
    TSPeripheral *requestedPeripheral = self.pendingPeripheral;
    TSPeripheralConnectParam *connectParam = self.pendingConnectParam;

    __weak typeof(self) weakSelf = self;
    [self prepareDeviceWithCompletion:^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        // 旧连接结束后，新连接可能已经开始准备，旧结果不能清理新任务或结束新请求。
        if (!strongSelf || strongSelf.connectionOperationGeneration != operationGeneration ||
            strongSelf.sdkGeneration != sdkGeneration ||
            strongSelf.connectionStateGeneration != connectionStateGeneration ||
            !strongSelf.sessionPreparationInProgress) {
            return;
        }
        strongSelf.sessionPreparationInProgress = NO;
        BOOL stillCurrent = strongSelf.snapshot.sdkState == TSDemoSDKStateReady &&
            strongSelf.snapshot.connectionState == eTSBleStateConnected &&
            [strongSelf.connector isConnected];
        if (!stillCurrent) {
            NSError *error = [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                                       description:@"The connection changed during session preparation"];
            [strongSelf finishPendingConnection:NO error:error];
            return;
        }

        TSPeripheral *peripheral = [strongSelf connectedPeripheralOrTarget:requestedPeripheral];
        NSString *projectIdentifier = peripheral.projectInfo.projectId;
        if (projectIdentifier.length == 0) {
            projectIdentifier = requestedPeripheral.projectInfo.projectId;
        }
#if TS_BUDS_AI_INTEGRATION_AVAILABLE
        if (strongSelf.snapshot.activeSDKType == eTSSDKTypeBuds) {
            projectIdentifier = [TSAIProviderSelection finishBudsConnectionForProjectIdentifier:projectIdentifier
                preferredVendor:peripheral.capability.aiAbility.preferredAIVendor];
        }
#endif
        if (peripheral.systemInfo.mac.length > 0 && connectParam.userId.length > 0) {
            TSDeviceBindingRecord *record = [[TSDeviceBindingRecord alloc] init];
            record.schemaVersion = 1;
            record.sdkType = strongSelf.snapshot.activeSDKType;
            record.macAddress = peripheral.systemInfo.mac;
            record.userIdentifier = connectParam.userId;
            if (record.sdkType == eTSSDKTypeBuds) {
                record.projectIdentifier = projectIdentifier;
            }
            [strongSelf.bindingStore saveBindingRecord:record];
        }
        strongSelf.connectionGeneration += 1;
        [strongSelf logConnectedPeripheral:peripheral source:@"会话准备完成 sessionReady"];
        [strongSelf publishConnectionState:eTSBleStateConnected
                                 peripheral:peripheral
                               sessionReady:YES
                                      error:nil];
        [strongSelf finishPendingConnection:YES error:nil];
    }];
}

/** 完成并清理一次连接请求 */
- (void)finishPendingConnection:(BOOL)success error:(NSError *)error {
    TSCompletionBlock completion = self.pendingConnectCompletion;
    self.pendingConnectCompletion = nil;
    self.connectionOperationInProgress = NO;
    self.pendingPeripheral = nil;
    self.pendingConnectParam = nil;
    [self complete:completion success:success error:error];
}

/** 发布新的不可变连接快照 */
- (void)publishConnectionState:(TSBleConnectionState)connectionState
                    peripheral:(TSPeripheral *)peripheral
                  sessionReady:(BOOL)sessionReady
                         error:(NSError *)error {
    if (self.snapshot.connectionState != connectionState) {
        self.connectionStateGeneration += 1;
        // 释放旧连接的准备占用，新连接无需等待上一次校时回调。
        self.sessionPreparationInProgress = NO;
    }
    self.snapshot = [self snapshotWithSDKState:self.snapshot.sdkState
                                 activeSDKType:self.snapshot.activeSDKType
                               connectionState:connectionState
                                    peripheral:peripheral
                                  sessionReady:sessionReady
                                         error:error];
    [self postSnapshotDidChange];
}

/** 构建连接快照 */
- (TSDeviceConnectionSnapshot *)snapshotWithSDKState:(TSDemoSDKState)sdkState
                                       activeSDKType:(TSSDKType)activeSDKType
                                     connectionState:(TSBleConnectionState)connectionState
                                          peripheral:(TSPeripheral *)peripheral
                                        sessionReady:(BOOL)sessionReady
                                               error:(NSError *)error {
    return [TSDeviceConnectionSnapshot snapshotWithSDKState:sdkState
                                              activeSDKType:activeSDKType
                                            connectionState:connectionState
                                                 peripheral:peripheral
                                                      error:error
                                                 hasBinding:[self.bindingStore bindingRecord] != nil
                                               sessionReady:sessionReady
                                       connectionGeneration:self.connectionGeneration];
}

/** 通过通知中心向多个页面广播同一快照 */
- (void)postSnapshotDidChange {
    [self updateCameraEventSource];
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSDeviceConnectionSnapshotDidChangeNotification
                      object:self
                    userInfo:@{TSDeviceConnectionSnapshotUserInfoKey: self.snapshot}];
}

/** 按连接会话维护唯一相机监听，并过滤断连或换设备后的旧动作 */
- (void)updateCameraEventSource {
    if (!self.snapshot.isReady) {
        [self.cameraEventSource registerAppCameraControlledByDevice:nil];
        self.cameraEventSource = nil;
        return;
    }
    id<TSCameraInterface> source = [TopStepComKit sharedInstance].camera;
    NSUInteger generation = self.snapshot.connectionGeneration;
    if (source == self.cameraEventSource && generation == self.cameraEventGeneration) {
        return;
    }
    [self.cameraEventSource registerAppCameraControlledByDevice:nil];
    self.cameraEventSource = source;
    self.cameraEventGeneration = generation;
    __weak typeof(self) weakSelf = self;
    [source registerAppCameraControlledByDevice:^(TSCameraAction action) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf.snapshot.isReady || strongSelf.snapshot.connectionGeneration != generation) {
                return;
            }
            [[NSNotificationCenter defaultCenter] postNotificationName:TSDemoCameraActionDidReceiveNotification
                                                                object:strongSelf
                                                              userInfo:@{TSDemoCameraActionUserInfoKey: @(action)}];
        });
    }];
}

#pragma mark - 辅助方法

/** 构建 Demo SDK 配置 */
- (TSKitConfigOptions *)configOptionsForSDKType:(TSSDKType)sdkType {
    TSKitConfigOptions *options = [TSKitConfigOptions configOptionWithSDKType:sdkType
                                                                      license:kTSDemoSDKLicense];
    options.linkEncryptEnable = YES;
    TSLogConfig *logConfig = [[TSLogConfig alloc] init];
    logConfig.enabled = YES;
    logConfig.level = TopStepLogLevelDebug;
    options.logConfig = logConfig;
    TSFileTransferBatteryConfig *battery = options.fileTransferBatteryConfig;
    [battery addBatteryLimitForPurpose:TSFileTransferPurposeFirmwareUpgrade minimumPercent:5];
    [battery addBatteryLimitForPurpose:TSFileTransferPurposeDialInstall minimumPercent:5];
    [battery addBatteryLimitForPurpose:TSFileTransferPurposeAIDialPreview sdkType:eTSSDKTypeTPB minimumPercent:5];
    // 最低值包含边界；严格 >15% 和 >20% 分别填写 16 和 21。
    [battery addBatteryLimitForPurpose:TSFileTransferPurposeMusicUpload sdkType:eTSSDKTypeFIT minimumPercent:5];
    [battery addBatteryLimitForPurpose:TSFileTransferPurposeMusicUpload sdkType:eTSSDKTypeTPB minimumPercent:5];
    return options;
}

/** 创建协调器错误 */
- (NSError *)coordinatorErrorWithCode:(TSDeviceCoordinatorErrorCode)code
                          description:(NSString *)description {
    return [NSError errorWithDomain:TSDeviceCoordinatorErrorDomain
                               code:code
                           userInfo:@{NSLocalizedDescriptionKey: description ?: @"Device coordinator error"}];
}

/** 在主线程完成公开回调 */
- (void)complete:(TSCompletionBlock)completion success:(BOOL)success error:(NSError *)error {
    if (!completion) {
        return;
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        completion(success, error);
    });
}

@end
