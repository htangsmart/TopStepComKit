//  TSFileOTASession.m

#import "TSFileOTASession.h"
#import <TopStepComKit/TopStepComKit.h>
#import "TSDeviceCoordinator.h"
#import "TSRootVC.h"

NSNotificationName const TSFileOTASessionDidChangeNotification = @"TSFileOTASessionDidChangeNotification";

@interface TSFileOTASession ()

// SDK 实际阶段，临时断连只改变展示阶段
@property (nonatomic, assign) TSFileOTAPhase stage;
// 异步回调归属
@property (nonatomic, assign, readwrite) NSUInteger generation;
// 最近一次有效进度
@property (nonatomic, assign, readwrite) NSInteger progress;
// 本次选包时的目标设备
@property (nonatomic, strong) TSDeviceConnectionSnapshot *target;
// 绑定本次传输的接口，避免取消发往其他任务
@property (nonatomic, strong) id<TSFirmwareUpgradeInterface> provider;
// 本次检查是否需要用户再次确认
@property (nonatomic, assign, readwrite) BOOL rechecking;
// 仅在启动时查询一次协议是否管理重启回连
@property (nonatomic, assign, readwrite) BOOL managesReconnect;
// 取消是否被拒绝
@property (nonatomic, assign, readwrite) BOOL cancellationDeclined;
// 失败原因
@property (nonatomic, copy, readwrite) NSString *failureReason;
// 固件路径
@property (nonatomic, copy, readwrite) NSURL *fileURL;
// 文件大小
@property (nonatomic, copy, readwrite) NSString *fileSize;
// 设备名称
@property (nonatomic, copy, readwrite) NSString *deviceName;
// 升级前的固件版本
@property (nonatomic, copy, readwrite) NSString *currentVersion;
// 升级后实际读到的新版本
@property (nonatomic, copy, readwrite) NSString *confirmedVersion;
// 设备电量
@property (nonatomic, strong, readwrite) NSNumber *batteryPercentage;

@end

@implementation TSFileOTASession

#pragma mark - 生命周期

// 由共享入口创建，观察连接变化，与页面的创建和销毁无关
- (instancetype)initPrivate {
    self = [super init];
    if (self) {
        _progress = -1;
        NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
        [center addObserver:self selector:@selector(connectionChanged:) name:TSDeviceConnectionSnapshotDidChangeNotification object:nil];
        [center addObserver:self selector:@selector(bindingCleared:) name:TSDeviceBindingDidClearNotification object:nil];
    }
    return self;
}

// 移除监听
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

#pragma mark - 公开方法

// 在进程内共用一份任务
+ (instancetype)sharedInstance {
    static TSFileOTASession *session;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        session = [[TSFileOTASession alloc] initPrivate];
    });
    return session;
}

// 传输期间即使手表重启也保留实际阶段和进度
- (TSFileOTAPhase)phase {
    if ((self.stage == TSFileOTAPhaseTransferring || self.stage == TSFileOTAPhaseWaiting) && !self.isConnected) {
        return TSFileOTAPhaseReconnecting;
    }
    return self.stage;
}

// 从条件检查开始独占任务
- (BOOL)isActive {
    return self.stage == TSFileOTAPhaseChecking || self.stage == TSFileOTAPhaseTransferring ||
           self.stage == TSFileOTAPhaseWaiting || self.stage == TSFileOTAPhaseCancelling;
}

// 需要用户确认的结果
- (BOOL)isTerminal {
    return self.stage == TSFileOTAPhaseSuccess || self.stage == TSFileOTAPhaseFailed ||
           self.stage == TSFileOTAPhaseCancelled || self.stage == TSFileOTAPhaseBusy ||
           self.stage == TSFileOTAPhaseLowBattery;
}

// 重新检查的结果也可能在用户离开期间到达
- (BOOL)hasMenuStatus {
    return self.isActive || self.isTerminal || (self.rechecking && self.stage == TSFileOTAPhaseReady);
}

// 终态确认、回连或已拒绝取消时不再发送取消命令
- (BOOL)canCancel {
    return self.phase == TSFileOTAPhaseTransferring && !self.cancellationDeclined &&
           [self.provider respondsToSelector:@selector(cancelFirmwareUpgrade:)];
}

// 检查连接是否仍属于目标设备
- (BOOL)isConnected {
    TSDeviceConnectionSnapshot *snapshot = self.currentSnapshot;
    return snapshot.isReady && [self matchesTarget:snapshot];
}

