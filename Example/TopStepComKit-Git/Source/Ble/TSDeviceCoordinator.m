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

NSString * const TSDemoDefaultUserIdentifier = @"demo_user_001";
NSErrorDomain const TSDeviceCoordinatorErrorDomain = @"com.topstep.demo.device-coordinator";
NSNotificationName const TSDeviceConnectionSnapshotDidChangeNotification =
    @"TSDeviceConnectionSnapshotDidChangeNotification";
NSNotificationName const TSDeviceBindingDidClearNotification = @"TSDeviceBindingDidClearNotification";
NSString * const TSDeviceConnectionSnapshotUserInfoKey = @"TSDeviceConnectionSnapshotUserInfoKey";

static NSString * const kTSLastInitializedSDKTypeKey = @"TSLastInitializedSDKType";
static NSString * const kTSPreferredSDKTypeKey = @"TSPreferredSDKType";
static NSString * const kTSDemoSDKLicense = @"abcdef1234567890abcdef1234567890";

// 协调 SDK 初始化、设备连接和每次连接的业务准备。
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
/** 本次用户选择的设备和账号，普通请求已结束时仍可用于核验恢复后的会话 */
@property (nonatomic, strong, nullable) TSDeviceBindingRecord *authorizedBinding;
/** 同目标多个调用方等待同一次会话就绪 */
@property (nonatomic, strong) NSMutableArray<TSCompletionBlock> *pendingConnectCompletions;
/** 同一物理断开操作的所有等待者 */
@property (nonatomic, strong, nullable) NSMutableArray<TSCompletionBlock> *disconnectCompletions;
/** 解绑独立于连接请求，先收到断开时仍须交付解绑结果 */
@property (nonatomic, strong, nullable) NSObject *unbindOperation;
/** 已收到当前请求的断开通知，失败回调不得重复覆盖后续恢复状态 */
@property (nonatomic, assign) BOOL pendingRequestSawDisconnect;
/** SDK 成功先于状态通知时，断开仍能结束等待业务准备的请求 */
@property (nonatomic, assign) BOOL pendingRequestSucceeded;
/** 撤销授权后拒绝迟到状态，直到用户重新选择目标 */
@property (nonatomic, assign) BOOL connectionRevoked;
/** 是否有连接请求正在执行 */
@property (nonatomic, assign) BOOL connectionOperationInProgress;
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
        _pendingConnectCompletions = [NSMutableArray array];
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
    return @[@(eTSSDKTypeFIT), @(eTSSDKTypeFW), @(eTSSDKTypeTPB)];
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
    if (self.disconnectCompletions || self.unbindOperation ||
        self.connectionOperationInProgress || self.sessionPreparationInProgress ||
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
    self.authorizedBinding = nil;
    self.connectionRevoked = NO;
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

/** 通过唯一连接通道发起连接 */
- (void)connectPeripheral:(TSPeripheral *)peripheral
                    param:(TSPeripheralConnectParam *)param
               completion:(TSCompletionBlock)completion {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self connectPeripheral:peripheral param:param completion:completion];
        });
        return;
    }
    if (self.snapshot.sdkState != TSDemoSDKStateReady || !self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The SDK is not ready"];
        [self complete:completion success:NO error:error];
        return;
    }
    TSSDKType activeType = self.snapshot.activeSDKType;
    BOOL sameTarget = activeType == eTSSDKTypeFIT && !self.connectionRevoked &&
        [self.authorizedBinding.userIdentifier isEqualToString:param.userId] &&
        [self matchesAddress:peripheral.systemInfo.mac other:self.authorizedBinding.macAddress];
    if (sameTarget && self.snapshot.isReady && self.connector.isConnected) {
        [self complete:completion success:YES error:nil];
        return;
    }
    if (sameTarget && (self.connectionOperationInProgress || self.sessionPreparationInProgress)) {
        self.connectionOperationInProgress = YES;
        if (completion) {
            [self.pendingConnectCompletions addObject:[completion copy]];
        }
        return;
    }
    if (self.connectionOperationInProgress || self.sessionPreparationInProgress ||
        self.disconnectCompletions || self.unbindOperation) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"Another connection operation is in progress"];
        [self complete:completion success:NO error:error];
        return;
    }
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (record && record.sdkType != activeType) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                            description:@"The binding belongs to another SDK Provider"];
        [self complete:completion success:NO error:error];
        return;
    }

    if (activeType == eTSSDKTypeFIT && ![param.userId isEqualToString:TSDemoDefaultUserIdentifier]) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                            description:@"The connection belongs to another user"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (activeType == eTSSDKTypeFIT && record &&
        ![self matchesAddress:peripheral.systemInfo.mac other:record.macAddress]) {
        [self pauseBindingIfNeeded];
    }
    TSDeviceBindingRecord *target = [[TSDeviceBindingRecord alloc] init];
    target.schemaVersion = 1;
    target.sdkType = activeType;
    target.macAddress = peripheral.systemInfo.mac;
    target.userIdentifier = param.userId;
    self.authorizedBinding = target;
    self.connectionRevoked = NO;
    self.pendingPeripheral = peripheral;
    if (completion) {
        [self.pendingConnectCompletions addObject:[completion copy]];
    }
    self.connectionOperationInProgress = YES;
    NSUInteger sdkGeneration = self.sdkGeneration;
    self.connectionOperationGeneration += 1;
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    [self publishConnectionState:eTSBleStateConnecting
                      peripheral:peripheral
                    sessionReady:NO
                           error:nil];

    // 同步通知内可能已断开、忘记设备或撤销当前调用。
    if (self.sdkGeneration != sdkGeneration || self.connectionOperationGeneration != operationGeneration ||
        !self.connectionOperationInProgress) {
        return;
    }
    if (activeType == eTSSDKTypeFIT &&
        (![target.userIdentifier isEqualToString:param.userId] ||
         (target.macAddress.length && ![self matchesAddress:target.macAddress other:peripheral.systemInfo.mac]))) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                            description:@"The selected target changed before connection"];
        self.connectionRevoked = YES;
        self.authorizedBinding = nil;
        [self finishPendingConnection:NO error:error];
        [self publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:error];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self.connector connectWithPeripheral:peripheral param:param completion:^(BOOL success, NSError *error) {
        dispatch_block_t settle = ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration ||
                strongSelf.connectionOperationGeneration != operationGeneration ||
                !strongSelf.connectionOperationInProgress) {
                return;
            }
            if (success) {
                strongSelf.pendingRequestSucceeded = YES;
                TSPeripheral *connected = [strongSelf connectedPeripheralOrTarget:peripheral];
                if (![strongSelf acceptsConnectedPeripheral:connected]) {
                    NSError *mismatch = [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                                                description:@"The connected device does not match"];
                    [strongSelf finishPendingConnection:NO error:mismatch];
                    [strongSelf publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:mismatch];
                    return;
                }
                [strongSelf logConnectedPeripheral:connected
                                            source:@"connectWithPeripheral 回调成功"];
                if (activeType == eTSSDKTypeFIT && strongSelf.snapshot.connectionState != eTSBleStateConnected) {
                    if (strongSelf.connector.isConnected) {
                        [strongSelf handleConnectionState:eTSBleStateConnected error:nil sdkGeneration:sdkGeneration];
                    } else {
                        [strongSelf waitForReadyStateAfterSuccess:operationGeneration];
                    }
                    return;
                }
                [strongSelf prepareConnectedSessionIfNeeded];
            } else {
                NSError *connectionError = error ?:
                    [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                                               description:@"The SDK connection request failed"];
                // 仅 Fit 可在请求失败后继续恢复，其他平台需同时作废本次校时。
                BOOL preserveRecovery = activeType == eTSSDKTypeFIT &&
                    (strongSelf.pendingRequestSawDisconnect || strongSelf.snapshot.connectionState == eTSBleStateConnected);
                [strongSelf finishPendingConnection:NO error:connectionError];
                if (!preserveRecovery && strongSelf.snapshot.connectionState != eTSBleStateDisconnected) {
                    [strongSelf publishConnectionState:eTSBleStateDisconnected
                                             peripheral:nil
                                           sessionReady:NO
                                                  error:connectionError];
                }
            }
        };
        if (NSThread.isMainThread) {
            settle();
        } else {
            dispatch_async(dispatch_get_main_queue(), settle);
        }
    }];
}

