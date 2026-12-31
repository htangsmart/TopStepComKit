//
//  TSAppDelegate.m
//  TopStepComKit
//
//  Created by rd@hetangsmart.com on 12/23/2024.
//  Copyright (c) 2024 rd@hetangsmart.com. All rights reserved.
//

#import "TSAppDelegate.h"

@import Network;
@import TopStepComKit;
@import TopStepAIKit;

#define TS_AI_HAS_ACTIVATION_INPUT __has_include(<TopStepAIKit/TSAIActivationConfiguration.h>)
#if TS_AI_HAS_ACTIVATION_INPUT
#import <TopStepAIKit/TSAIActivationConfiguration.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeBase.h>
#import <TopStepInterfaceKit/TSAudioResourceArbiter.h>
#endif

#import "TSMainTabBarController.h"
#import "TSDeviceScanVC.h"
#import "TSDeviceCoordinator.h"
#import "TSHRAlertCoordinator.h"
#import "TSAppLanguageManager.h"
#import "TSAIChatDeviceSessionCoordinator.h"
#import "TSAIAudioRecordSessionCoordinator.h"
#import "TSAIQADeviceSessionCoordinator.h"
#import "UIViewController+TSToast.h"
#import "TSAIProviderSelection.h"

// 开屏最短展示时长（秒），避免 SDK 初始化过快导致开屏一闪而过
static const NSTimeInterval kTSLaunchMinimumDisplayDuration = 1.0;
// 公网访问探测地址，用实际请求触发系统无线数据授权
static NSString * const kTSNetworkAccessProbeURLString = @"https://fitcloud.hetangsmart.com";
// 公网探测失败后的最大退避重试次数
static const NSUInteger kTSNetworkAccessProbeMaximumRetryCount = 4;
// 公网探测退避重试基础延迟，后续按 3、6、12、24 秒递增
static const NSTimeInterval kTSNetworkAccessProbeRetryBaseDelay = 3.0;
// AI 最终鉴权失败后的最大重试次数
static const NSUInteger kTSAIAuthenticationMaximumRetryCount = 3;
// AI 鉴权重试基础延迟，后续按 2、4、8 秒递增
static const NSTimeInterval kTSAIAuthenticationRetryBaseDelay = 2.0;
// AI 曾暂缓/重试、之后终于就绪时的全局提示文案
static NSString * const kTSAIReadyAfterRetryToastMessage = @"AI 服务已就绪，现在可以使用 AI 功能了";

@interface TSAppDelegate ()

// 应用主 TabBar 控制器
@property (nonatomic, strong) TSMainTabBarController *mainTabBarController;
// 初始启动的真实目标（主界面或扫描页），最短展示时长与其就绪后再切换
@property (nonatomic, strong) UIViewController *pendingInitialRoot;
// 开屏最短展示时长是否已到
@property (nonatomic, assign) BOOL minimumDisplayElapsed;
// 公网访问授权探测会话
@property (nonatomic, strong) NSURLSession *networkAccessProbeSession;
// 公网访问授权探测任务
@property (nonatomic, strong) NSURLSessionDataTask *networkAccessProbeTask;
// 公网访问授权探测是否已完成
@property (nonatomic, assign) BOOL hasCompletedNetworkAccessProbe;
// 公网访问当前是否可用
@property (nonatomic, assign) BOOL isPublicNetworkAccessAvailable;
// 是否应在公网访问就绪后启动 AI
@property (nonatomic, assign) BOOL shouldStartAIWhenNetworkReady;
// 公网探测失败后已安排的退避重试次数
@property (nonatomic, assign) NSUInteger networkAccessProbeRetryCount;
// 公网探测退避重试代次，用于作废挂起的重试任务
@property (nonatomic, assign) NSUInteger networkAccessProbeRetryGeneration;
// 是否已有公网探测退避重试等待执行
@property (nonatomic, assign) BOOL isNetworkAccessProbeRetryScheduled;
// AI 准备流程是否曾暂缓或重试过，就绪后需要全局 Toast 告知用户
@property (nonatomic, assign) BOOL shouldNotifyWhenAIReady;
// 激活与停用串行，切换期间只记录最新设备的准备请求
@property (nonatomic, assign) BOOL isChangingAIContext;
#if TS_AI_HAS_ACTIVATION_INPUT
// Demo 使用固定用户，同一次运行内切换服务时沿用账号代次。
@property (nonatomic, copy) NSUUID *aiAccountEpoch;
#endif
// AI 流程执行期间收到新的连接事件时，待当前步骤结束后重新处理
@property (nonatomic, assign) BOOL shouldPrepareAIWhenReady;
// 同一 Context 只发起一次并行鉴权，旧 Context 不阻塞新连接
@property (nonatomic, weak) TSAIContext *authenticatingAIContext;
// 当前激活 Context 对应的 AI 厂商
@property (nonatomic, assign) TSAIBudsVendorType activeAIVendor;
// 平台、Provider 和宿主配置版本独立，防止同设备复用旧方案。
@property (nonatomic, assign) TSAIProviderType activeAIProviderType;
@property (nonatomic, copy) NSString *activeAISelectionRevision;
@property (nonatomic, assign) NSUInteger activeAIConnectionGeneration;
// 成功激活时使用的设备桥，由当前设备和 AIKit 持有
@property (nonatomic, weak) id<TSAIBridgeInterface> activeAIBridge;
// 当前激活 Context 的唯一标识
@property (nonatomic, copy) NSString *activeAIContextIdentifier;
// 当前连接流程的 AI 鉴权代次，用于废弃旧设备的延迟任务
@property (nonatomic, assign) NSUInteger aiAuthenticationGeneration;
// 当前连接流程已安排的 AI 鉴权重试次数
@property (nonatomic, assign) NSUInteger aiAuthenticationRetryCount;
// 是否已有 AI 鉴权重试等待执行
@property (nonatomic, assign) BOOL isAIAuthenticationRetryScheduled;
// 最近一次 AI 鉴权请求对应的设备 MAC
@property (nonatomic, copy) NSString *aiAuthenticationRequestedMacAddress;
// 已完成最终 AI 鉴权的设备 MAC
@property (nonatomic, copy) NSString *authenticatedAIMacAddress;
// 最近已展示首页的设备会话代次
@property (nonatomic, assign) NSUInteger handledConnectionGeneration;
// 当前是否已有 BLE 连接，设备桥和服务配置需等会话就绪后再使用
@property (nonatomic, assign) BOOL hasConnectedAIDevice;
// 网络路径监听，网络恢复后重新探测公网并续做 AI 鉴权
@property (nonatomic, strong) nw_path_monitor_t networkPathMonitor;
// 最近一次网络路径是否可用
@property (nonatomic, assign) BOOL isNetworkPathSatisfied;

@end

