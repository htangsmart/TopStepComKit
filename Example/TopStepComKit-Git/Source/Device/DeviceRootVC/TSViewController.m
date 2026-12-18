//
//  TSViewController.m
//  TopStepComKit
//
//  Created by rd@hetangsmart.com on 12/23/2024.
//  Copyright (c) 2024 rd@hetangsmart.com. All rights reserved.
//

#import "TSViewController.h"

#import <TopStepAIKit/TopStepAIKit.h>

#import "TSDeviceScanVC.h"
#import "TSDeviceCoordinator.h"
#import "TSDeviceLogVC.h"
#import "TSDeviceMenuBuilder.h"
#import "TSTakePhotoVC.h"
#import "TSPeripheralInfoVC.h"
#import "TSDeviceStatusCardView.h"

NSNotificationName const TSDailyActivityReportDidUpdateNotification = @"TSDailyActivityReportDidUpdateNotification";
NSString * const TSDailyActivityReportActivityUserInfoKey = @"TSDailyActivityReportActivityUserInfoKey";
NSString * const TSDailyActivityReportIsFromDeviceUserInfoKey = @"TSDailyActivityReportIsFromDeviceUserInfoKey";

// ─── Section 枚举 ───────────────────────────────────────────────────────────
typedef NS_ENUM(NSUInteger, TSHomeSection) {
    TSHomeSectionDevice = 0,       // 设备功能
    TSHomeSectionSettings,         // 系统设置
    TSHomeSectionCustom,           // 定制功能
    TSHomeSectionDanger,           // 危险操作
    TSHomeSectionCount
};

// ─── TSViewController ────────────────────────────────────────────────────────
@interface TSViewController () <CBCentralManagerDelegate>

@property (nonatomic, strong) CBCentralManager       *centralManager;
@property (nonatomic, strong) TSDeviceStatusCardView *statusCard;
// 缓存 sectionData，避免每次 tableView 回调都重建
@property (nonatomic, strong) NSArray<NSArray *>     *cachedSectionData;
@property (nonatomic, assign) BOOL                   deviceCallbacksRegistered;
// 记录查询中或已确认实时日志能力的连接，避免重复探测。
@property (nonatomic, copy, nullable) NSNumber *realtimeLogGeneration;
// 仅在历史日志不可用时，菜单需要实时日志的查询结果。
@property (nonatomic, assign) BOOL realtimeLogSupported;

@end

@implementation TSViewController

#pragma mark - Lifecycle

- (instancetype)init {
    self = [super init];
    if (self) {
        // 一级页面，显示 TabBar
        self.hidesBottomBarWhenPushed = NO;
    }
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self ts_initData];
    [self ts_initViews];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(ts_handleDeviceSnapshotChanged:)
                                                 name:TSDeviceConnectionSnapshotDidChangeNotification
                                               object:[TSDeviceCoordinator sharedInstance]];
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(ts_handleCameraAction:)
                                                 name:TSDemoCameraActionDidReceiveNotification
                                               object:[TSDeviceCoordinator sharedInstance]];
    // 设备仅在前台上报且回前台不补发，回前台后需主动拉一次当天活动基线
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(ts_handleAppDidBecomeActive:)
                                                 name:UIApplicationDidBecomeActiveNotification
                                               object:nil];
    [self ts_applyDeviceSnapshot:[TSDeviceCoordinator sharedInstance].snapshot];
}

/** 接收统一连接快照 */
- (void)ts_handleDeviceSnapshotChanged:(NSNotification *)notification {
    TSDeviceConnectionSnapshot *snapshot = notification.userInfo[TSDeviceConnectionSnapshotUserInfoKey];
    [self ts_applyDeviceSnapshot:snapshot];
}

/** 只消费协调器转发的进入动作，拍摄页自行消费其他相机动作 */
- (void)ts_handleCameraAction:(NSNotification *)notification {
    TSCameraAction action = [notification.userInfo[TSDemoCameraActionUserInfoKey] integerValue];
    if (action != TSCameraActionEnterCamera ||
        UIApplication.sharedApplication.applicationState != UIApplicationStateActive) {
        return;
    }
    for (UIViewController *controller in self.navigationController.viewControllers) {
        if ([controller isKindOfClass:[TSTakePhotoVC class]]) {
            return;
        }
    }
    TSTakePhotoVC *controller = [[TSTakePhotoVC alloc] init];
    controller.isTriggeredByDevice = YES;
    [self.navigationController pushViewController:controller animated:YES];
}