/** 使用持久化绑定记录重连 */
- (void)reconnectWithCompletion:(TSCompletionBlock)completion {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self reconnectWithCompletion:completion];
        });
        return;
    }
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
        if (record.sdkType == eTSSDKTypeFIT) {
            NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                                description:@"The saved binding belongs to another user"];
            [self complete:completion success:NO error:error];
            return;
        }
        record.userIdentifier = TSDemoDefaultUserIdentifier;
        [self.bindingStore saveBindingRecord:record];
    }
    TSPeripheral *peripheral = [[TSPeripheral alloc] init];
    peripheral.systemInfo.mac = record.macAddress;
    TSPeripheralConnectParam *param = [TSPeripheralConnectParam paramWithUserId:TSDemoDefaultUserIdentifier];
    [self connectPeripheral:peripheral param:param completion:completion];
}

/** 主动断开并保留绑定记录 */
- (void)disconnectWithCompletion:(TSCompletionBlock)completion {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self disconnectWithCompletion:completion];
        });
        return;
    }
    if (!self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The SDK connector is unavailable"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (self.unbindOperation) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"The device is being unbound"];
        [self complete:completion success:NO error:error];
        return;
    }
    BOOL waiting = self.disconnectCompletions != nil;
    if (!waiting) {
        self.disconnectCompletions = [NSMutableArray array];
    }
    if (completion) {
        [self.disconnectCompletions addObject:[completion copy]];
    }
    if (waiting) {
        return;
    }
    [self revokeConnection];
    NSArray *operation = self.disconnectCompletions;
    __weak typeof(self) weakSelf = self;
    [self.connector disconnectCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.disconnectCompletions != operation) {
                return;
            }
            strongSelf.disconnectCompletions = nil;
            for (TSCompletionBlock callback in operation) {
                [strongSelf complete:callback success:success error:error];
            }
            if ((success && strongSelf.snapshot.connectionState != eTSBleStateDisconnected) ||
                (!success && strongSelf.snapshot.activeSDKType == eTSSDKTypeFIT)) {
                [strongSelf publishConnectionState:eTSBleStateDisconnected
                                         peripheral:nil
                                       sessionReady:NO
                                              error:error];
            }
        });
    }];
}