@implementation TSAppDelegate

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    // Demo 实现宿主日志回调时，在设备初始化前注册。
    if ([self respondsToSelector:@selector(didReceiveLogMessage:level:category:timestamp:)]) {
        [TopStepComKit sharedInstance].logDelegate = (id<TSLogDelegate>)self;
    }
    [TSAppLanguageManager applyStoredLanguageIfNeeded];
    [[TSHRAlertCoordinator sharedInstance] start];
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(handleDeviceSnapshotChanged:)
                                                 name:TSDeviceConnectionSnapshotDidChangeNotification
                                               object:[TSDeviceCoordinator sharedInstance]];
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(handleDeviceBindingCleared:)
                                                 name:TSDeviceBindingDidClearNotification
                                               object:nil];
    // 工程使用 Scene，AppDelegate 的 applicationDidBecomeActive: 不会回调，改用通知
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(handleApplicationDidBecomeActive:)
                                                 name:UIApplicationDidBecomeActiveNotification
                                               object:nil];
    [self ts_startNetworkPathMonitor];
#if TS_BUDS_AI_INTEGRATION_AVAILABLE
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(handleAIProviderSelectionChanged:)
        name:TSAIProviderSelectionDidChangeNotification object:nil];
#endif
    [[TSDeviceCoordinator sharedInstance] start];
    return YES;
}

- (UISceneConfiguration *)application:(UIApplication *)application
configurationForConnectingSceneSession:(UISceneSession *)connectingSceneSession
                              options:(UISceneConnectionOptions *)options {
    return [[UISceneConfiguration alloc] initWithName:@"Default Configuration"
                                          sessionRole:connectingSceneSession.role];
}

/**
 * 配置场景窗口与初始根控制器
 */
- (void)configureInitialInterfaceWithWindow:(UIWindow *)window {
    self.window = window;
    self.window.backgroundColor = [UIColor whiteColor];
    self.mainTabBarController = [[TSMainTabBarController alloc] init];
    self.pendingInitialRoot = nil;
    self.minimumDisplayElapsed = NO;
    [self checkDeviceBindingStatus];
    [self.window makeKeyAndVisible];
    [self ts_requestPublicNetworkAccessIfNeeded];
}

/**
 * 用户进入 AI 功能但 AI 尚未就绪时，立即重走探测 / 激活 / 鉴权流程
 */
- (void)retryAIPreparationIfNeeded {
    TSLog(@"[TSAppDelegate] 用户进入 AI 功能，检查 AI 准备流程是否需要重试");
    // 用户已经因 AI 未就绪被挡过一次，就绪后要主动告知
    self.shouldNotifyWhenAIReady = YES;
    [self ts_resumeAIIfNeeded];
}

/**
 * 通过一次轻量公网请求触发系统无线数据授权
 */
- (void)ts_requestPublicNetworkAccessIfNeeded {
    if (self.networkAccessProbeTask || self.hasCompletedNetworkAccessProbe) {
        return;
    }

    NSURL *probeURL = [NSURL URLWithString:kTSNetworkAccessProbeURLString];
    NSURLSessionConfiguration *configuration = [NSURLSessionConfiguration ephemeralSessionConfiguration];
    configuration.timeoutIntervalForRequest = 10.0;
    configuration.timeoutIntervalForResource = 15.0;
    configuration.waitsForConnectivity = YES;
    self.networkAccessProbeSession = [NSURLSession sessionWithConfiguration:configuration];

    NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:probeURL];
    request.HTTPMethod = @"HEAD";
    __weak typeof(self) weakSelf = self;
    self.networkAccessProbeTask = [self.networkAccessProbeSession
        dataTaskWithRequest:request
        completionHandler:^(NSData *data, NSURLResponse *response, NSError *error) {
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) {
                return;
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                [strongSelf.networkAccessProbeSession finishTasksAndInvalidate];
                strongSelf.networkAccessProbeTask = nil;
                strongSelf.networkAccessProbeSession = nil;
                strongSelf.isPublicNetworkAccessAvailable = !error;
                if (error) {
                    // 失败不标记完成、不清 shouldStartAIWhenNetworkReady；
                    // AI 等待中则按退避策略自动重探，网络恢复/回前台/设备就绪/用户进入 AI 功能时也会重探
                    strongSelf.hasCompletedNetworkAccessProbe = NO;
                    TSLog(@"[TSAppDelegate] 公网访问授权探测失败: %@", error.localizedDescription);
                    if (strongSelf.shouldStartAIWhenNetworkReady) {
                        TSLog(@"[TSAppDelegate] AI 初始化暂缓：公网访问不可用，按退避策略重试探测");
                        strongSelf.shouldNotifyWhenAIReady = YES;
                        [strongSelf ts_scheduleNetworkAccessProbeRetry];
                    }
                    return;
                }
                [strongSelf ts_resetNetworkAccessProbeRetry];
                strongSelf.hasCompletedNetworkAccessProbe = YES;
                TSLog(@"[TSAppDelegate] 公网访问授权探测完成");
                if (strongSelf.shouldStartAIWhenNetworkReady) {
                    strongSelf.shouldStartAIWhenNetworkReady = NO;
                    [strongSelf ts_prepareAIForConnectedDevice];
                }
            });
        }];
    [self.networkAccessProbeTask resume];
}

/**
 * 公网探测失败后按递增延迟（3/6/12/24 秒）重新探测，超过上限则只等外部事件触发
 */
- (void)ts_scheduleNetworkAccessProbeRetry {
    if (self.isNetworkAccessProbeRetryScheduled) {
        return;
    }
    if (self.networkAccessProbeRetryCount >= kTSNetworkAccessProbeMaximumRetryCount) {
        TSLog(@"[TSAppDelegate] 公网探测已重试 %lu 次仍失败，等待网络恢复、App 回到前台或再次进入 AI 功能后重试",
              (unsigned long)kTSNetworkAccessProbeMaximumRetryCount);
        return;
    }

    self.networkAccessProbeRetryCount += 1;
    self.isNetworkAccessProbeRetryScheduled = YES;
    NSUInteger retryNumber = self.networkAccessProbeRetryCount;
    NSUInteger retryGeneration = self.networkAccessProbeRetryGeneration;
    NSTimeInterval delay = kTSNetworkAccessProbeRetryBaseDelay * (1UL << (retryNumber - 1));
    TSLog(@"[TSAppDelegate] 公网探测将在 %.0f 秒后进行第 %lu 次重试", delay, (unsigned long)retryNumber);

    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(delay * NSEC_PER_SEC)),
                   dispatch_get_main_queue(), ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.networkAccessProbeRetryGeneration != retryGeneration) return;
        strongSelf.isNetworkAccessProbeRetryScheduled = NO;
        if (strongSelf.hasCompletedNetworkAccessProbe || !strongSelf.shouldStartAIWhenNetworkReady) return;
        TSLog(@"[TSAppDelegate] 公网探测第 %lu 次重试开始", (unsigned long)retryNumber);
        [strongSelf ts_requestPublicNetworkAccessIfNeeded];
    });
}