// 详情与列表共用阶段文案
- (NSString *)statusTitle {
    switch (self.phase) {
        case TSFileOTAPhaseIdle: return TSLocalizedString(@"ota.phase.idle");
        case TSFileOTAPhaseReady: return self.rechecking ? TSLocalizedString(@"ota.phase.checked") : TSLocalizedString(@"ota.phase.ready");
        case TSFileOTAPhaseChecking: return TSLocalizedString(@"ota.phase.checking");
        case TSFileOTAPhaseTransferring: return TSLocalizedString(@"ota.phase.transfer");
        case TSFileOTAPhaseWaiting: return TSLocalizedString(@"ota.phase.waiting");
        case TSFileOTAPhaseReconnecting: return TSLocalizedString(@"ota.phase.lost");
        case TSFileOTAPhaseCancelling: return TSLocalizedString(@"ota.phase.cancelling");
        case TSFileOTAPhaseSuccess: return TSLocalizedString(@"ota.success");
        case TSFileOTAPhaseFailed: return TSLocalizedString(@"ota.upgrade_failed");
        case TSFileOTAPhaseCancelled: return TSLocalizedString(@"ota.canceled");
        case TSFileOTAPhaseBusy: return TSLocalizedString(@"ota.phase.busy");
        case TSFileOTAPhaseLowBattery: return TSLocalizedString(@"ota.phase.low");
        case TSFileOTAPhaseInvalidFile: return TSLocalizedString(@"ota.phase.invalid");
    }
}

// 活动期间不额外发送电量查询
- (void)refreshDevice {
    [self reconcileConnection];
    TSDeviceConnectionSnapshot *snapshot = self.currentSnapshot;
    if (self.isActive || self.isTerminal || !self.isConnected) return;
    NSUInteger generation = self.generation;
    [[TopStepComKit sharedInstance].battery getBatteryInfoCompletion:^(TSBatteryModel *battery, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (generation != self.generation || self.isActive || !self.isConnected ||
                snapshot.connectionGeneration != self.currentSnapshot.connectionGeneration) return;
            if (battery && !error && battery.percentage <= 100) {
                self.batteryPercentage = @(battery.percentage);
                [self publish];
            }
        });
    }];
}

// 只保留通过本地校验的文件
- (void)selectFileURL:(NSURL *)fileURL {
    if (self.isActive || self.stage == TSFileOTAPhaseBusy || self.stage == TSFileOTAPhaseSuccess) return;
    if (!self.isConnected) return;
    NSNumber *battery = self.batteryPercentage;
    [self resetTask];
    self.batteryPercentage = battery;
    self.target = self.currentSnapshot;
    [self readDeviceDetails];
    self.fileURL = fileURL;
    self.stage = [self validateFile] ? TSFileOTAPhaseReady : TSFileOTAPhaseInvalidFile;
    [self publish];
}

// 重试仍须完整检查
- (void)start {
    if (self.stage != TSFileOTAPhaseReady && self.stage != TSFileOTAPhaseFailed &&
        self.stage != TSFileOTAPhaseCancelled) return;
    [self checkWithManualStart:self.stage == TSFileOTAPhaseFailed && self.rechecking];
}

// 繁忙或低电量恢复后不得自动下发
- (void)recheck {
    if (self.stage != TSFileOTAPhaseBusy && self.stage != TSFileOTAPhaseLowBattery) return;
    [self checkWithManualStart:YES];
}

// 等待取消结果，拒绝后恢复当前传输
- (void)cancel {
    if (!self.canCancel) return;
    NSUInteger generation = self.generation;
    self.stage = TSFileOTAPhaseCancelling;
    [self publish];
    [self.provider cancelFirmwareUpgrade:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.generation != generation || self.stage != TSFileOTAPhaseCancelling) return;
            if (success && !error) {
                [self finish:TSFileOTAPhaseCancelled];
            } else {
                self.cancellationDeclined = YES;
                self.failureReason = error.localizedDescription;
                self.stage = self.progress == 100 ? TSFileOTAPhaseWaiting : TSFileOTAPhaseTransferring;
                [self publish];
            }
        });
    }];
}

// 用户确认结果后才移除列表提示
- (void)acknowledge {
    if (self.isActive) return;
    [self resetTask];
    [self publish];
}

#pragma mark - 私有方法

