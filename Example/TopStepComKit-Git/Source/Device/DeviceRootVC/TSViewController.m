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
#import "TSFileOTASession.h"
#import "TSFileOTATheme.h"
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

#pragma mark - 设备页固件升级任务

static const CGFloat kOTAMenuRowHeight = 84.f;
static const CGFloat kOTAMenuIconSize = 36.f;

// 任务与普通菜单分别复用，避免状态、进度或点击权限带到其他功能。
@interface TSFileOTAMenuCell : UITableViewCell

// 保持设备页原有的绿色图标。
@property (nonatomic, strong) UIImageView *menuIcon;
// 保持设备页原有的菜单名称。
@property (nonatomic, strong) UILabel *menuTitleLabel;
// 当前阶段或待查看的结果。
@property (nonatomic, strong) UILabel *statusLabel;
// 仅当 SDK 给出传输进度时展示。
@property (nonatomic, strong) UILabel *percentageLabel;
// 传输进度条。
@property (nonatomic, strong) UIProgressView *progressView;
// 检查和回连时没有新的百分比，单独提示仍在处理。
@property (nonatomic, strong) UIActivityIndicatorView *activityIndicator;

@end

@implementation TSFileOTAMenuCell

#pragma mark - 生命周期

// 菜单名称与图标复用已有配置，任务行始终允许查看。
- (instancetype)initWithMenuItem:(TSValueModel *)item reuseIdentifier:(NSString *)reuseIdentifier {
    self = [super initWithStyle:UITableViewCellStyleDefault reuseIdentifier:reuseIdentifier];
    if (self) {
        self.backgroundColor = TSColor_Card;
        self.accessoryType = UITableViewCellAccessoryDisclosureIndicator;
        self.menuIcon = [[UIImageView alloc] init];
        self.menuIcon.backgroundColor = item.iconColor;
        self.menuIcon.contentMode = UIViewContentModeCenter;
        self.menuIcon.layer.cornerRadius = TSRadius_SM;
        self.menuIcon.clipsToBounds = YES;
        self.menuIcon.tintColor = UIColor.whiteColor;
        if (@available(iOS 13.0, *)) {
            UIImageSymbolConfiguration *symbol =
                [UIImageSymbolConfiguration configurationWithPointSize:20 weight:UIImageSymbolWeightMedium];
            self.menuIcon.image = [UIImage systemImageNamed:item.iconName withConfiguration:symbol];
        } else {
            UILabel *symbol = [[UILabel alloc] initWithFrame:CGRectMake(0, 0, kOTAMenuIconSize, kOTAMenuIconSize)];
            symbol.text = @"↓";
            symbol.textAlignment = NSTextAlignmentCenter;
            symbol.textColor = UIColor.whiteColor;
            symbol.font = TSFont_H1;
            [self.menuIcon addSubview:symbol];
        }
        [self.contentView addSubview:self.menuIcon];

        self.menuTitleLabel = [[UILabel alloc] init];
        self.menuTitleLabel.text = item.valueName;
        self.menuTitleLabel.textColor = TSColor_TextPrimary;
        self.menuTitleLabel.font = [UIFont systemFontOfSize:15 weight:UIFontWeightMedium];
        [self.contentView addSubview:self.menuTitleLabel];
        self.statusLabel = [[UILabel alloc] init];
        self.statusLabel.font = TSFont_Caption;
        self.statusLabel.numberOfLines = 2;
        [self.contentView addSubview:self.statusLabel];
        self.percentageLabel = [[UILabel alloc] init];
        self.percentageLabel.font = [UIFont monospacedDigitSystemFontOfSize:14 weight:UIFontWeightSemibold];
        self.percentageLabel.textColor = TSOTAAccentColor();
        [self.contentView addSubview:self.percentageLabel];
        self.progressView = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
        self.progressView.progressTintColor = TSOTAAccentColor();
        self.progressView.trackTintColor = TSColor_Separator;
        [self.contentView addSubview:self.progressView];
        self.activityIndicator = [[UIActivityIndicatorView alloc] init];
        self.activityIndicator.color = TSOTAAccentColor();
        self.activityIndicator.hidesWhenStopped = YES;
        [self.contentView addSubview:self.activityIndicator];
        self.isAccessibilityElement = YES;
        self.accessibilityLabel = item.valueName;
        self.accessibilityTraits = UIAccessibilityTraitButton;
    }
    return self;
}

// 为复用清除上一次传输的可见信息。
- (void)prepareForReuse {
    [super prepareForReuse];
    self.statusLabel.text = nil;
    self.percentageLabel.text = nil;
    self.progressView.hidden = YES;
    self.progressView.progress = 0;
    [self.activityIndicator stopAnimating];
    self.accessibilityValue = nil;
}