/** 在线解绑设备；离线场景由页面显式选择是否忘记本地绑定 */
- (void)unbindWithCompletion:(TSCompletionBlock)completion {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self unbindWithCompletion:completion];
        });
        return;
    }
    if (self.unbindOperation || self.disconnectCompletions) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationInProgress
                                            description:@"The device is being released"];
        [self complete:completion success:NO error:error];
        return;
    }
    if (!self.connector || ![self.connector isConnected]) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorDeviceNotConnected
                                            description:@"Connect the device before unbinding it"];
        [self complete:completion success:NO error:error];
        return;
    }
    NSObject *operation = [[NSObject alloc] init];
    self.unbindOperation = operation;
    if (self.snapshot.activeSDKType == eTSSDKTypeFIT) {
        [self revokeConnection];
    }
    __weak typeof(self) weakSelf = self;
    [self.connector unbindPeripheralCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.unbindOperation != operation) {
                return;
            }
            strongSelf.unbindOperation = nil;
            NSUInteger operationGeneration = strongSelf.connectionOperationGeneration;
            if (success) {
                [strongSelf.bindingStore clearBindingRecord];
            }
            if (success || strongSelf.snapshot.activeSDKType == eTSSDKTypeFIT) {
                [strongSelf publishConnectionState:eTSBleStateDisconnected
                                         peripheral:nil
                                       sessionReady:NO
                                              error:error];
            }
            if (success && strongSelf.connectionOperationGeneration == operationGeneration) {
                [[NSNotificationCenter defaultCenter] postNotificationName:TSDeviceBindingDidClearNotification
                                                                    object:strongSelf];
            }
            [strongSelf complete:completion success:success error:error];
        });
    }];
}