/**
 * 重置公网探测退避状态并作废挂起的重试任务（探测成功或外部事件触发重探时调用）
 */
- (void)ts_resetNetworkAccessProbeRetry {
    self.networkAccessProbeRetryGeneration += 1;
    self.networkAccessProbeRetryCount = 0;
    self.isNetworkAccessProbeRetryScheduled = NO;
}

/**
 * AI 曾暂缓/重试、现在终于就绪：在全局 window 上 Toast 告知用户（首次一次性成功不提示）
 */
- (void)ts_notifyAIReadyAfterRetryIfNeeded {
    if (!self.shouldNotifyWhenAIReady) return;
    self.shouldNotifyWhenAIReady = NO;
    TSLog(@"[TSAppDelegate] AI 在暂缓/重试后已就绪，提示用户");
    [UIViewController ts_showGlobalToast:kTSAIReadyAfterRetryToastMessage];
}

/**
 * 检查设备绑定状态
 */
- (void)checkDeviceBindingStatus {
    // 检查 UserDefaults 中是否有历史绑定设备记录
    BOOL hasBoundDevice = [[TSDeviceCoordinator sharedInstance] hasBinding];
    
    // 始终先展示静态开屏，并保证最短展示时长，避免开屏一闪而过
    self.window.rootViewController = [self ts_makeLaunchSplashVC];
    [self ts_startMinimumDisplayTimer];
    
    if (hasBoundDevice) {
        // 有历史绑定设备：SDK 初始化是异步的，就绪后再切主界面
        [self ts_initSDKThenShowMain];
    } else {
        // 没有绑定过设备，目标为扫描页
        self.pendingInitialRoot = [self ts_makeScanNav];
        [self ts_deliverInitialRootIfReady];
    }
}

/**
 * 启动开屏最短展示计时，到点后尝试交付真实首屏
 */
- (void)ts_startMinimumDisplayTimer {
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(kTSLaunchMinimumDisplayDuration * NSEC_PER_SEC)),
                   dispatch_get_main_queue(), ^{
        weakSelf.minimumDisplayElapsed = YES;
        [weakSelf ts_deliverInitialRootIfReady];
    });
}

/**
 * 用上次保存的 SDK 类型初始化 SDK，成功后进主界面；失败则回退扫描页
 */
- (void)ts_initSDKThenShowMain {
    TSSDKType sdkType = [[TSDeviceCoordinator sharedInstance] preferredSDKType];
    if (sdkType == eTSSDKTypeUnknow) {
        self.pendingInitialRoot = [self ts_makeScanNav];
        [self ts_deliverInitialRootIfReady];
        return;
    }
    
    __weak typeof(self) weakSelf = self;
    [[TSDeviceCoordinator sharedInstance] initializeSDKType:sdkType completion:^(BOOL isSuccess, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            if (isSuccess) {
                [strongSelf ts_synchronizeSavedConnectionUserIdentifier];
                strongSelf.pendingInitialRoot = strongSelf.mainTabBarController;
                [strongSelf ts_deliverInitialRootIfReady];
            } else {
                TSLog(@"[TSAppDelegate] SDK 初始化失败(SDKType=%ld): %@，回退扫描页", (long)sdkType, error);
                strongSelf.pendingInitialRoot = [strongSelf ts_makeScanNav];
                [strongSelf ts_deliverInitialRootIfReady];
            }
        });
    }];
}

/**
 * 显示主界面（带 TabBar）
 */
- (void)showMainInterface {
    self.window.rootViewController = self.mainTabBarController;
}

/**
 * 显示设备扫描页（无 TabBar）
 */
- (void)showDeviceScanInterface {
    self.window.rootViewController = [self ts_makeScanNav];
}

/**
 * 构建扫描页导航控制器
 */
- (UINavigationController *)ts_makeScanNav {
    TSDeviceScanVC *scanVC = [[TSDeviceScanVC alloc] init];
    return [[UINavigationController alloc] initWithRootViewController:scanVC];
}

/**
 * 构建静态开屏（仅展示 launch_bg，与 LaunchScreen.storyboard 首帧一致）
 */
- (UIViewController *)ts_makeLaunchSplashVC {
    UIViewController *splashVC = [[UIViewController alloc] init];
    splashVC.view.backgroundColor = [UIColor whiteColor];
    
    UIImageView *backgroundImageView = [[UIImageView alloc] initWithFrame:splashVC.view.bounds];
    backgroundImageView.image = [UIImage imageNamed:@"launch_bg"];
    backgroundImageView.contentMode = UIViewContentModeScaleAspectFit;
    backgroundImageView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [splashVC.view addSubview:backgroundImageView];
    
    return splashVC;
}

/**
 * 最短展示时长与真实首屏均就绪后，交叉溶解切换（仅初始启动用一次）
 */
- (void)ts_deliverInitialRootIfReady {
    if (!self.minimumDisplayElapsed) return;
    if (!self.pendingInitialRoot) return;
    
    UIViewController *destination = self.pendingInitialRoot;
    self.pendingInitialRoot = nil;
    [self ts_transitionRootTo:destination];
}

/**
 * 交叉溶解切换 window 根控制器
 */
- (void)ts_transitionRootTo:(UIViewController *)destination {
    if (!destination) return;
    
    [UIView transitionWithView:self.window
                      duration:0.35
                       options:UIViewAnimationOptionTransitionCrossDissolve
                    animations:^{
        self.window.rootViewController = destination;
    }
                    completion:nil];
}

/**
 * 为当前设备开启新的 AI 准备流程
 */
- (void)ts_startAIForConnectedDevice {
    if (!self.hasCompletedNetworkAccessProbe) {
        self.shouldStartAIWhenNetworkReady = YES;
        TSLog(@"[TSAppDelegate] AI 初始化等待公网访问授权结果");
        // 新的设备就绪事件：重置退避计数后重新发起探测；探测进行中则直接复用
        [self ts_resetNetworkAccessProbeRetry];
        [self ts_requestPublicNetworkAccessIfNeeded];
        return;
    }

    [self ts_prepareAIForConnectedDevice];
}

/**
 * 从当前连接取得设备桥，按 Demo 的服务配置准备 AI Context
 */