/** 根据连接快照更新页面级监听与 UI */
- (void)ts_applyDeviceSnapshot:(TSDeviceConnectionSnapshot *)snapshot {
    if (snapshot.isReady) {
        [self ts_ensureDeviceCallbacksRegistered];
    } else {
        [self ts_resetDeviceCallbacksRegistration];
    }
    [self ts_refreshStatusCard];
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    [self ts_refreshStatusCard];
}

#pragma mark - Setup

- (void)ts_initData {
    [self ts_applyNavTitle];
    self.view.backgroundColor = TSColor_Background;

    // CBCentralManager 仅用于检查蓝牙权限
    self.centralManager = [[CBCentralManager alloc] initWithDelegate:self
                                                               queue:nil
                                                             options:@{CBCentralManagerOptionShowPowerAlertKey: @YES}];
}

/**
 * 连接成功后注册电量变化和活动数据主动上报，相机监听由协调器唯一持有
 */
- (void)ts_registerDeviceCallbacks {
    __weak typeof(self) weakSelf = self;

    // 电量变化：实时更新状态卡片（多电池设备每个部件变化时各回调一次，调用 applyBatteryUpdate: 增量更新）
    [[[TopStepComKit sharedInstance] battery] registerBatteryDidChanged:^(TSBatteryModel *batteryModel, NSError *error) {
        if (!batteryModel) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            [strongSelf.statusCard applyBatteryUpdate:batteryModel];
        });
    }];

    // 活动数据主动上报：全 App 只在这里注册一次，其他页面通过通知消费
    [self ts_registerActivityReportIfSupported];
}

#pragma mark - Activity Report

/**
 * 设备支持时注册当前活动数据上报监听，并补拉一次当天基线。
 * SDK 约定：重复注册覆盖上一个回调；注册后不会立刻上报，需主动同步一次初始值。
 */
- (void)ts_registerActivityReportIfSupported {
    id<TSDailyActivityInterface> dailyActivity = [[TopStepComKit sharedInstance] dailyActivity];
    if (![dailyActivity isSupportActivityReport]) {
        TSLog(@"[TSViewController] 当前设备不支持活动数据主动上报，跳过注册");
        return;
    }

    __weak typeof(self) weakSelf = self;
    [dailyActivity registerCurrentActivityDidChanged:^(TSActivityDailyModel *currentActivity, NSError *error) {
        if (error || !currentActivity) {
            TSLog(@"[TSViewController] 活动数据上报回调错误: %@", error);
            return;
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            TSLog(@"[TSViewController] 收到设备活动上报 steps=%ld calories=%ld distance=%ld",
                  (long)currentActivity.steps, (long)currentActivity.calories, (long)currentActivity.distance);
            [strongSelf ts_postActivityReport:currentActivity isFromDevice:YES];
        });
    }];

    [self ts_refreshActivityBaseline];
}

/**
 * 主动同步一次当天活动数据作为基线并广播（注册后 / 回前台时调用）
 */
- (void)ts_refreshActivityBaseline {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    if (!snapshot.isReady) return;
    NSUInteger connectionGeneration = snapshot.connectionGeneration;

    __weak typeof(self) weakSelf = self;
    [[[TopStepComKit sharedInstance] dailyActivity]
     syncTodayDailyExerciseDataCompletion:^(TSActivityDailyModel *todayActivity, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            if (error || !todayActivity) {
                TSLog(@"[TSViewController] 同步当天活动基线失败: %@", error);
                return;
            }
            // 回调期间断连 / 换设备则丢弃，避免旧设备数据串台
            TSDeviceConnectionSnapshot *latestSnapshot = [TSDeviceCoordinator sharedInstance].snapshot;
            if (!latestSnapshot.isReady || latestSnapshot.connectionGeneration != connectionGeneration) {
                return;
            }
            [strongSelf ts_postActivityReport:todayActivity isFromDevice:NO];
        });
    }];
}

/**
 * 广播当天活动数据快照（主线程）
 */