/** 忘记离线本地绑定 */
- (void)clearLocalBinding {
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self clearLocalBinding];
        });
        return;
    }
    if (self.snapshot.activeSDKType == eTSSDKTypeFIT &&
        !self.unbindOperation && !self.disconnectCompletions && self.connector) {
        [self disconnectWithCompletion:^(BOOL success, NSError *error) {
            if (!success) {
                TSLog(@"[TSDeviceCoordinator] 忘记设备后断开未确认，错误码 %ld", (long)error.code);
            }
        }];
    }
    [self.bindingStore clearBindingRecord];
    [self publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:nil];
    [[NSNotificationCenter defaultCenter] postNotificationName:TSDeviceBindingDidClearNotification
                                                        object:self];
}

#pragma mark - SDK 初始化处理

// 只在初始化成功后保存当前平台选择。
- (void)rememberActiveSDKType:(TSSDKType)sdkType {
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    [defaults setInteger:sdkType forKey:kTSLastInitializedSDKTypeKey];
    [defaults setInteger:sdkType forKey:kTSPreferredSDKTypeKey];
}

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
        [self finishInitializationCompletions:NO error:initializationError];
        [self postSnapshotDidChange];
        return;
    }

    [self rememberActiveSDKType:sdkType];
    self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateReady
                                 activeSDKType:sdkType
                               connectionState:eTSBleStateDisconnected
                                    peripheral:nil
                                  sessionReady:NO
                                         error:nil];
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (sdkType == eTSSDKTypeFIT) {
        self.connectionRevoked = !record || record.sdkType != sdkType || record.automaticReconnectPaused ||
            ![record.userIdentifier isEqualToString:TSDemoDefaultUserIdentifier];
        self.authorizedBinding = self.connectionRevoked ? nil : record;
    }
    TSDeviceConnectionSnapshot *initialSnapshot = self.snapshot;
    [self bindActiveConnectorForSDKGeneration:sdkGeneration];
    if (!self.connector) {
        [self finishInitializationCompletions:NO error:self.snapshot.error];
        [self postSnapshotDidChange];
        return;
    }
    [self finishInitializationCompletions:YES error:nil];
    if (self.snapshot == initialSnapshot) {
        [self postSnapshotDidChange];
    }
}

/** 完成并清理等待中的初始化回调 */
- (void)finishInitializationCompletions:(BOOL)success error:(NSError *)error {
    NSArray *completions = [self.initializationCompletions copy];
    [self.initializationCompletions removeAllObjects];
    for (TSCompletionBlock completion in completions) {
        [self complete:completion success:success error:error];
    }
}

// 始终从当前 SDK 取得活动连接器。
- (id<TSBleConnectInterface>)activeConnector {
    return [TopStepComKit sharedInstance].bleConnector;
}