// 进度条和第二行文字按实际内容取高，给窄屏和长译文预留空间。
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat height = CGRectGetHeight(self.contentView.bounds);
    self.menuIcon.frame = CGRectMake(TSSpacing_MD, (height - kOTAMenuIconSize) / 2, kOTAMenuIconSize, kOTAMenuIconSize);
    CGFloat leading = CGRectGetMaxX(self.menuIcon.frame) + 12;
    CGFloat width = MAX(0, CGRectGetWidth(self.contentView.bounds) - leading - TSSpacing_SM);
    CGFloat statusHeight = ceil([self.statusLabel sizeThatFits:CGSizeMake(width, CGFLOAT_MAX)].height);
    CGFloat blockHeight = 20 + 3 + statusHeight + (self.progressView.hidden ? 0 : 12);
    CGFloat top = floor((height - blockHeight) / 2);
    CGFloat percentageWidth = self.percentageLabel.hidden ? 0 : ceil(self.percentageLabel.intrinsicContentSize.width);
    CGFloat indicatorWidth = self.activityIndicator.isAnimating ? 26 : 0;
    self.menuTitleLabel.frame = CGRectMake(leading, top, MAX(0, width - percentageWidth - indicatorWidth - TSSpacing_SM), 20);
    self.percentageLabel.frame = CGRectMake(leading + width - percentageWidth, top, percentageWidth, 20);
    self.activityIndicator.frame = CGRectMake(leading + width - percentageWidth - indicatorWidth, top, 20, 20);
    self.statusLabel.frame = CGRectMake(leading, top + 23, width, statusHeight);
    self.progressView.frame = CGRectMake(leading, CGRectGetMaxY(self.statusLabel.frame) + 9, width, 2);
}

#pragma mark - 任务展示

// 仅渲染当前快照，不通过百分比推断升级结果。
- (void)updateWithSession:(TSFileOTASession *)session {
    TSFileOTAPhase phase = session.phase;
    BOOL hasProgress = session.progress >= 0 && (phase == TSFileOTAPhaseTransferring ||
        phase == TSFileOTAPhaseReconnecting || phase == TSFileOTAPhaseCancelling);
    BOOL success = phase == TSFileOTAPhaseSuccess;
    if (session.isActive && phase != TSFileOTAPhaseTransferring) {
        [self.activityIndicator startAnimating];
    } else {
        [self.activityIndicator stopAnimating];
    }
    self.progressView.hidden = !hasProgress;
    self.percentageLabel.hidden = !hasProgress && !success;
    self.percentageLabel.textColor = success ? TSOTASuccessColor() : TSOTAAccentColor();
    self.progressView.progress = hasProgress ? session.progress / 100.f : 0;
    self.percentageLabel.text = hasProgress ? [NSString stringWithFormat:@"%ld%%", (long)session.progress] : (success ? @"✓" : nil);
    NSString *format = session.isActive ? TSLocalizedString(@"ota.menu.view_progress") :
                                          TSLocalizedString(@"ota.menu.view_result");
    NSString *status = [NSString stringWithFormat:format, session.statusTitle];
    if (session.phase == TSFileOTAPhaseSuccess && session.confirmedVersion.length) {
        status = [NSString stringWithFormat:TSLocalizedString(@"ota.menu.updated"), session.confirmedVersion];
    }
    self.statusLabel.text = status;
    switch (session.phase) {
        case TSFileOTAPhaseSuccess: self.statusLabel.textColor = TSOTASuccessColor(); break;
        case TSFileOTAPhaseFailed: self.statusLabel.textColor = TSOTADangerColor(); break;
        case TSFileOTAPhaseCancelled: self.statusLabel.textColor = TSOTASecondaryColor(); break;
        case TSFileOTAPhaseLowBattery:
        case TSFileOTAPhaseBusy:
        case TSFileOTAPhaseReconnecting: self.statusLabel.textColor = TSOTAWarningColor(); break;
        default: self.statusLabel.textColor = TSOTAAccentColor(); break;
    }
    self.accessibilityValue = hasProgress ?
        [NSString stringWithFormat:@"%@ %@", status, self.percentageLabel.text] : status;
    [self setNeedsLayout];
}

@end

// ─── TSViewController ────────────────────────────────────────────────────────
@interface TSViewController () <CBCentralManagerDelegate>

@property (nonatomic, strong) CBCentralManager       *centralManager;
@property (nonatomic, strong) TSDeviceStatusCardView *statusCard;
// 缓存 sectionData，避免每次 tableView 回调都重建
@property (nonatomic, strong) NSArray<NSArray *>     *cachedSectionData;
// 菜单构建时按功能类型定位升级入口，避免进度刷新依赖固定行号。
@property (nonatomic, strong, nullable) NSIndexPath *otaIndexPath;
// 记录表格当前是否为扩展行，仅在展收时重新计算行高。
@property (nonatomic, assign) BOOL showsOTAStatus;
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
                                             selector:@selector(ts_handleOTASessionChanged:)
                                                 name:TSFileOTASessionDidChangeNotification
                                               object:[TSFileOTASession sharedInstance]];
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
    // 返回时沿用已监听的设备状态，不在升级期间额外请求电量或设备能力。
    if ([TSFileOTASession sharedInstance].isActive) {
        [self ts_refreshOTAMenu];
        return;
    }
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
 * 连接成功后注册设备回调：相机事件 + 电量变化 + 活动数据主动上报
 */