- (void)ts_prepareAIForConnectedDevice {
    if (!self.hasConnectedAIDevice) return;
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    TSPeripheral *peripheral = snapshot.peripheral;
    if (!snapshot.isReady || !peripheral) {
        TSLog(@"[TSAppDelegate] AI 初始化跳过：当前没有已连接设备");
        return;
    }
    
    if (self.isChangingAIContext) {
        self.shouldPrepareAIWhenReady = YES;
        return;
    }
    id<TSAIBridgeInterface> aiBridge = [TopStepComKit sharedInstance].aiBridge;
    if (!aiBridge || aiBridge.state != TSDeviceAIBridgeStateReady) {
        TSLog(@"[TSAppDelegate] 当前连接尚无就绪的 AI 设备桥");
        return;
    }
    TSAIBudsVendorType vendor = [self ts_aiVendorForPeripheral:peripheral];
    TSAIContextConfiguration *configuration = nil;
    NSString *selectionRevision = nil;
#if TS_BUDS_AI_INTEGRATION_AVAILABLE
    if (snapshot.activeSDKType == eTSSDKTypeBuds) {
        TSAIProviderSelection *selection = [TSAIProviderSelection currentSelection];
        if (selection == nil) {
                TSLog(@"[TSAppDelegate] Buds AI 暂未激活，请核对设备上报的方案（%ld）和当前项目的凭证",
                      (long)peripheral.capability.aiAbility.preferredAIVendor);
            return;
        }
#if TS_AI_HAS_ACTIVATION_INPUT
        configuration = [TSAIContextConfiguration configurationWithPlatformIdentifier:aiBridge.platformIdentifier
                                                                          providerType:selection.providerType
                                                                 providerConfiguration:selection.providerConfiguration];
#else
        configuration = [selection contextConfiguration];
#endif
        selectionRevision = selection.revisionIdentifier;
        vendor = configuration.providerType == TSAIProviderTypeAIBuds
            ? [(TSAIBudsConfiguration *)configuration.providerConfiguration preferredVendor] : TSAIBudsVendorTypeNone;
    }
#endif
    if (configuration == nil && vendor == TSAIBudsVendorTypeNone) {
        TSLog(@"[TSAppDelegate] AI 初始化跳过：设备未上报有效 AI 方案");
        return;
    }
    if (configuration == nil) {
        TSAIDeviceServiceVendor serviceVendor = vendor == TSAIBudsVendorTypeStarBurst
            ? TSAIDeviceServiceVendorStarBurst : TSAIDeviceServiceVendorMltCloud;
        configuration = [[TSAIProviderRegistry sharedRegistry] configurationForPlatformIdentifier:aiBridge.platformIdentifier
                                                                                    serviceVendor:serviceVendor];
        if (!configuration) {
            TSLog(@"[TSAppDelegate] 当前集成未提供设备选择的 AI 服务");
            return;
        }
    }
    
    TSAIContext *activeContext = [TSAIKit sharedInstance].activeContext;
    BOOL isExpectedContext = activeContext.state == TSAIContextStateActive &&
    self.activeAIBridge == aiBridge &&
    [activeContext.contextIdentifier isEqualToString:self.activeAIContextIdentifier] &&
    self.activeAIVendor == vendor && self.activeAIProviderType == configuration.providerType &&
    self.activeAIConnectionGeneration == snapshot.connectionGeneration &&
    (self.activeAISelectionRevision == selectionRevision || [self.activeAISelectionRevision isEqual:selectionRevision]) &&
    (self.activeAIProviderType == TSAIProviderTypeAIBuds ||
        (activeContext.authorizationState != TSAIAuthorizationStateFailed &&
         activeContext.authorizationState != TSAIAuthorizationStateDisconnected));
    if (isExpectedContext) {
        [[TSAIAudioRecordSessionCoordinator sharedInstance]
         bindActiveContext:activeContext];
        NSString *connectedMac = [self ts_connectedMacForPeripheral:peripheral context:activeContext];
        BOOL isAuthenticatedDevice = activeContext.authorizationState == TSAIAuthorizationStateAuthenticated &&
        [connectedMac isEqualToString:self.authenticatedAIMacAddress];
        if (isAuthenticatedDevice) {
            [[TSAIChatDeviceSessionCoordinator sharedInstance]
             bindAuthenticatedContext:activeContext];
            [[TSAIQADeviceSessionCoordinator sharedInstance]
             bindAuthenticatedContext:activeContext];
            TSLog(@"[TSAppDelegate] AI 已完成最终鉴权，无需重复请求");
            return;
        }
        [self ts_authenticatePeripheral:peripheral withContext:activeContext];
        return;
    }
    [self ts_activateAIContextForPeripheral:peripheral
                             configuration:configuration
                                  aiBridge:aiBridge
                         selectionRevision:selectionRevision];
}

// 回调只对发起请求时的那一次连接及其设备桥有效。
- (BOOL)ts_isCurrentAIBridge:(id<TSAIBridgeInterface>)aiBridge connectionGeneration:(NSUInteger)generation {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    return aiBridge && snapshot.isReady && snapshot.connectionGeneration == generation &&
        aiBridge.state == TSDeviceAIBridgeStateReady && [TopStepComKit sharedInstance].aiBridge == aiBridge;
}

// 保存新配置后，旧配置的激活和鉴权回调不能更新当前状态。
- (BOOL)ts_isCurrentAISelectionRevision:(NSString *)selectionRevision {
#if TS_BUDS_AI_INTEGRATION_AVAILABLE
    if (TSDeviceCoordinator.sharedInstance.snapshot.activeSDKType == eTSSDKTypeBuds) {
        return [selectionRevision isEqualToString:TSAIProviderSelection.currentSelection.revisionIdentifier];
    }
#endif
    return YES;
}

#if TS_AI_HAS_ACTIVATION_INPUT
// 按实际选中的服务绑定设备鉴权通道，不能用设备推荐值替代用户选择。
- (NSString *)ts_serviceIdentifierForProvider:(TSAIProviderType)provider vendor:(TSAIBudsVendorType)vendor {
    switch (provider) {
        case TSAIProviderTypeAIBuds:
            if (vendor == TSAIBudsVendorTypeStarBurst) { return @"starburst"; }
            if (vendor == TSAIBudsVendorTypeMltCloud) { return @"mltcloud"; }
            return nil;
        case TSAIProviderTypeAIWoQi:
            return @"watchfun";
        case TSAIProviderTypeAIYanJie:
            return @"xksmart";
        default:
            return nil;
    }
}
#endif