/** 绑定当前进程连接器的唯一全局状态监听 */
- (void)bindActiveConnectorForSDKGeneration:(NSUInteger)sdkGeneration {
    self.connector = [self activeConnector];
    if (!self.connector) {
        NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorSDKNotReady
                                            description:@"The active Provider did not create a BLE connector"];
        self.snapshot = [self snapshotWithSDKState:TSDemoSDKStateFailed
                                     activeSDKType:self.snapshot.activeSDKType
                                   connectionState:eTSBleStateDisconnected
                                        peripheral:nil
                                      sessionReady:NO
                                             error:error];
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
    TSDeviceConnectionSnapshot *initialSnapshot = self.snapshot;
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    [self.connector getConnectState:^(TSBleConnectionState connectionState, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            // 初始化查询不能覆盖监听已收到的更新。
            if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration ||
                strongSelf.connectionOperationGeneration != operationGeneration) {
                return;
            }
            if (strongSelf.snapshot == initialSnapshot) {
                [strongSelf handleConnectionState:connectionState error:error sdkGeneration:sdkGeneration];
            }
            TSDeviceBindingRecord *record = [strongSelf.bindingStore bindingRecord];
            BOOL shouldReconnect = strongSelf.snapshot.connectionState == eTSBleStateDisconnected &&
                strongSelf.connectionOperationGeneration == operationGeneration &&
                !strongSelf.connectionRevoked && !strongSelf.connectionOperationInProgress &&
                strongSelf.sdkGeneration == sdkGeneration &&
                record && record.sdkType == strongSelf.snapshot.activeSDKType &&
                !record.automaticReconnectPaused &&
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

// SDK 的完成回调先到时，先等真实状态。若丢了监听则有界复核，不能长期占用请求。
- (void)waitForReadyStateAfterSuccess:(NSUInteger)operationGeneration {
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.connectionOperationGeneration != operationGeneration ||
            !strongSelf.connectionOperationInProgress || strongSelf.snapshot.connectionState == eTSBleStateConnected) {
            return;
        }
        if (strongSelf.connector.isConnected &&
            [strongSelf acceptsConnectedPeripheral:[strongSelf connectedPeripheralOrTarget:strongSelf.pendingPeripheral]]) {
            [strongSelf handleConnectionState:eTSBleStateConnected error:nil sdkGeneration:strongSelf.sdkGeneration];
            return;
        }
        NSError *lost = [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                                                description:@"The device is no longer connected"];
        [strongSelf finishPendingConnection:NO error:lost];
        [strongSelf publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:lost];
    });
}

// 比较同一地址的常见写法，空值不能作为匹配证据。
- (BOOL)matchesAddress:(NSString *)address other:(NSString *)otherAddress {
    NSCharacterSet *separators = [NSCharacterSet characterSetWithCharactersInString:@":- "];
    NSString *normalized = [[address componentsSeparatedByCharactersInSet:separators] componentsJoinedByString:@""];
    NSString *other = [[otherAddress componentsSeparatedByCharactersInSet:separators] componentsJoinedByString:@""];
    return normalized.length > 0 && [normalized.uppercaseString isEqualToString:other.uppercaseString];
}

// 已授权的 Fit 会话只接受本次选择的设备。
- (BOOL)acceptsConnectedPeripheral:(TSPeripheral *)peripheral {
    if (self.snapshot.activeSDKType != eTSSDKTypeFIT || !self.authorizedBinding) {
        return YES;
    }
    return peripheral.systemInfo.mac.length > 0 &&
        (self.authorizedBinding.macAddress.length == 0 ||
         [self matchesAddress:self.authorizedBinding.macAddress other:peripheral.systemInfo.mac]);
}

// 将暂停意愿存入当前绑定，用户再次成功连接时由新记录解除。
- (void)pauseBindingIfNeeded {
    TSDeviceBindingRecord *record = [self.bindingStore bindingRecord];
    if (self.snapshot.activeSDKType == eTSSDKTypeFIT && record.sdkType == eTSSDKTypeFIT &&
        [record.userIdentifier isEqualToString:TSDemoDefaultUserIdentifier] &&
        !record.automaticReconnectPaused) {
        record.automaticReconnectPaused = YES;
        [self.bindingStore saveBindingRecord:record];
    }
}