- (void)ts_registerDeviceCallbacks {
    __weak typeof(self) weakSelf = self;

    // 相机事件：设备主动进入相机时跳转拍照页
    [[[TopStepComKit sharedInstance] camera] registerAppCameraControlledByDevice:^(TSCameraAction action) {
        if (action != TSCameraActionEnterCamera) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            UIViewController *top = strongSelf.navigationController.topViewController;
            if ([top isKindOfClass:[TSTakePhotoVC class]]) return;
            TSTakePhotoVC *vc = [[TSTakePhotoVC alloc] init];
            vc.isTriggeredByDevice = YES;
            [strongSelf.navigationController pushViewController:vc animated:YES];
        });
    }];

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
    if ([TSFileOTASession sharedInstance].isActive) return;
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
    // 准备或升级期间只展示当前连接快照，避免额外读取电量。
    if (snapshot.connectionState == eTSBleStateConnected &&
        (!snapshot.isReady || [TSFileOTASession sharedInstance].isActive)) {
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
    NSArray<NSArray<TSValueModel *> *> *sections =
        [TSDeviceMenuBuilder sectionDataWithSnapshot:snapshot realtimeLogSupported:self.realtimeLogSupported];
    NSUInteger index = [sections[TSHomeSectionDevice] indexOfObjectPassingTest:
        ^BOOL(TSValueModel *model, NSUInteger row, BOOL *stop) {
            return model.kitType == eTSKitFileOTA;
        }];
    self.otaIndexPath = index == NSNotFound ? nil : [NSIndexPath indexPathForRow:index inSection:TSHomeSectionDevice];
    self.showsOTAStatus = [TSFileOTASession sharedInstance].hasMenuStatus;
    return sections;
}

// 历史日志已可用时入口立即启用，实时能力由日志页自行查询。
- (void)ts_queryRealtimeLogIfNeeded:(TSDeviceConnectionSnapshot *)snapshot {
    NSUInteger generation = snapshot.connectionGeneration;
    if (snapshot.isReady && [self.realtimeLogGeneration isEqualToNumber:@(generation)]) {
        return;
    }
    self.realtimeLogGeneration = nil;
    self.realtimeLogSupported = NO;
    if (!snapshot.isReady || [TSFileOTASession sharedInstance].isActive) {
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

// 会话通知由主线程发送，页面再次显示时会主动读取最新任务。
- (void)ts_handleOTASessionChanged:(NSNotification *)notification {
    if (self.view.window || self.navigationController.topViewController == self) {
        [self ts_refreshOTAMenu];
    }
}

// 展收时只替换升级行，连续进度直接更新可见单元格。
- (void)ts_refreshOTAMenu {
    if (!self.otaIndexPath) return;
    TSFileOTASession *session = [TSFileOTASession sharedInstance];
    if (self.showsOTAStatus != session.hasMenuStatus) {
        self.showsOTAStatus = session.hasMenuStatus;
        [UIView performWithoutAnimation:^{
            [self.sourceTableview reloadRowsAtIndexPaths:@[self.otaIndexPath]
                                        withRowAnimation:UITableViewRowAnimationNone];
        }];
    } else if (self.showsOTAStatus) {
        UITableViewCell *cell = [self.sourceTableview cellForRowAtIndexPath:self.otaIndexPath];
        if ([cell isKindOfClass:TSFileOTAMenuCell.class]) {
            [(TSFileOTAMenuCell *)cell updateWithSession:session];
        }
    }
}

// 活动任务与未读结果允许在暂时断连时查看，普通入口仍使用菜单能力判断。
- (BOOL)ts_showsOTAStatusAtIndexPath:(NSIndexPath *)indexPath {
    return self.showsOTAStatus && [self.otaIndexPath isEqual:indexPath];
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
    return [self ts_showsOTAStatusAtIndexPath:indexPath] ? kOTAMenuRowHeight : 60;
}

- (CGFloat)tableView:(UITableView *)tableView heightForHeaderInSection:(NSInteger)section {
    return 40;
}

- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    if ([self ts_showsOTAStatusAtIndexPath:indexPath]) {
        NSString *identifier = NSStringFromClass(TSFileOTAMenuCell.class);
        TSFileOTAMenuCell *taskCell = [tableView dequeueReusableCellWithIdentifier:identifier];
        if (!taskCell) {
            TSValueModel *item = self.currentSectionData[indexPath.section][indexPath.row];
            taskCell = [[TSFileOTAMenuCell alloc] initWithMenuItem:item reuseIdentifier:identifier];
        }
        [taskCell updateWithSession:[TSFileOTASession sharedInstance]];
        return taskCell;
    }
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
    if (!value.enabled && ![self ts_showsOTAStatusAtIndexPath:indexPath]) return;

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
    if (TSFileOTASession.sharedInstance.isActive) {
        [self showAlertWithMsg:TSLocalizedString(@"ota.unbind_blocked")];
        return;
    }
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