// 读取协调器维护的当前连接
- (TSDeviceConnectionSnapshot *)currentSnapshot {
    return TSDeviceCoordinator.sharedInstance.snapshot;
}

// 使用主固件公开接口
- (id<TSFirmwareUpgradeInterface>)firmwareProvider {
    return TopStepComKit.sharedInstance.firmwareUpgrade;
}

// 跨手表重启确认同一设备
- (BOOL)matchesTarget:(TSDeviceConnectionSnapshot *)snapshot {
    if (!self.target) return YES;
    if (self.target.activeSDKType != snapshot.activeSDKType || !snapshot.peripheral || !self.target.peripheral) return NO;
    return self.target.peripheral == snapshot.peripheral ||
           [TSPeripheral isEqualPeripheral:self.target.peripheral another:snapshot.peripheral];
}

// 固定目标名称和升级前版本，完成后只显示同设备实际更新的版本
- (void)readDeviceDetails {
    TSDeviceConnectionSnapshot *snapshot = self.currentSnapshot;
    if (!snapshot.isReady || ![self matchesTarget:snapshot]) return;
    NSString *version = snapshot.peripheral.projectInfo.firmVersion;
    if (!self.isActive && !self.isTerminal) {
        self.deviceName = snapshot.peripheral.systemInfo.bleName;
        self.currentVersion = version;
    } else if (self.stage == TSFileOTAPhaseSuccess && version.length && ![version isEqualToString:self.currentVersion]) {
        self.confirmedVersion = version;
    }
}

// 忽略临时断连，已更换设备时不复用草稿和旧结果
- (void)reconcileConnection {
    TSDeviceConnectionSnapshot *snapshot = self.currentSnapshot;
    if (self.stage == TSFileOTAPhaseChecking &&
        (!self.isConnected || self.target.connectionGeneration != snapshot.connectionGeneration)) {
        self.failureReason = TSLocalizedString(@"ota.connection_changed");
        [self finish:TSFileOTAPhaseFailed];
        return;
    }
    if (!self.isActive && snapshot.isReady && ![self matchesTarget:snapshot]) {
        [self resetTask];
    }
    if (!snapshot.isReady && !self.isActive) self.batteryPercentage = nil;
    [self readDeviceDetails];
    [self publish];
}

// 协调器在主线程发送连接事件
- (void)connectionChanged:(NSNotification *)notification {
    [self reconcileConnection];
}

// 解绑时丢弃非活动设备信息，已下发任务仍等待 SDK 结束
- (void)bindingCleared:(NSNotification *)notification {
    if (!self.isActive) [self resetTask];
    [self publish];
}

// 只清理本次会话的引用
- (void)resetTask {
    self.generation++;
    self.stage = TSFileOTAPhaseIdle;
    self.progress = -1;
    self.rechecking = NO;
    self.managesReconnect = NO;
    self.cancellationDeclined = NO;
    self.failureReason = nil;
    self.fileURL = nil;
    self.fileSize = nil;
    self.confirmedVersion = nil;
    self.target = nil;
    self.provider = nil;
    self.batteryPercentage = nil;
    self.currentVersion = nil;
    self.deviceName = nil;
}

// 选包和重试都校验导入路径，防止系统回收临时文件
- (BOOL)validateFile {
    NSURL *fileURL = self.fileURL;
    BOOL supported = fileURL.isFileURL && [@[@"fot", @"bin", @"zip", @"up3"] containsObject:fileURL.pathExtension.lowercaseString];
    NSDictionary *attributes = supported ? [NSFileManager.defaultManager attributesOfItemAtPath:fileURL.path error:nil] : nil;
    if (![attributes.fileType isEqualToString:NSFileTypeRegular] || attributes.fileSize == 0 ||
        ![NSFileManager.defaultManager isReadableFileAtPath:fileURL.path]) {
        self.failureReason = supported ? TSLocalizedString(@"ota.unreadable") :
            [NSString stringWithFormat:TSLocalizedString(@"ota.invalid_file"), fileURL.lastPathComponent ?: @""];
        self.fileURL = nil;
        self.fileSize = nil;
        return NO;
    }
    self.fileSize = [NSByteCountFormatter stringFromByteCount:attributes.fileSize countStyle:NSByteCountFormatterCountStyleFile];
    return YES;
}