- (void)ts_postActivityReport:(TSActivityDailyModel *)activity isFromDevice:(BOOL)isFromDevice {
    [[NSNotificationCenter defaultCenter] postNotificationName:TSDailyActivityReportDidUpdateNotification
                                                        object:self
                                                      userInfo:@{
        TSDailyActivityReportActivityUserInfoKey: activity,
        TSDailyActivityReportIsFromDeviceUserInfoKey: @(isFromDevice),
    }];
}

/**
 * 移除活动数据上报监听（解绑时调用）
 */
- (void)ts_unregisterActivityReport {
    [[[TopStepComKit sharedInstance] dailyActivity] registerCurrentActivityDidChanged:nil];
}

/**
 * App 回到前台：设备不会补发，主动拉一次当天活动基线
 */
- (void)ts_handleAppDidBecomeActive:(NSNotification *)notification {
    if (![TSDeviceCoordinator sharedInstance].snapshot.isReady) return;
    if (![[[TopStepComKit sharedInstance] dailyActivity] isSupportActivityReport]) return;
    [self ts_refreshActivityBaseline];
}

- (void)ts_ensureDeviceCallbacksRegistered {
    if (self.deviceCallbacksRegistered) return;
    if (![TSDeviceCoordinator sharedInstance].snapshot.isReady) return;

    [self ts_registerDeviceCallbacks];
    self.deviceCallbacksRegistered = YES;
}

- (void)ts_resetDeviceCallbacksRegistration {
    self.deviceCallbacksRegistered = NO;
}

- (void)ts_initViews {
    // 移除父类 setupViews 已加入的 Plain 样式 tableView
    [self.sourceTableview removeFromSuperview];

    // 重建为 InsetGrouped 样式（iOS 13+），通过 property setter 赋值
    UITableView *groupedTable;
    if (@available(iOS 13.0, *)) {
        groupedTable = [[UITableView alloc] initWithFrame:CGRectZero style:UITableViewStyleInsetGrouped];
    } else {
        groupedTable = [[UITableView alloc] initWithFrame:CGRectZero style:UITableViewStyleGrouped];
    }
    self.sourceTableview = groupedTable;
    self.sourceTableview.delegate        = self;
    self.sourceTableview.dataSource      = self;
    self.sourceTableview.backgroundColor = TSColor_Background;
    self.sourceTableview.showsVerticalScrollIndicator = YES;
    if (@available(iOS 15.0, *)) {
        self.sourceTableview.sectionHeaderTopPadding = 0;
    }
    [self.view addSubview:self.sourceTableview];

    // 顶部设备状态卡片（tableView 的 headerView）
    [self ts_buildTableHeaderView];
}

- (void)ts_buildTableHeaderView {
    CGFloat cardH   = 88.f;
    CGFloat margin  = 16.f;
    CGFloat screenW = UIScreen.mainScreen.bounds.size.width;

    UIView *container = [[UIView alloc] initWithFrame:CGRectMake(0, 0, screenW, cardH + margin * 2)];
    container.backgroundColor = [UIColor clearColor];

    self.statusCard = [[TSDeviceStatusCardView alloc] initWithFrame:CGRectMake(margin, margin, screenW - margin * 2, cardH)];
    [container addSubview:self.statusCard];

    UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(ts_statusCardTapped)];
    [self.statusCard addGestureRecognizer:tap];
    self.statusCard.userInteractionEnabled = YES;

    __weak typeof(self) weakSelf = self;
    self.statusCard.onReconnectTap = ^{
        [[TSDeviceCoordinator sharedInstance] reconnectWithCompletion:^(BOOL success, NSError *error) {
            if (!success) {
                [weakSelf.statusCard updateConnectionFailed];
            }
        }];
    };

    self.sourceTableview.tableHeaderView = container;
}

- (void)layoutViews {
    CGFloat topOffset = self.ts_navigationBarTotalHeight;
    if (topOffset <= 0) topOffset = self.view.safeAreaInsets.top;
    self.sourceTableview.frame = CGRectMake(0, topOffset,
                                            self.view.frame.size.width,
                                            CGRectGetHeight(self.view.frame) - topOffset);

    // 更新 headerView 和 statusCard 的宽度，适配屏幕旋转/分屏
    [self ts_updateTableHeaderLayout];
}