// 按当前设备路由激活 AI Context，成功后立即鉴权。
- (void)ts_activateAIContextForPeripheral:(TSPeripheral *)peripheral
                            configuration:(TSAIContextConfiguration *)contextConfiguration
                                 aiBridge:(id<TSAIBridgeInterface>)aiBridge
                        selectionRevision:(NSString *)selectionRevision {
    NSUInteger connectionGeneration = [TSDeviceCoordinator sharedInstance].snapshot.connectionGeneration;
    TSAIBudsVendorType vendor = contextConfiguration.providerType == TSAIProviderTypeAIBuds
        ? [(TSAIBudsConfiguration *)contextConfiguration.providerConfiguration preferredVendor] : TSAIBudsVendorTypeNone;
    __weak typeof(self) weakSelf = self;
    void (^finishActivation)(TSAIContext *, NSError *) = ^(TSAIContext *activatedContext, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf) return;
            strongSelf.isChangingAIContext = NO;
            if (![strongSelf ts_isCurrentAIBridge:aiBridge connectionGeneration:connectionGeneration] ||
                ![strongSelf ts_isCurrentAISelectionRevision:selectionRevision]) {
                strongSelf.shouldPrepareAIWhenReady = [TSDeviceCoordinator sharedInstance].snapshot.isReady;
                [strongSelf ts_deactivateDeviceAIContext];
                return;
            }
            if (!activatedContext || error) {
                TSLogError(@"[TSAppDelegate] AI Context 激活失败: %@", error.localizedDescription ?: @"激活结果已失效");
                [strongSelf ts_preparePendingDeviceAI];
                return;
            }
            
            TSAIContext *activeContext = [TSAIKit sharedInstance].activeContext;
            if (activeContext != activatedContext || activeContext.state != TSAIContextStateActive) {
                TSLog(@"[TSAppDelegate] AI Context 激活后状态不可用");
                [strongSelf ts_preparePendingDeviceAI];
                return;
            }
            strongSelf.activeAIBridge = aiBridge;
            strongSelf.activeAIContextIdentifier = activeContext.contextIdentifier;
            strongSelf.activeAIVendor = vendor;
            strongSelf.activeAIProviderType = contextConfiguration.providerType;
            strongSelf.activeAISelectionRevision = selectionRevision;
            strongSelf.activeAIConnectionGeneration = connectionGeneration;
            [strongSelf ts_registerAuthorizationStateObserverForContext:activeContext];
            TSLog(@"[TSAppDelegate] AI Context 激活成功");
            if (!strongSelf.hasConnectedAIDevice) return;
            [[TSAIAudioRecordSessionCoordinator sharedInstance] bindActiveContext:activeContext];
            if (strongSelf.shouldPrepareAIWhenReady) {
                [strongSelf ts_preparePendingDeviceAI];
            } else {
                [strongSelf ts_authenticatePeripheral:peripheral withContext:activeContext];
            }
        });
    };

#if TS_AI_HAS_ACTIVATION_INPUT
    NSString *serviceID = [self ts_serviceIdentifierForProvider:contextConfiguration.providerType vendor:vendor];
    if (!serviceID || ![aiBridge isKindOfClass:TSDeviceAIBridgeBase.class]) {
        TSLogError(@"[TSAppDelegate] 当前服务或设备桥不支持 AI 激活");
        return;
    }
    TSDeviceAIBridgeBase *bridge = (TSDeviceAIBridgeBase *)aiBridge;
    if (!self.aiAccountEpoch) { self.aiAccountEpoch = NSUUID.UUID; }
    TSAIActivationConfiguration *activation = [[TSAIActivationConfiguration alloc]
        initWithContextConfiguration:contextConfiguration
                        accountEpoch:self.aiAccountEpoch
                       providerEpoch:NSUUID.UUID
                           serviceID:serviceID
                     authorizationID:nil
                        audioArbiter:TSAudioResourceArbiter.sharedArbiter];
    if (!activation) {
        TSLogError(@"[TSAppDelegate] AI 激活配置无效");
        return;
    }
    self.isChangingAIContext = YES;
    [bridge snapshotForConnection:bridge.connectionID completion:^(id<TSDeviceAICapabilitySnapshot> snapshot, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!snapshot || error ||
                ![weakSelf ts_isCurrentAIBridge:bridge connectionGeneration:connectionGeneration] ||
                ![weakSelf ts_isCurrentAISelectionRevision:selectionRevision]) {
                finishActivation(nil, error);
                return;
            }
            [bridge bindAccountEpoch:activation.accountEpoch];
            [TSAIKit.sharedInstance activateContextWithConfiguration:activation aiBridge:bridge snapshot:snapshot
                completion:^(id<TSAIActivatedService> service, NSError *failure) {
                    TSAIContext *context = TSAIKit.sharedInstance.activeContext;
                    finishActivation([context.contextID isEqual:service.contextID] ? context : nil, failure);
                }];
        });
    }];
#else
    self.isChangingAIContext = YES;
    [TSAIKit.sharedInstance activateContextWithConfiguration:contextConfiguration aiBridge:aiBridge
        completion:^(BOOL success, NSError *error) {
            finishActivation(success ? TSAIKit.sharedInstance.activeContext : nil, error);
        }];
#endif
}

// 消费切换期间累积的请求，重新读取当前设备的桥和服务配置。
- (void)ts_preparePendingDeviceAI {
    if (self.shouldPrepareAIWhenReady) {
        self.shouldPrepareAIWhenReady = NO;
        [self ts_prepareAIForConnectedDevice];
    }
}

// 交给 AIKit 释放旧设备的代理，释放完成后才准备下一台设备。
- (void)ts_deactivateDeviceAIContext {
    if (self.isChangingAIContext) { return; }
    self.activeAIBridge = nil;
    self.activeAIContextIdentifier = nil;
    self.authenticatingAIContext = nil;
    TSAIKit *aiKit = [TSAIKit sharedInstance];
    if (!aiKit.activeContext) {
        [self ts_preparePendingDeviceAI];
        return;
    }
    self.isChangingAIContext = YES;
    [aiKit deactivateActiveContextWithCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            self.isChangingAIContext = NO;
            if (!success) {
                TSLogError(@"[TSAppDelegate] 停用旧设备的 AI Context 失败: %@", error.localizedDescription);
            }
            [self ts_preparePendingDeviceAI];
        });
    }];
}

/**
 * 监听 AI Context 的最终鉴权状态
 */
- (void)ts_registerAuthorizationStateObserverForContext:(TSAIContext *)context {
    NSString *contextIdentifier = context.contextIdentifier;
    NSString *selectionRevision = self.activeAISelectionRevision;
    NSUInteger connectionGeneration = self.activeAIConnectionGeneration;
    __weak typeof(self) weakSelf = self;
    __weak TSAIContext *weakContext = context;
    [context registerAuthorizationStateDidChange:^(TSAIAuthorizationState state) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            TSAIContext *observedContext = weakContext;
            TSAIContext *currentContext = [TSAIKit sharedInstance].activeContext;
            if (!strongSelf || !observedContext ||
                ![strongSelf ts_isCurrentAIBridge:strongSelf.activeAIBridge connectionGeneration:connectionGeneration] ||
                ![currentContext.contextIdentifier isEqualToString:contextIdentifier] ||
                ![strongSelf ts_isCurrentAISelectionRevision:selectionRevision]) {
                return;
            }
            [strongSelf ts_handleAuthorizationState:state context:observedContext];
        });
    }];
}

/**
 * 处理 AI Context 的最终鉴权状态
 */