// 撤销旧操作后再通知外部，防止迟到的成功回调重新写入绑定。
- (void)revokeConnection {
    [self pauseBindingIfNeeded];
    self.connectionRevoked = self.snapshot.activeSDKType == eTSSDKTypeFIT;
    self.connectionOperationGeneration += 1;
    self.sessionPreparationInProgress = NO;
    self.authorizedBinding = nil;
    NSError *error = [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorOperationCancelled
                                        description:@"The connection operation was cancelled"];
    [self finishPendingConnection:NO error:error];
    if (self.connectionRevoked && self.snapshot.connectionState != eTSBleStateDisconnected) {
        [self publishConnectionState:eTSBleStateDisconnected peripheral:nil sessionReady:NO error:nil];
    }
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
        self.snapshot.sdkState != TSDemoSDKStateReady ||
        (self.connectionRevoked && connectionState != eTSBleStateDisconnected)) {
        return;
    }
    TSPeripheral *peripheral = connectionState == eTSBleStateConnected ?
        [self connectedPeripheralOrTarget:self.pendingPeripheral] : self.pendingPeripheral;
    if (connectionState == eTSBleStateConnected &&
        (![self acceptsConnectedPeripheral:peripheral] ||
         (self.snapshot.activeSDKType == eTSSDKTypeFIT && self.snapshot.sessionReady && !error))) {
        return;
    }
    BOOL preserveSession = connectionState == eTSBleStateConnected && self.snapshot.sessionReady;
    // Fit 重绑中临时掉线仍会继续原请求。已在校时的请求则不能跨会话报告成功。
    if (connectionState == eTSBleStateDisconnected && self.connectionOperationInProgress) {
        self.pendingRequestSawDisconnect = YES;
    }
    if (connectionState == eTSBleStateDisconnected && self.connectionOperationInProgress &&
        (self.snapshot.activeSDKType != eTSSDKTypeFIT || self.pendingRequestSucceeded ||
         self.snapshot.connectionState == eTSBleStateConnected)) {
        NSError *connectionError = error ?:
            [self coordinatorErrorWithCode:TSDeviceCoordinatorErrorConnectionFailed
                               description:@"The connection ended before the device session became ready"];
        [self finishPendingConnection:NO error:connectionError];
    }
    NSUInteger operationGeneration = self.connectionOperationGeneration;
    [self publishConnectionState:connectionState
                      peripheral:connectionState == eTSBleStateDisconnected ? nil : peripheral
                    sessionReady:preserveSession
                           error:error];
    if (connectionState == eTSBleStateConnected && self.sdkGeneration == sdkGeneration &&
        self.connectionOperationGeneration == operationGeneration && !self.connectionRevoked) {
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
    TSLog(@"[TSDeviceCoordinator] hasMAC=%d hasUUID=%d", peripheral.systemInfo.mac.length > 0,
          peripheral.systemInfo.peripheral.identifier != nil);
}

// 发起本轮设备校时，完成后在主线程核对连接代次。
- (void)prepareDeviceWithCompletion:(dispatch_block_t)completion {
    [TSDeviceConnectionWorkflow prepareConnectedDeviceWithCompletion:completion];
}