// 发起条件检查前即锁定任务，检查通过后再次验证连接代次
- (void)checkWithManualStart:(BOOL)manualStart {
    if (!self.isConnected) {
        [self reconcileConnection];
        return;
    }
    self.generation++;
    NSUInteger generation = self.generation;
    self.progress = -1;
    self.failureReason = nil;
    self.rechecking = manualStart;
    self.cancellationDeclined = NO;
    if (![self validateFile]) {
        [self finish:TSFileOTAPhaseInvalidFile];
        return;
    }
    self.target = self.currentSnapshot;
    self.provider = self.firmwareProvider;
    if (!self.provider) {
        self.failureReason = TSLocalizedString(@"ota.unavailable");
        [self finish:TSFileOTAPhaseFailed];
        return;
    }
    TSFileTransferModel *model = [TSFileTransferModel modelWithLocalFilePath:self.fileURL.path];
    self.stage = TSFileOTAPhaseChecking;
    [self publish];
    [self.provider checkFirmwareUpgradeConditions:model completion:^(BOOL canUpgrade, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.generation != generation || self.stage != TSFileOTAPhaseChecking) return;
            if (!self.isConnected || self.target.connectionGeneration != self.currentSnapshot.connectionGeneration) {
                self.failureReason = TSLocalizedString(@"ota.connection_changed");
                [self finish:TSFileOTAPhaseFailed];
            } else if (!canUpgrade || error) {
                [self failWithError:error];
            } else if (manualStart) {
                [self finish:TSFileOTAPhaseReady];
            } else {
                [self beginTransfer:model];
            }
        });
    }];
}

// 进度不回退，只有 SDK 的最终回调才能结束传输
- (void)beginTransfer:(TSFileTransferModel *)model {
    NSUInteger generation = self.generation;
    self.managesReconnect = [self.provider respondsToSelector:@selector(managesMainFirmwareUpgradeReconnect)] &&
        [self.provider managesMainFirmwareUpgradeReconnect];
    self.stage = TSFileOTAPhaseTransferring;
    self.progress = 0;
    [self publish];
    [self.provider startFirmwareUpgrade:model progress:^(TSFileTransferStatus state, NSInteger progress) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (![self acceptsTransfer:generation] || progress <= self.progress || progress > 100) return;
            self.progress = progress;
            if (progress == 100 && self.stage != TSFileOTAPhaseCancelling) self.stage = TSFileOTAPhaseWaiting;
            [self publish];
        });
    } success:^(TSFileTransferStatus state) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (![self acceptsTransfer:generation]) return;
            self.progress = 100;
            [self finish:TSFileOTAPhaseSuccess];
        });
    } failure:^(TSFileTransferStatus state, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (![self acceptsTransfer:generation]) return;
            if (state == eTSFileTransferStatusCanceled || error.code == eTSErrorUserCancelled) {
                [self finish:TSFileOTAPhaseCancelled];
            } else {
                [self failWithError:error];
            }
        });
    }];
}

// 相同代次只采纳第一个终态
- (BOOL)acceptsTransfer:(NSUInteger)generation {
    return self.generation == generation && self.isActive && self.stage != TSFileOTAPhaseChecking;
}

// 将 SDK 可恢复的检查错误与普通失败分开处理
- (void)failWithError:(NSError *)error {
    switch (error.code) {
        case eTSErrorIsBusy:
        case eTSErrorPreTaskExecuting:
        case eTSErrorChannelBusy:
            self.progress = -1;
            [self finish:TSFileOTAPhaseBusy];
            break;
        case eTSErrorLowBattery:
        case eTSBleErrorLowBattery:
            self.batteryPercentage = nil;
            [self finish:TSFileOTAPhaseLowBattery];
            break;
        default:
            self.failureReason = error.localizedDescription ?: TSLocalizedString(@"ota.upgrade_failed_msg");
            [self finish:TSFileOTAPhaseFailed];
            break;
    }
}

// 释放当前接口，保留结果直至用户确认
- (void)finish:(TSFileOTAPhase)phase {
    self.stage = phase;
    self.provider = nil;
    self.managesReconnect = NO;
    if (phase != TSFileOTAPhaseFailed && phase != TSFileOTAPhaseInvalidFile) self.failureReason = nil;
    self.cancellationDeclined = NO;
    [self reconcileConnection];
}

// 列表和详情在同一主线程事件中读取最新状态
- (void)publish {
    [NSNotificationCenter.defaultCenter postNotificationName:TSFileOTASessionDidChangeNotification object:self];
}

@end