- (void)ts_handleAuthorizationState:(TSAIAuthorizationState)state context:(TSAIContext *)context {
    if (!self.hasConnectedAIDevice || self.aiAuthenticationRequestedMacAddress == nil ||
        state != context.authorizationState) return;
    switch (state) {
        case TSAIAuthorizationStateAuthenticated:
            self.authenticatedAIMacAddress = self.aiAuthenticationRequestedMacAddress;
            self.aiAuthenticationRetryCount = 0;
            self.isAIAuthenticationRetryScheduled = NO;
            self.aiAuthenticationGeneration += 1;
            [[TSAIChatDeviceSessionCoordinator sharedInstance]
             bindAuthenticatedContext:context];
            [[TSAIAudioRecordSessionCoordinator sharedInstance]
             bindActiveContext:context];
            [[TSAIQADeviceSessionCoordinator sharedInstance]
             bindAuthenticatedContext:context];
            TSLog(@"[TSAppDelegate] AI 最终鉴权成功");
            [self ts_notifyAIReadyAfterRetryIfNeeded];
            break;
        case TSAIAuthorizationStateAuthenticating:
            TSLog(@"[TSAppDelegate] AI 正在鉴权");
            break;
        case TSAIAuthorizationStateFailed:
            [[TSAIChatDeviceSessionCoordinator sharedInstance] unbindContext:context];
            [[TSAIQADeviceSessionCoordinator sharedInstance] unbindContext:context];
            TSLog(@"[TSAppDelegate] AI 最终鉴权失败，准备重试");
            [self ts_scheduleAIAuthenticationRetryForContext:context];
            break;
        case TSAIAuthorizationStateDisconnected:
            [[TSAIChatDeviceSessionCoordinator sharedInstance] unbindContext:context];
            [[TSAIQADeviceSessionCoordinator sharedInstance] unbindContext:context];
            TSLog(@"[TSAppDelegate] AI 鉴权连接已断开，准备重试");
            [self ts_scheduleAIAuthenticationRetryForContext:context];
            break;
        case TSAIAuthorizationStateUnknown:
            TSLog(@"[TSAppDelegate] AI 鉴权状态未知");
            break;
    }
}

/**
 * 按递增延迟重试 AI 鉴权，等待网络恢复
 */
- (void)ts_scheduleAIAuthenticationRetryForContext:(TSAIContext *)context {
    if (self.aiAuthenticationRequestedMacAddress.length == 0 ||
        self.isAIAuthenticationRetryScheduled) {
        return;
    }
    if (self.aiAuthenticationRetryCount >= kTSAIAuthenticationMaximumRetryCount) {
        TSLog(@"[TSAppDelegate] AI 鉴权已重试 %lu 次仍失败，等待网络恢复或 App 回到前台后自动重试",
              (unsigned long)kTSAIAuthenticationMaximumRetryCount);
        return;
    }
    
    self.aiAuthenticationRetryCount += 1;
    self.isAIAuthenticationRetryScheduled = YES;
    self.shouldNotifyWhenAIReady = YES;
    NSUInteger retryNumber = self.aiAuthenticationRetryCount;
    NSUInteger authenticationGeneration = self.aiAuthenticationGeneration;
    NSString *contextIdentifier = context.contextIdentifier;
    NSTimeInterval delay = kTSAIAuthenticationRetryBaseDelay * (1UL << (retryNumber - 1));
    TSLog(@"[TSAppDelegate] AI 鉴权将在 %.0f 秒后进行第 %lu 次重试",
          delay, (unsigned long)retryNumber);
    
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(delay * NSEC_PER_SEC)),
                   dispatch_get_main_queue(), ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.aiAuthenticationGeneration != authenticationGeneration) return;
        strongSelf.isAIAuthenticationRetryScheduled = NO;
        
        TSAIContext *currentContext = [TSAIKit sharedInstance].activeContext;
        TSPeripheral *currentPeripheral = [TSDeviceCoordinator sharedInstance].snapshot.peripheral;
        NSString *currentMac = [strongSelf ts_connectedMacForPeripheral:currentPeripheral context:currentContext];
        BOOL isCurrentDevice = currentPeripheral &&
        [currentMac isEqualToString:strongSelf.aiAuthenticationRequestedMacAddress];
        BOOL isCurrentContext = [currentContext.contextIdentifier isEqualToString:contextIdentifier];
        if (!isCurrentDevice || !isCurrentContext ||
            currentContext.authorizationState == TSAIAuthorizationStateAuthenticated) {
            return;
        }
        [strongSelf ts_authenticatePeripheral:currentPeripheral withContext:currentContext];
    });
}

/**
 * 使用当前连接设备信息向激活的 AI Context 发起鉴权
 */
- (void)ts_authenticatePeripheral:(TSPeripheral *)peripheral withContext:(TSAIContext *)context {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    NSString *selectionRevision = self.activeAISelectionRevision;
    if ([TSAIKit sharedInstance].activeContext != context ||
        ![self ts_isCurrentAIBridge:self.activeAIBridge connectionGeneration:self.activeAIConnectionGeneration] ||
        ![self ts_isCurrentAISelectionRevision:selectionRevision]) {
        return;
    }
    if (self.authenticatingAIContext == context) {
        self.shouldPrepareAIWhenReady = YES;
        return;
    }
    
    TSPeripheral *connectedPeripheral = snapshot.peripheral;
    NSString *requestedMac = [self ts_normalizedMacAddress:peripheral.systemInfo.mac];
    if (!connectedPeripheral || (requestedMac.length > 0 &&
        ![requestedMac isEqualToString:[self ts_normalizedMacAddress:connectedPeripheral.systemInfo.mac]])) {
        TSLog(@"[TSAppDelegate] AI 鉴权跳过：连接设备已经变化");
        return;
    }
    TSAIDeviceAuthenticationInfo *deviceInfo =
        [self ts_authenticationInfoForPeripheral:connectedPeripheral context:context];
    NSString *connectedMac = [self ts_normalizedMacAddress:deviceInfo.MACAddress];
    if (connectedMac.length == 0) {
        TSLog(@"[TSAppDelegate] AI 鉴权暂停：当前设备的真实产品身份尚不可用");
        return;
    }

    NSString *contextIdentifier = context.contextIdentifier;
    NSUInteger connectionGeneration = snapshot.connectionGeneration;
    NSUInteger authenticationGeneration = self.aiAuthenticationGeneration;
    self.aiAuthenticationRequestedMacAddress = connectedMac;
    self.authenticatingAIContext = context;
    
    __weak typeof(self) weakSelf = self;
    [context authenticateDeviceWithInfo:deviceInfo completion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || strongSelf.authenticatingAIContext != context) return;
            strongSelf.authenticatingAIContext = nil;
            
            TSAIContext *currentContext = [TSAIKit sharedInstance].activeContext;
            TSDeviceConnectionSnapshot *currentSnapshot = [TSDeviceCoordinator sharedInstance].snapshot;
            TSPeripheral *currentPeripheral = currentSnapshot.peripheral;
            NSString *currentMac = [strongSelf ts_connectedMacForPeripheral:currentPeripheral context:currentContext];
            BOOL isCurrentRequest = strongSelf.hasConnectedAIDevice &&
                strongSelf.aiAuthenticationGeneration == authenticationGeneration &&
                [strongSelf ts_isCurrentAIBridge:strongSelf.activeAIBridge connectionGeneration:connectionGeneration] &&
                [currentContext.contextIdentifier isEqualToString:contextIdentifier] &&
                [strongSelf ts_isCurrentAISelectionRevision:selectionRevision] &&
                [connectedMac isEqualToString:currentMac];
            if (isCurrentRequest) {
                if (!success) {
                    TSLog(@"[TSAppDelegate] AI 鉴权请求失败: %@", error.localizedDescription);
                    [strongSelf ts_scheduleAIAuthenticationRetryForContext:currentContext];
                } else if (currentContext.authorizationState == TSAIAuthorizationStateAuthenticated) {
                    // 复用有效授权时，SDK 可能不会再次通知状态变化。
                    [strongSelf ts_handleAuthorizationState:TSAIAuthorizationStateAuthenticated context:currentContext];
                } else {
                    TSLog(@"[TSAppDelegate] AI 鉴权请求已受理，等待最终鉴权状态");
                }
            } else {
                TSLog(@"[TSAppDelegate] 忽略已处理或已失效的 AI 鉴权回调");
            }
            
            [strongSelf ts_preparePendingDeviceAI];
        });
    }];
}