/** 完成连接后的统一会话准备并提交绑定记录 */
- (void)prepareConnectedSessionIfNeeded {
    if (self.connectionRevoked || self.sessionPreparationInProgress || self.snapshot.sessionReady ||
        self.snapshot.sdkState != TSDemoSDKStateReady ||
        self.snapshot.connectionState != eTSBleStateConnected) {
        return;
    }
    self.sessionPreparationInProgress = YES;
    self.connectionStateGeneration += 1;
    NSUInteger sdkGeneration = self.sdkGeneration;
    NSUInteger connectionStateGeneration = self.connectionStateGeneration;
    TSPeripheral *requestedPeripheral = self.pendingPeripheral;
    TSDeviceBindingRecord *authorization = self.authorizedBinding;

    __weak typeof(self) weakSelf = self;
    dispatch_block_t finishPreparation = ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        // 旧连接结束后，新连接可能已经开始准备，旧结果不能清理新任务或结束新请求。
        if (!strongSelf || strongSelf.sdkGeneration != sdkGeneration ||
            strongSelf.connectionStateGeneration != connectionStateGeneration ||
            strongSelf.authorizedBinding != authorization || strongSelf.connectionRevoked ||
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
        if (![strongSelf acceptsConnectedPeripheral:peripheral]) {
            NSError *error = [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingConflict
                                                       description:@"The connected device changed during setup"];
            [strongSelf finishPendingConnection:NO error:error];
            return;
        }
        if (peripheral.systemInfo.mac.length > 0 && authorization.userIdentifier.length > 0) {
            TSDeviceBindingRecord *record = [[TSDeviceBindingRecord alloc] init];
            record.schemaVersion = 1;
            record.sdkType = strongSelf.snapshot.activeSDKType;
            record.macAddress = peripheral.systemInfo.mac;
            record.userIdentifier = authorization.userIdentifier;
            [strongSelf.bindingStore saveBindingRecord:record];
            TSDeviceBindingRecord *saved = [strongSelf.bindingStore bindingRecord];
            if (record.sdkType == eTSSDKTypeFIT &&
                (saved.sdkType != record.sdkType || saved.automaticReconnectPaused ||
                 ![saved.userIdentifier isEqualToString:record.userIdentifier] ||
                 ![strongSelf matchesAddress:record.macAddress other:saved.macAddress])) {
                NSError *error = [strongSelf coordinatorErrorWithCode:TSDeviceCoordinatorErrorBindingMissing
                                                           description:@"The device binding could not be saved"];
                [strongSelf finishPendingConnection:NO error:error];
                [strongSelf publishConnectionState:eTSBleStateConnected
                                        peripheral:peripheral
                                      sessionReady:NO
                                             error:error];
                return;
            }
            strongSelf.authorizedBinding = record;
        }
        strongSelf.connectionGeneration += 1;
        [strongSelf finishPendingConnection:YES error:nil];
        [strongSelf logConnectedPeripheral:peripheral source:@"会话准备完成 sessionReady"];
        [strongSelf publishConnectionState:eTSBleStateConnected
                                 peripheral:peripheral
                               sessionReady:YES
                                      error:nil];
    };
    [self prepareDeviceWithCompletion:finishPreparation];
    // 校时与现有显式失败采用同一非致命策略，迟到结果受本轮代次约束。
    if (self.snapshot.activeSDKType == eTSSDKTypeFIT) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC), dispatch_get_main_queue(), finishPreparation);
    }
}

/** 完成并清理一次连接请求 */
- (void)finishPendingConnection:(BOOL)success error:(NSError *)error {
    NSArray *completions = [self.pendingConnectCompletions copy];
    [self.pendingConnectCompletions removeAllObjects];
    if (self.connectionOperationInProgress) {
        self.connectionOperationGeneration += 1;
    }
    self.connectionOperationInProgress = NO;
    self.pendingRequestSawDisconnect = NO;
    self.pendingRequestSucceeded = NO;
    if (self.snapshot.activeSDKType != eTSSDKTypeFIT) {
        self.authorizedBinding = nil;
    }
    self.pendingPeripheral = nil;
    for (TSCompletionBlock callback in completions) {
        [self complete:callback success:success error:error];
    }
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
    [[NSNotificationCenter defaultCenter]
        postNotificationName:TSDeviceConnectionSnapshotDidChangeNotification
                      object:self
                    userInfo:@{TSDeviceConnectionSnapshotUserInfoKey: self.snapshot}];
}

#pragma mark - 辅助方法

/** 构建 Demo SDK 配置 */
- (TSKitConfigOptions *)configOptionsForSDKType:(TSSDKType)sdkType {
    TSKitConfigOptions *options = [TSKitConfigOptions configOptionWithSDKType:sdkType
                                                                      license:kTSDemoSDKLicense];
    TSLogConfig *logConfig = [[TSLogConfig alloc] init];
    logConfig.enabled = YES;
    logConfig.level = TopStepLogLevelDebug;
    options.logConfig = logConfig;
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