/// 更新 headerView 布局以适配当前宽度
- (void)ts_updateTableHeaderLayout {
    CGFloat cardH  = 88.f;
    CGFloat margin = 16.f;
    CGFloat viewW  = CGRectGetWidth(self.view.bounds);

    UIView *header = self.sourceTableview.tableHeaderView;
    if (!header) return;

    CGRect headerFrame = CGRectMake(0, 0, viewW, cardH + margin * 2);
    if (!CGRectEqualToRect(header.frame, headerFrame)) {
        header.frame = headerFrame;
        self.statusCard.frame = CGRectMake(margin, margin, viewW - margin * 2, cardH);
        // 重新赋值 tableHeaderView 触发 tableView 重新计算高度
        self.sourceTableview.tableHeaderView = header;
    }
}

#pragma mark - Status Card

/// 重建缓存并刷新列表
- (void)ts_reloadTableData {
    self.cachedSectionData = [self ts_buildSectionData];
    [self.sourceTableview reloadData];
}

- (void)ts_refreshStatusCard {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    // BLE 已连接但会话仍在准备时，顶部状态应立即反映链路状态。
    // 电池等设备信息仍需等待业务会话就绪后再读取。
    if (snapshot.connectionState == eTSBleStateConnected && !snapshot.isReady) {
        TSPeripheral *peripheral = snapshot.peripheral;
        [self.statusCard updateConnected:YES
                              deviceName:peripheral.systemInfo.bleName
                               macAddress:peripheral.systemInfo.mac
                                batteries:nil];
        [self ts_reloadTableData];
        return;
    }
    if (snapshot.isReady) {
        // 菜单能力随会话刷新，不等待电量请求完成。
        [self ts_reloadTableData];
        TSPeripheral *peripheral = snapshot.peripheral;
        NSUInteger connectionGeneration = snapshot.connectionGeneration;
        __weak typeof(self) weakSelf = self;
        [[[TopStepComKit sharedInstance] battery]
            getAllBatteriesInfoCompletion:^(NSArray<TSBatteryModel *> *batteryModels, NSError *error) {
            dispatch_async(dispatch_get_main_queue(), ^{
                __strong typeof(weakSelf) strongSelf = weakSelf;
                TSDeviceConnectionSnapshot *latestSnapshot = [TSDeviceCoordinator sharedInstance].snapshot;
                if (!strongSelf || !latestSnapshot.isReady ||
                    latestSnapshot.connectionGeneration != connectionGeneration) {
                    return;
                }
                [strongSelf.statusCard updateConnected:YES
                                            deviceName:peripheral.systemInfo.bleName
                                            macAddress:peripheral.systemInfo.mac
                                             batteries:batteryModels];
            });
        }];
        return;
    }

    if (snapshot.isTransitioning ||
        (snapshot.hasBinding && snapshot.sdkState == TSDemoSDKStateReady &&
         snapshot.connectionState != eTSBleStateDisconnected)) {
        [self.statusCard updateConnecting];
    } else if (snapshot.error && snapshot.hasBinding) {
        [self.statusCard updateConnectionFailed];
    } else {
        [self.statusCard updateConnected:NO deviceName:nil macAddress:nil batteries:nil];
    }
    [self ts_reloadTableData];
}

/**
 * 设备状态卡片点击：已连接时进入设备信息页，未连接时进入扫描页，连接失败时无响应（用重连按钮操作）
 */
- (void)ts_statusCardTapped {

    // 已连接设备，进入设备信息页
    if ([TSDeviceCoordinator sharedInstance].snapshot.isReady) {
        TSPeripheralInfoVC *infoVC = [[TSPeripheralInfoVC alloc] init];
        [self.navigationController pushViewController:infoVC animated:YES];
    }
}

#pragma mark - Navigation Title

- (void)ts_applyNavTitle {
    self.title = TSLocalizedString(@"device.title");
}

#pragma mark - Section Data

/**
 * 构建所有 section 数据，根据设备能力设置 enabled
 */
- (NSArray<NSArray *> *)ts_buildSectionData {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    [self ts_queryRealtimeLogIfNeeded:snapshot];
    return [TSDeviceMenuBuilder sectionDataWithSnapshot:snapshot realtimeLogSupported:self.realtimeLogSupported];
}