/**
 * 启动网络路径监听，网络由不可用恢复为可用时重新探测公网并续做 AI 鉴权
 */
- (void)ts_startNetworkPathMonitor {
    if (self.networkPathMonitor) return;
    
    nw_path_monitor_t monitor = nw_path_monitor_create();
    nw_path_monitor_set_queue(monitor, dispatch_get_main_queue());
    __weak typeof(self) weakSelf = self;
    nw_path_monitor_set_update_handler(monitor, ^(nw_path_t path) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf) return;
        BOOL isSatisfied = nw_path_get_status(path) == nw_path_status_satisfied;
        BOOL didBecomeReachable = isSatisfied && !strongSelf.isNetworkPathSatisfied;
        strongSelf.isNetworkPathSatisfied = isSatisfied;
        if (didBecomeReachable) {
            TSLog(@"[TSAppDelegate] 网络已恢复可用，检查 AI 鉴权状态");
            [strongSelf ts_resumeAIIfNeeded];
        }
    });
    nw_path_monitor_start(monitor);
    self.networkPathMonitor = monitor;
}

/**
 * 网络恢复或 App 回到前台时，继续已连接设备的 AI 准备流程
 */
- (void)ts_resumeAIIfNeeded {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    TSPeripheral *peripheral = snapshot.peripheral;
    if (!self.hasConnectedAIDevice || !snapshot.isReady || !peripheral ||
        self.isChangingAIContext || self.authenticatingAIContext) return;
    
    TSAIContext *activeContext = [TSAIKit sharedInstance].activeContext;
    NSString *connectedMac = [self ts_connectedMacForPeripheral:peripheral context:activeContext];
    BOOL isAuthenticated = activeContext.state == TSAIContextStateActive &&
    [self ts_isCurrentAIBridge:self.activeAIBridge connectionGeneration:self.activeAIConnectionGeneration] &&
    activeContext.authorizationState == TSAIAuthorizationStateAuthenticated &&
    [connectedMac isEqualToString:self.authenticatedAIMacAddress];
    if (isAuthenticated) return;
    
    if (!self.hasCompletedNetworkAccessProbe) {
        // 探测尚未成功：外部事件触发，重置退避计数后立即重探，成功后自动启动 AI
        self.shouldStartAIWhenNetworkReady = YES;
        [self ts_resetNetworkAccessProbeRetry];
        [self ts_requestPublicNetworkAccessIfNeeded];
        return;
    }
    
    // 探测已成功：作废挂起的退避重试，重置计数后立即重新鉴权
    self.aiAuthenticationGeneration += 1;
    self.aiAuthenticationRetryCount = 0;
    self.isAIAuthenticationRetryScheduled = NO;
    TSLog(@"[TSAppDelegate] 重新发起 AI 鉴权");
    [self ts_prepareAIForConnectedDevice];
}

/** App 回到前台时检查 AI 鉴权是否需要续做 */
- (void)handleApplicationDidBecomeActive:(NSNotification *)notification {
    [self ts_resumeAIIfNeeded];
}

/**
 * 将设备上报的首选 AI 厂商转换为 AIBuds Context 厂商，未知方案不使用兜底
 */
- (TSAIBudsVendorType)ts_aiVendorForPeripheral:(TSPeripheral *)peripheral {
    switch (peripheral.capability.aiAbility.preferredAIVendor) {
        case TSAIVendorStarBurst:
            return TSAIBudsVendorTypeStarBurst;
        case TSAIVendorMltCloud:
            return TSAIBudsVendorTypeMltCloud;
        default:
            return TSAIBudsVendorTypeNone;
    }
}

/**
 * 从当前设备的连接记录恢复蓝牙与 AI 共用的用户标识
 */
- (void)ts_synchronizeSavedConnectionUserIdentifier {
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    NSString *savedUserIdentifier = [defaults objectForKey:@"kUserId"];
    if (![savedUserIdentifier isEqualToString:TSDemoDefaultUserIdentifier]) {
        [defaults setObject:TSDemoDefaultUserIdentifier forKey:@"kUserId"];
        [defaults synchronize];
        TSLog(@"[TSAppDelegate] 已同步蓝牙连接与 AI 鉴权的用户标识");
    }
}

/**
 * 归一化 MAC 地址，供连接身份校验
 */