// 历史日志已可用时入口立即启用，实时能力由日志页自行查询。
- (void)ts_queryRealtimeLogIfNeeded:(TSDeviceConnectionSnapshot *)snapshot {
    NSUInteger generation = snapshot.connectionGeneration;
    if (snapshot.isReady && [self.realtimeLogGeneration isEqualToNumber:@(generation)]) {
        return;
    }
    self.realtimeLogGeneration = nil;
    self.realtimeLogSupported = NO;
    if (!snapshot.isReady) {
        return;
    }
    id<TSPeripheralLogInterface> peripheralLog = [TopStepComKit sharedInstance].peripheralLog;
    if (peripheralLog.isSupport || ![TSDeviceLogVC canQueryRealtimeLog:peripheralLog]) {
        return;
    }

    self.realtimeLogGeneration = @(generation);
    __weak typeof(self) weakSelf = self;
    [peripheralLog queryRealtimeLogCapabilityWithCompletion:^(TSPeripheralRealtimeLogCapability capability, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            TSDeviceConnectionSnapshot *current = [TSDeviceCoordinator sharedInstance].snapshot;
            if (!strongSelf || !current.isReady || current.connectionGeneration != generation) {
                return;
            }
            if (error) {
                // 临时查询失败时允许下次刷新菜单重试。
                strongSelf.realtimeLogGeneration = nil;
                return;
            }
            if (capability == TSPeripheralRealtimeLogCapabilityReceiveOnly ||
                capability == TSPeripheralRealtimeLogCapabilityReceiveAndControl) {
                strongSelf.realtimeLogSupported = YES;
                [strongSelf ts_reloadTableData];
            }
        });
    }];
}

- (NSArray<NSArray *> *)currentSectionData {
    if (!_cachedSectionData) {
        _cachedSectionData = [self ts_buildSectionData];
    }
    return _cachedSectionData;
}

#pragma mark - UITableViewDataSource

- (NSInteger)numberOfSectionsInTableView:(UITableView *)tableView {
    return TSHomeSectionCount;
}

- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    if (section < (NSInteger)self.currentSectionData.count) {
        return self.currentSectionData[section].count;
    }
    return 0;
}

- (NSString *)tableView:(UITableView *)tableView titleForHeaderInSection:(NSInteger)section {
    switch (section) {
        case TSHomeSectionDevice:     return TSLocalizedString(@"device.section.features");
        case TSHomeSectionSettings:   return TSLocalizedString(@"device.section.settings");
        case TSHomeSectionCustom:     return TSLocalizedString(@"device.section.custom");
        case TSHomeSectionDanger:     return TSLocalizedString(@"device.section.danger");
        default: return nil;
    }
}

- (CGFloat)tableView:(UITableView *)tableView heightForRowAtIndexPath:(NSIndexPath *)indexPath {
    return 60;
}

- (CGFloat)tableView:(UITableView *)tableView heightForHeaderInSection:(NSInteger)section {
    return 40;
}

- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    static NSString *cellID = @"kTSHomeCell";
    TSTableViewCell *cell = [tableView dequeueReusableCellWithIdentifier:cellID];
    if (!cell) {
        cell = [[TSTableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:cellID];
    }
    if (indexPath.section < (NSInteger)self.currentSectionData.count) {
        NSArray *rows = self.currentSectionData[indexPath.section];
        if (indexPath.row < (NSInteger)rows.count) {
            [cell reloadCellWithModel:rows[indexPath.row]];
        }
    }
    return cell;
}

#pragma mark - UITableViewDelegate

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    [tableView deselectRowAtIndexPath:indexPath animated:YES];

    if (indexPath.section >= (NSInteger)self.currentSectionData.count) return;
    NSArray *rows = self.currentSectionData[indexPath.section];
    if (indexPath.row >= (NSInteger)rows.count) return;

    TSValueModel *value = rows[indexPath.row];
    if (!value.enabled) return;

    // 解绑设备：危险操作 section 且 vcName 为 nil
    if (indexPath.section == TSHomeSectionDanger && value.vcName == nil) {
        [self ts_handleUnbind];
    } else if (value.kitType == eTSKitBle) {
        [self ts_checkBluetooth];
    } else {
        [self ts_pushVCWithModel:value];
    }
}

#pragma mark - Navigation

- (void)ts_pushVCWithModel:(TSValueModel *)model {
    if (model.vcName.length == 0) return;
    Class cls = NSClassFromString(model.vcName);
    if (!cls) return;
    TSBaseVC *vc = [[cls alloc] init];
    vc.title = model.valueName;
    [self ts_pushVC:vc];
}

- (void)ts_pushVC:(UIViewController *)vc {
    if (!vc) return;
    if (self.navigationController) {
        [self.navigationController pushViewController:vc animated:YES];
    }
}

#pragma mark - Unbind

/**
 * 处理解绑操作
 */
- (void)ts_handleUnbind {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    BOOL isConnected = snapshot.connectionState == eTSBleStateConnected;
    __weak typeof(self) weakSelf = self;

    if (isConnected) {
        // 设备在线：正常解绑，通知设备
        UIAlertController *alert = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"unbind.title")
                                                                       message:TSLocalizedString(@"unbind.message")
                                                                preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.cancel") style:UIAlertActionStyleCancel handler:nil]];
        [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"unbind.action") style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action) {
            [weakSelf ts_performUnbindLocally:NO];
        }]];
        [self presentViewController:alert animated:YES completion:nil];
    } else {
        // 设备离线：取消回连后清除本地绑定
        UIAlertController *alert = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"unbind.offline.title")
                                                                       message:TSLocalizedString(@"unbind.offline.message")
                                                                preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.cancel") style:UIAlertActionStyleCancel handler:nil]];
        [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"unbind.offline.action") style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action) {
            [weakSelf ts_performUnbindLocally:YES];
        }]];
        [self presentViewController:alert animated:YES completion:nil];
    }
}

/** 按用户确认的方式解绑，并在成功后清理页面监听 */
- (void)ts_performUnbindLocally:(BOOL)localOnly {
    __weak typeof(self) weakSelf = self;
    TSCompletionBlock completion = ^(BOOL success, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (success) {
            [strongSelf ts_unregisterActivityReport];
            [strongSelf ts_resetDeviceCallbacksRegistration];
        } else {
            [strongSelf showAlertWithMsg:error.localizedDescription ?: TSLocalizedString(@"unbind.failed")];
        }
    };
    TSDeviceCoordinator *coordinator = [TSDeviceCoordinator sharedInstance];
    if (localOnly) {
        [coordinator clearLocalBindingWithCompletion:completion];
    } else {
        [coordinator unbindWithCompletion:completion];
    }
}

#pragma mark - Bluetooth Permission

- (void)ts_checkBluetooth {
    switch (self.centralManager.state) {
        case CBManagerStatePoweredOn: {
            dispatch_async(dispatch_get_main_queue(), ^{
                TSDeviceScanVC *scanVC = [[TSDeviceScanVC alloc] init];
                [self.navigationController pushViewController:scanVC animated:YES];
            });
            break;
        }
        case CBManagerStatePoweredOff: {
            [self ts_showBluetoothAlert:TSLocalizedString(@"ble.turn_on")];
            break;
        }
        case CBManagerStateUnauthorized: {
            [self ts_showBluetoothAlert:TSLocalizedString(@"ble.authorize")];
            break;
        }
        default:
            break;
    }
}

- (void)ts_showBluetoothAlert:(NSString *)message {
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"ble.unavailable")
                                                                   message:message
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.go_settings")
                                             style:UIAlertActionStyleDefault
                                           handler:^(UIAlertAction *action) {
        NSURL *url = [NSURL URLWithString:UIApplicationOpenSettingsURLString];
        if ([[UIApplication sharedApplication] canOpenURL:url]) {
            [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
        }
    }]];
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.cancel") style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:alert animated:YES completion:nil];
}

#pragma mark - CBCentralManagerDelegate

- (void)centralManagerDidUpdateState:(CBCentralManager *)central {
    TSLog(@"[TSViewController] 蓝牙状态变化: %ld", (long)central.state);
    // 仅记录日志和刷新状态，不弹窗打扰用户
    dispatch_async(dispatch_get_main_queue(), ^{
        [self ts_refreshStatusCard];
    });
}

@end