- (NSString *)ts_normalizedMacAddress:(NSString *)macAddress {
    NSString *normalizedMac = [macAddress stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    normalizedMac = [normalizedMac stringByReplacingOccurrencesOfString:@":" withString:@""];
    normalizedMac = [normalizedMac stringByReplacingOccurrencesOfString:@"-" withString:@""];
    normalizedMac = [normalizedMac stringByReplacingOccurrencesOfString:@" " withString:@""];
    return normalizedMac.uppercaseString;
}

// 重试和异步回调与本轮鉴权使用同一来源的 MAC。
- (NSString *)ts_connectedMacForPeripheral:(TSPeripheral *)peripheral context:(TSAIContext *)context {
    if (!peripheral) { return nil; }
    NSString *macAddress = [context.platformIdentifier isEqualToString:TSAIPlatformIdentifierBuds]
        ? context.deviceIdentity.MACAddress : peripheral.systemInfo.mac;
    return [self ts_normalizedMacAddress:macAddress];
}

/**
 * 使用当前外设和桥接身份构建统一鉴权模型
 */
- (TSAIDeviceAuthenticationInfo * _Nullable)ts_authenticationInfoForPeripheral:(TSPeripheral *)peripheral
                                                                      context:(TSAIContext *)context {
    NSString *macAddress = peripheral.systemInfo.mac;
    TSAIDeviceProductKind productKind = TSAIDeviceProductKindWatch;
    if ([context.platformIdentifier isEqualToString:TSAIPlatformIdentifierBuds]) {
        TSAIDeviceIdentitySnapshot *identity = context.deviceIdentity;
        if (identity == nil || identity.MACAddress.length == 0) { return nil; }
        macAddress = identity.MACAddress;
        productKind = identity.productKind;
    }
    if (macAddress.length == 0) {
        return nil;
    }
    NSString *deviceName = peripheral.systemInfo.bleName;
    if (deviceName.length == 0) {
        deviceName = peripheral.systemInfo.peripheral.name;
    }
    if (deviceName.length == 0) {
        deviceName = peripheral.projectInfo.model;
    }
    if (deviceName.length == 0) {
        deviceName = macAddress;
    }
    if (deviceName.length == 0) {
        deviceName = @"TopStep Device";
    }
    return [[TSAIDeviceAuthenticationInfo alloc] initWithProductKind:productKind
                                                               name:deviceName
                                                      bluetoothName:peripheral.systemInfo.bleName
                                                         MACAddress:macAddress
                                                              model:peripheral.projectInfo.model
                                                      projectNumber:peripheral.projectInfo.projectId
                                                    firmwareVersion:peripheral.projectInfo.firmVersion
                                                             userID:TSDemoDefaultUserIdentifier];
}

/** 设备断开或更换服务配置时，取消原来的鉴权重试并解除会话绑定。 */
- (void)ts_resetDeviceAIAuthentication {
    self.shouldStartAIWhenNetworkReady = NO;
    self.shouldPrepareAIWhenReady = NO;
    self.aiAuthenticationGeneration += 1;
    self.aiAuthenticationRetryCount = 0;
    self.isAIAuthenticationRetryScheduled = NO;
    self.aiAuthenticationRequestedMacAddress = nil;
    self.authenticatedAIMacAddress = nil;
    self.authenticatingAIContext = nil;
    TSAIContext *activeContext = [TSAIKit sharedInstance].activeContext;
    [[TSAIChatDeviceSessionCoordinator sharedInstance] unbindContext:activeContext];
    [[TSAIQADeviceSessionCoordinator sharedInstance] unbindContext:activeContext];
    [[TSAIAudioRecordSessionCoordinator sharedInstance] unbindContext:activeContext];
}

#if TS_BUDS_AI_INTEGRATION_AVAILABLE
// 仅兼容当前连接的已保存配置会触发重新鉴权。
- (void)handleAIProviderSelectionChanged:(NSNotification *)notification {
    TSDeviceConnectionSnapshot *snapshot = TSDeviceCoordinator.sharedInstance.snapshot;
    if (snapshot.activeSDKType == eTSSDKTypeBuds && snapshot.isReady) {
        [self ts_resetDeviceAIAuthentication];
        [self ts_startAIForConnectedDevice];
    }
}
#endif

/** 处理统一设备连接快照 */
- (void)handleDeviceSnapshotChanged:(NSNotification *)notification {
    TSDeviceConnectionSnapshot *snapshot = notification.userInfo[TSDeviceConnectionSnapshotUserInfoKey];
    if (!snapshot) {
        return;
    }
    BOOL connected = snapshot.connectionState == eTSBleStateConnected && snapshot.peripheral != nil;
    if (connected && !self.hasConnectedAIDevice) {
        self.hasConnectedAIDevice = YES;
        // BLE 连接后可提前探测网络，设备桥和项目配置在会话就绪后才可用。
        if (!snapshot.isReady && !self.hasCompletedNetworkAccessProbe) {
            [self ts_startAIForConnectedDevice];
        }
    } else if (!connected && self.hasConnectedAIDevice) {
        self.hasConnectedAIDevice = NO;
        [self ts_resetDeviceAIAuthentication];
        [self ts_deactivateDeviceAIContext];
    }

    if (snapshot.isReady &&
        snapshot.connectionGeneration != self.handledConnectionGeneration) {
        self.handledConnectionGeneration = snapshot.connectionGeneration;
        [self ts_startAIForConnectedDevice];

        if (self.pendingInitialRoot || !self.minimumDisplayElapsed) {
            self.pendingInitialRoot = self.mainTabBarController;
            [self ts_deliverInitialRootIfReady];
        } else if (self.window.rootViewController != self.mainTabBarController) {
            [self showMainInterface];
        }
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.5 * NSEC_PER_SEC)),
                       dispatch_get_main_queue(), ^{
            [self triggerHomeRefresh];
        });
    }
}

/** 处理绑定记录清除 */
- (void)handleDeviceBindingCleared:(NSNotification *)notification {
    if (![TSDeviceCoordinator sharedInstance].snapshot.isReady) {
        self.handledConnectionGeneration = 0;
    }
    [self showDeviceScanInterface];
}

/**
 * 触发首页下拉刷新
 */
- (void)triggerHomeRefresh {
    if (![self.mainTabBarController.viewControllers.firstObject isKindOfClass:[UINavigationController class]]) return;
    
    UINavigationController *homeNav = (UINavigationController *)self.mainTabBarController.viewControllers.firstObject;
    UIViewController *homeVC = homeNav.topViewController;
    
    if (![homeVC respondsToSelector:@selector(ts_handleRefresh)]) return;
    
    // 显示刷新动画
    UIRefreshControl *refreshControl = [homeVC valueForKey:@"refreshControl"];
    if (refreshControl && refreshControl.superview && !refreshControl.isRefreshing) {
        [refreshControl beginRefreshing];
        UIScrollView *scrollView = (UIScrollView *)refreshControl.superview;
        CGPoint offset = scrollView.contentOffset;
        offset.y = -refreshControl.frame.size.height;
        [scrollView setContentOffset:offset animated:YES];
    }
    
    // 触发数据刷新
    [homeVC performSelector:@selector(ts_handleRefresh)];
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    if (self.networkPathMonitor) {
        nw_path_monitor_cancel(self.networkPathMonitor);
        self.networkPathMonitor = nil;
    }
}

- (void)applicationWillResignActive:(UIApplication *)application
{
    // Sent when the application is about to move from active to inactive state. This can occur for certain types of temporary interruptions (such as an incoming phone call or SMS message) or when the user quits the application and it begins the transition to the background state.
    // Use this method to pause ongoing tasks, disable timers, and throttle down OpenGL ES frame rates. Games should use this method to pause the game.
}

- (void)applicationDidEnterBackground:(UIApplication *)application
{
    // Use this method to release shared resources, save user data, invalidate timers, and store enough application state information to restore your application to its current state in case it is terminated later.
    // If your application supports background execution, this method is called instead of applicationWillTerminate: when the user quits.
}

- (void)applicationWillEnterForeground:(UIApplication *)application
{
    // Called as part of the transition from the background to the inactive state; here you can undo many of the changes made on entering the background.
}

- (void)applicationDidBecomeActive:(UIApplication *)application
{
    // Restart any tasks that were paused (or not yet started) while the application was inactive. If the application was previously in the background, optionally refresh the user interface.
}

- (void)applicationWillTerminate:(UIApplication *)application
{
    // Called when the application is about to terminate. Save data if appropriate. See also applicationDidEnterBackground:.
}

@end
