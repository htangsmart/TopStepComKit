#import "TSAIWatchFaceDemoCoordinator.h"

#import <UIKit/UIKit.h>

#import "TSAIWatchFaceVC.h"
#import "TSAIWatchFaceProbe.h"
#import "TSAppDelegate.h"
#import "TSDeviceBindingStore.h"
#import "TSDeviceCoordinator.h"
#import "TSMainTabBarController.h"
#import "TSPeripheralDialVC.h"

NSNotificationName const TSAIWatchFaceDemoDidChangeNotification = @"TSAIWatchFaceDemoDidChangeNotification";

// 维护当前绑定的表盘订阅、模板选项和待展示的提示。
@interface TSAIWatchFaceDemoCoordinator ()
// 当前绑定可用的表盘接口，普通断连时暂时停用。
@property (nonatomic, strong) id<TSPeripheralDialInterface> dial;
// 当前绑定的订阅凭据，普通断连后保留以供重连使用。
@property (nonatomic, strong) id<TSAIWatchFaceObservation> observation;
// 当前订阅对应的设备和用户绑定记录。
@property (nonatomic, strong) TSDeviceBindingRecord *binding;
// 绑定结束时递增，用于忽略旧订阅回调。
@property (nonatomic, assign) NSUInteger bindingGeneration;
// 同一绑定重连也不能沿用上一条连接的时间位置。
@property (nonatomic, assign) NSUInteger connectionGeneration;
// 模板回调随平台实例注册，断连重连不反复替换。
@property (nonatomic, weak) id<TSPeripheralDialInterface> templateDial;
// SDK 同时只允许一个制表任务，以下配置由主线程写入，模板回调加锁读取。
@property (nonatomic, copy) NSString *positionSessionID;
// 手表生成图必须匹配图片版本，手机独立安装没有图片版本。
@property (nonatomic, copy) NSString *positionImageID;
// 选择时的绑定设备。
@property (nonatomic, copy) NSString *positionDeviceMAC;
// 仅手机确认生效，手表直接安装固定使用顶部。
@property (nonatomic, assign) TSDialTimePosition submittedPosition;
// 只记当前快照，不持久化图片或任务标识。
@property (nonatomic, strong) TSAIWatchFaceSnapshot *snapshot;
// 当前无法使用 AI 表盘的原因。
@property (nonatomic, copy) NSString *unavailableMessage;
// 实时图被转场或其他弹窗遮挡时只记最新版本，不保留额外图片。
@property (nonatomic, copy) NSString *pendingImageID;
// 仅记录已由订阅处理或连接恢复的预览，主动查询不会消耗实时事件。
@property (nonatomic, copy) NSString *lastHandledImageID;
// 是否已安排下次检查预览或失败提示的展示条件。
@property (nonatomic, assign) BOOL retryScheduled;
// 仅追踪自动打开的透明预览，不接管用户手动进入的创作页。
@property (nonatomic, weak) UIViewController *automaticPreview;
// 自动预览页对应的图片标识。
@property (nonatomic, copy) NSString *automaticImageID;
// 自动预览所属的会话标识，用于避免误关其他会话的页面。
@property (nonatomic, copy) NSString *automaticSessionID;
// 最近处理过的失败会话标识，用于去重并避免重放重连摘要。
@property (nonatomic, copy) NSString *lastFailureSessionID;
// 等待界面空闲后提示的失败会话标识。
@property (nonatomic, copy) NSString *pendingFailureSessionID;
#if DEBUG
// 调试时记录连接和表盘状态的自检对象。
@property (nonatomic, strong) TSAIWatchFaceProbe *probe;
#endif
@end

@implementation TSAIWatchFaceDemoCoordinator

#pragma mark - 生命周期

// 自检必须在宿主开始自动回连之前读取原有绑定。
- (instancetype)init {
    self = [super init];
    if (self) {
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(applicationDidBecomeActive:)
            name:UIApplicationDidBecomeActiveNotification object:nil];
#if DEBUG
        _probe = [TSAIWatchFaceProbe launchProbe];
#endif
    }
    return self;
}

// 移除应用状态监听并注销表盘订阅。
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [_observation invalidate];
}

#pragma mark - 公开方法

// 连接状态由 TSDeviceCoordinator 唯一监听，本类不重复占用 BLE 回调。
- (void)updateConnection:(TSDeviceConnectionSnapshot *)connection {
    BOOL newConnection = self.connectionGeneration != connection.connectionGeneration;
    if (newConnection) {
        self.connectionGeneration = connection.connectionGeneration;
        [self clearSubmittedPosition];
    }
    // 沿用 SDK 初始化完成时的注册时机，先于自动重连和手表 AI 会话。
    if (connection.sdkState == TSDemoSDKStateReady && connection.activeSDKType == eTSSDKTypeTPB) {
        [self registerAIWatchFaceTemplateWithDial:TopStepComKit.sharedInstance.dial];
    } else {
        self.templateDial = nil;
    }
    TSDeviceBindingRecord *record = [TSDeviceBindingStore.new bindingRecord];
    if (self.binding && (self.binding.sdkType != record.sdkType ||
                         ![self.binding.macAddress isEqualToString:record.macAddress] ||
                         ![self.binding.userIdentifier isEqualToString:record.userIdentifier])) {
        [self endBinding];
    }
    BOOL ready = connection.isReady && record && record.sdkType == connection.activeSDKType &&
        [record.macAddress isEqualToString:connection.peripheral.systemInfo.mac];
    // 新订阅由首帧标记历史，避免把订阅后、查询前刚到的新图也算作首帧。
    BOOL restoring = self.observation && (newConnection || !self.dial);
    self.dial = ready ? TopStepComKit.sharedInstance.dial : nil;
#if DEBUG
    [self.probe recordConnection:connection dial:self.dial];
#endif
    if (!ready || ![self.dial respondsToSelector:@selector(observeAIWatchFace:invalidated:)] ||
        ![self.dial respondsToSelector:@selector(currentAIWatchFaceSnapshot)]) {
        [self clearSubmittedPosition];
        self.dial = nil;
        self.pendingImageID = nil;
        if (self.snapshot.state != TSAIWatchFaceStateFailed) self.snapshot = nil;
        self.unavailableMessage = ready ? @"当前设备不支持 AI 表盘" : @"等待手表连接";
        [self publish];
        [self dismissFinishedPreview];
        return;
    }
    self.binding = record;
    self.unavailableMessage = nil;
    if (!self.observation) [self subscribe];
    [self refreshRestoringConnection:restoring];
}

// 仅该项目验证过随包模板，其他项目保留 SDK 自动匹配。
- (NSString *)localTemplatePathForPeripheral:(TSPeripheral *)peripheral {
    if (![peripheral.projectInfo.projectId.uppercaseString isEqualToString:@"0000620C"]) return nil;
    NSString *path = [NSBundle.mainBundle pathForResource:@"dial_burn" ofType:@"zip"];
    return path.length && [NSFileManager.defaultManager isReadableFileAtPath:path] ? path : nil;
}

// 在等待期间记录手机选择，最终是否采用由制表时的实际确认来源决定。
- (BOOL)selectWatchPosition:(TSDialTimePosition)position forSnapshot:(TSAIWatchFaceSnapshot *)snapshot {
    id<TSPeripheralDialInterface> dial = self.dial;
    NSString *deviceMAC = self.binding.macAddress;
    if (!dial || dial != self.templateDial || !deviceMAC.length || position > eTSDialTimePositionRight ||
        ![self canSelectWatchPosition:snapshot] ||
        [snapshot.imageID isEqualToString:self.hiddenImageID]) return NO;

    // 把快照检查和方向写入放在同一临界区，防止后台模板回调读到一半的选择。
    @synchronized (self) {
        TSAIWatchFaceSnapshot *current = [dial currentAIWatchFaceSnapshot];
        if (![self canSelectWatchPosition:current] || ![snapshot.sessionID isEqualToString:current.sessionID] ||
            ![snapshot.imageID isEqualToString:current.imageID]) return NO;
        self.positionSessionID = current.sessionID;
        self.positionImageID = current.imageID;
        self.positionDeviceMAC = deviceMAC;
        self.submittedPosition = position;
    }
    return YES;
}

// 页面重进或预览恢复只读取同一手表图片的选择，不读取手机创作草稿。
- (TSDialTimePosition)watchPositionForSnapshot:(TSAIWatchFaceSnapshot *)snapshot {
    if (!self.dial || !snapshot.imageID.length || ![self retainsWatchPosition:snapshot]) {
        return eTSDialTimePositionTop;
    }
    return [self positionForDeviceMAC:self.binding.macAddress snapshot:snapshot];
}

// 只在 SDK 确认受理后绑定本次方向。并发提交被拒时不能覆盖原会话。
- (void)installLocalImage:(UIImage *)image
                 position:(TSDialTimePosition)position
               completion:(void (^)(NSString *, NSError *))completion {
    id<TSPeripheralDialInterface> dial = self.dial;
    NSString *deviceMAC = self.binding.macAddress;
    BOOL customPosition = position != eTSDialTimePositionTop;
    if (![dial respondsToSelector:@selector(installAIWatchFaceWithImage:options:completion:)] ||
        position > eTSDialTimePositionRight || (customPosition && (dial != self.templateDial || !deviceMAC.length))) {
        NSError *error = [NSError errorWithDomain:TSAIWatchFaceErrorDomain code:TSAIWatchFaceErrorUnavailable
            userInfo:@{NSLocalizedDescriptionKey: @"当前设备无法安装所选表盘"}];
        dispatch_async(dispatch_get_main_queue(), ^{ completion(nil, error); });
        return;
    }
    NSUInteger generation = self.bindingGeneration;
    NSUInteger connectionGeneration = self.connectionGeneration;
    __weak typeof(self) weakSelf = self;
    __weak id<TSPeripheralDialInterface> weakDial = dial;
    [dial installAIWatchFaceWithImage:image options:nil completion:^(NSString *sessionID, NSError *error) {
        __strong typeof(weakSelf) owner = weakSelf;
        if (customPosition && sessionID.length && !error && owner.bindingGeneration == generation &&
            owner.connectionGeneration == connectionGeneration &&
            owner.dial == weakDial && [owner.binding.macAddress isEqualToString:deviceMAC] &&
            [sessionID isEqualToString:[owner.dial currentAIWatchFaceSnapshot].sessionID]) {
            @synchronized (owner) {
                owner.positionSessionID = sessionID;
                owner.positionImageID = nil;
                owner.positionDeviceMAC = deviceMAC;
                owner.submittedPosition = position;
            }
        }
        completion(sessionID, error);
    }];
}

// 主动读取只恢复界面，不按实时的新图重复展示。
- (void)refresh {
    [self refreshRestoringConnection:NO];
}

// 用户已在手机处理过该图，手动重新查看也不需要迟到的实时通知再次弹出。
- (void)setHiddenImageID:(NSString *)hiddenImageID {
    _hiddenImageID = [hiddenImageID copy];
    if (hiddenImageID.length && [self.snapshot.imageID isEqualToString:hiddenImageID]) {
        self.lastHandledImageID = hiddenImageID;
        self.pendingImageID = nil;
    }
}

// 先废弃旧回调，再通知页面清除所有创作状态。
- (void)endBinding {
    [self finishBindingWithMessage:@"绑定已变更，请重新连接"];
}

#pragma mark - 私有方法

// 复用原订阅重连时标记历史快照，日常刷新只更新页面并保留尚未交付的通知。
- (void)refreshRestoringConnection:(BOOL)restoring {
    if (!self.dial) {
        [self dismissFinishedPreview];
        return;
    }
    TSAIWatchFaceSnapshot *current = [self.dial currentAIWatchFaceSnapshot];
    if (current) {
        if (restoring) {
            [self accept:current live:NO];
        } else if ([self updateSnapshot:current]) {
            [self presentPendingPreview];
        }
    } else {
        [self clearSubmittedPosition];
        self.pendingImageID = nil;
        self.pendingFailureSessionID = nil;
        self.snapshot = nil;
        [self publish];
        [self dismissFinishedPreview];
    }
}

// 仅同步读取 SDK 已提交的快照，后台回调不读取页面或等待主线程。
- (void)registerAIWatchFaceTemplateWithDial:(id<TSPeripheralDialInterface>)dial {
    if (dial == self.templateDial || ![dial respondsToSelector:@selector(registerAIWatchFaceTemplateProvider:)]) {
        return;
    }
    self.templateDial = dial;
    __weak typeof(self) weakSelf = self;
    __weak id<TSPeripheralDialInterface> weakDial = dial;
    [dial registerAIWatchFaceTemplateProvider:^TSDialTemplateResource * _Nullable(TSPeripheral *peripheral) {
        __strong typeof(weakSelf) owner = weakSelf;
        NSString *path = [owner localTemplatePathForPeripheral:peripheral];
        if (!path) return nil;
        id<TSPeripheralDialInterface> activeDial = weakDial;
        TSAIWatchFaceSnapshot *current = [activeDial respondsToSelector:@selector(currentAIWatchFaceSnapshot)]
            ? [activeDial currentAIWatchFaceSnapshot] : nil;
        TSDialTemplateResource *resource = TSDialTemplateResource.new;
        resource.templateFilePath = path;
        resource.position = [owner positionForPeripheral:peripheral snapshot:current];
        TSLog(@"[DemoAIWatchFace] 使用本地模板，position=%ld", (long)resource.position);
        return resource;
    }];
    TSLog(@"[DemoAIWatchFace] 已注册 AI 表盘模板回调");
}

// 只开放当前可由手机确认的手表预览，展示图存在并不代表允许手机接管。
- (BOOL)canSelectWatchPosition:(TSAIWatchFaceSnapshot *)snapshot {
    return snapshot.state == TSAIWatchFaceStateWaitingForConfirmation && snapshot.canConfirm &&
        snapshot.source == TSAIWatchFaceSourceNone && snapshot.previewImage &&
        snapshot.sessionID.length && snapshot.imageID.length;
}

// 手机确认后只读保留至终态。手表抢先确认即恢复原模板顶部。
- (BOOL)retainsWatchPosition:(TSAIWatchFaceSnapshot *)snapshot {
    return [self canSelectWatchPosition:snapshot] || (snapshot.source == TSAIWatchFaceSourceApp &&
        (snapshot.state == TSAIWatchFaceStatePreparingDial || snapshot.state == TSAIWatchFaceStateInstalling));
}

// 以 SDK 当前制表快照为准，即使主线程还没收到确认结果，手表胜出也绝不套用手机位置。
- (TSDialTimePosition)positionForPeripheral:(TSPeripheral *)peripheral snapshot:(TSAIWatchFaceSnapshot *)snapshot {
    if (snapshot.state != TSAIWatchFaceStatePreparingDial || snapshot.source != TSAIWatchFaceSourceApp) {
        return eTSDialTimePositionTop;
    }
    return [self positionForDeviceMAC:peripheral.systemInfo.mac snapshot:snapshot];
}

// 模板和手机预览读取同一份选择，未选择或任一标识不匹配时保留默认顶部。
- (TSDialTimePosition)positionForDeviceMAC:(NSString *)deviceMAC snapshot:(TSAIWatchFaceSnapshot *)snapshot {
    @synchronized (self) {
        BOOL sameImage = (!self.positionImageID && !snapshot.imageID) ||
            [self.positionImageID isEqualToString:snapshot.imageID];
        if (sameImage && [self.positionSessionID isEqualToString:snapshot.sessionID] &&
            [self.positionDeviceMAC isEqualToString:deviceMAC]) {
            return self.submittedPosition;
        }
    }
    return eTSDialTimePositionTop;
}

// 只清除已选的制表位置，不影响页面的手机创作草稿。
- (void)clearSubmittedPosition {
    @synchronized (self) {
        self.positionSessionID = nil;
        self.positionImageID = nil;
        self.positionDeviceMAC = nil;
        self.submittedPosition = eTSDialTimePositionTop;
    }
}

// 旧绑定的安装配置与预览订阅一起失效。
- (void)finishBindingWithMessage:(NSString *)message {
    [self clearSubmittedPosition];
    self.bindingGeneration++;
    [self.observation invalidate];
    self.observation = nil;
    self.dial = nil;
    self.binding = nil;
    self.pendingImageID = nil;
    self.lastHandledImageID = nil;
    self.pendingFailureSessionID = nil;
    self.lastFailureSessionID = nil;
    self.hiddenImageID = nil;
    self.snapshot = nil;
    self.unavailableMessage = message;
#if DEBUG
    [self.probe stop];
#endif
    [self publish];
    [self dismissFinishedPreview];
}

// 同一绑定断开再连仍用原凭据，首条回调只恢复状态。
- (void)subscribe {
    NSUInteger generation = self.bindingGeneration;
    __block BOOL first = YES;
    __weak typeof(self) weakSelf = self;
    self.observation = [self.dial observeAIWatchFace:^(TSAIWatchFaceSnapshot *snapshot) {
        __strong typeof(weakSelf) owner = weakSelf;
        if (!owner || owner.bindingGeneration != generation) return;
#if DEBUG
        [owner.probe recordSnapshot:snapshot];
#endif
        [owner accept:snapshot live:!first];
        first = NO;
    } invalidated:^(TSAIWatchFaceInvalidationReason reason) {
        __strong typeof(weakSelf) owner = weakSelf;
        if (!owner || owner.bindingGeneration != generation) return;
        NSString *message = @"订阅已失效，请重新连接";
        switch (reason) {
            case TSAIWatchFaceInvalidationReasonBindingUserChanged: message = @"绑定用户已更换，请重新连接"; break;
            case TSAIWatchFaceInvalidationReasonDeviceChanged: message = @"手表已更换，等待新设备就绪"; break;
            case TSAIWatchFaceInvalidationReasonPlatformChanged: message = @"设备平台已切换，等待重新连接"; break;
            case TSAIWatchFaceInvalidationReasonUnbound: message = @"手表已解绑"; break;
            case TSAIWatchFaceInvalidationReasonSDKReset: message = @"设备服务已重置，请重新连接"; break;
        }
        [owner finishBindingWithMessage:message];
    }];
}

// 手表预览撤图后透明控制器就不再有可展示的内容。
- (BOOL)hasWatchPreview {
    TSAIWatchFaceSnapshot *current = self.snapshot;
    return self.dial && current.state == TSAIWatchFaceStateWaitingForConfirmation &&
        current.sessionID.length && current.imageID.length && current.previewImage;
}

// 在通知页面前过滤迟到的确认或终态，防止旧事件清空新图却留下透明覆盖层。
- (BOOL)isEarlierPreviewResult:(TSAIWatchFaceSnapshot *)snapshot {
    if (!self.automaticPreview || self.automaticPreview.isBeingDismissed || ![self hasWatchPreview]) return NO;
    BOOL result = snapshot.state == TSAIWatchFaceStatePreparingDial || snapshot.state == TSAIWatchFaceStateInstalling ||
        snapshot.state == TSAIWatchFaceStateRejected || snapshot.state == TSAIWatchFaceStateCancelled ||
        snapshot.state == TSAIWatchFaceStateFailed || snapshot.state == TSAIWatchFaceStateSucceeded;
    return result && snapshot.sessionID.length &&
        (![self.automaticSessionID isEqualToString:snapshot.sessionID] ||
         (snapshot.imageID.length && ![self.automaticImageID isEqualToString:snapshot.imageID]));
}

// 同步读取和订阅都可刷新页面。撤图或换会话时只取消不再匹配的待展示请求。
- (BOOL)updateSnapshot:(TSAIWatchFaceSnapshot *)snapshot {
    if ((!self.dial && snapshot.state != TSAIWatchFaceStateFailed) ||
        (self.snapshot && snapshot.sequence < self.snapshot.sequence) || [self isEarlierPreviewResult:snapshot]) return NO;
    // 重录可换会话，同轮重新生成只换图片。普通隐藏或重放同图不撤销用户选择。
    BOOL sameSession = [self.positionSessionID isEqualToString:snapshot.sessionID];
    BOOL resetWatch = self.positionImageID && (!sameSession || ![self retainsWatchPosition:snapshot] ||
        ![self.positionImageID isEqualToString:snapshot.imageID]);
    BOOL resetPhone = !self.positionImageID && sameSession && snapshot.state != TSAIWatchFaceStatePreparingDial;
    if (resetWatch || resetPhone) {
        [self clearSubmittedPosition];
    }
    self.snapshot = snapshot;
    BOOL waiting = [self hasWatchPreview];
    if (self.automaticPreview && !self.automaticPreview.isBeingDismissed && waiting) {
        self.automaticImageID = snapshot.imageID;
        self.automaticSessionID = snapshot.sessionID;
    }
    if (!waiting || ![self.pendingImageID isEqualToString:snapshot.imageID]) self.pendingImageID = nil;
    if (snapshot.state != TSAIWatchFaceStateFailed || ![self.pendingFailureSessionID isEqualToString:snapshot.sessionID]) {
        self.pendingFailureSessionID = nil;
    }
    [self publish];
    if (!waiting) [self dismissFinishedPreview];
    return self.snapshot == snapshot;
}

// 订阅首帧和重连摘要只做去重。后续实时事件即使已被同步查到，也只安排一次展示。
- (void)accept:(TSAIWatchFaceSnapshot *)snapshot live:(BOOL)live {
    if (![self updateSnapshot:snapshot]) return;
    if (snapshot.state == TSAIWatchFaceStateFailed && snapshot.sessionID.length &&
        ![self.lastFailureSessionID isEqualToString:snapshot.sessionID]) {
        self.lastFailureSessionID = snapshot.sessionID;
        self.pendingFailureSessionID = live ? snapshot.sessionID : nil;
    }
    if ([self hasWatchPreview] && ![self.lastHandledImageID isEqualToString:snapshot.imageID]) {
        self.lastHandledImageID = snapshot.imageID;
        self.pendingImageID = live ? snapshot.imageID : nil;
    }
    [self presentPendingPreview];
}

// 只有本类自动打开的预览随确认、退出、失败或断连收起，保留手动进入的创作页。
- (void)dismissFinishedPreview {
    UIViewController *preview = self.automaticPreview;
    if (!preview || preview.isBeingDismissed) return;
    if ([self hasWatchPreview] && ![self.hiddenImageID isEqualToString:self.snapshot.imageID]) return;
    if (preview.isBeingPresented || preview.presentedViewController) {
        [self schedulePresentationRetry];
        return;
    }
    self.automaticPreview = nil;
    self.automaticImageID = nil;
    self.automaticSessionID = nil;
    __weak typeof(self) weakSelf = self;
    [preview dismissViewControllerAnimated:YES completion:^{
        [weakSelf presentPendingPreview];
    }];
}

// 只恢复因不可见而搁置的实时预览，首次查询、重连和旧图都不会创建待展示请求。
- (void)applicationDidBecomeActive:(NSNotification *)notification {
    [self dismissFinishedPreview];
    [self presentPendingPreview];
}

// 优先处理失败提示，再检查待展示的图片是否仍可确认。
- (void)presentPendingPreview {
    if (self.pendingFailureSessionID) {
        if (![self presentFailureIfPossible]) [self schedulePresentationRetry];
        return;
    }
    NSString *imageID = self.pendingImageID;
    if (!imageID) return;
    if (!self.dial || self.snapshot.state != TSAIWatchFaceStateWaitingForConfirmation ||
        ![imageID isEqualToString:self.snapshot.imageID] || [imageID isEqualToString:self.hiddenImageID]) {
        self.pendingImageID = nil;
        return;
    }
    // viewWillAppear 会同步查询当前图，先取走请求，防止同一张图重复进入展示逻辑。
    self.pendingImageID = nil;
    if ([self presentPreviewIfPossible]) return;
    if (!self.dial || ![imageID isEqualToString:self.snapshot.imageID] ||
        self.snapshot.state != TSAIWatchFaceStateWaitingForConfirmation) return;
    self.pendingImageID = imageID;
    [self schedulePresentationRetry];
}

// UIKit 没有统一的弹窗关闭通知。转场时预览和失败提示共用一次延迟检查。
- (void)schedulePresentationRetry {
    if (self.retryScheduled || UIApplication.sharedApplication.applicationState != UIApplicationStateActive) return;
    self.retryScheduled = YES;
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 500 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        weakSelf.retryScheduled = NO;
        [weakSelf dismissFinishedPreview];
        [weakSelf presentPendingPreview];
    });
}

// 不打断系统弹窗、选图、其他模态操作或页面转场。已有页面由通知更新。
- (BOOL)presentPreviewIfPossible {
    if (UIApplication.sharedApplication.applicationState != UIApplicationStateActive) return NO;
    TSAppDelegate *delegate = (TSAppDelegate *)UIApplication.sharedApplication.delegate;
    UIViewController *root = delegate.window.rootViewController;
    if (![root isKindOfClass:TSMainTabBarController.class]) return NO;
    if (root.presentedViewController) {
        UIViewController *preview = self.automaticPreview;
        return preview && root.presentedViewController == preview && !preview.isBeingDismissed &&
            !preview.presentedViewController && (preview.isBeingPresented || !preview.transitionCoordinator);
    }
    UIViewController *visible = ((UITabBarController *)root).selectedViewController;
    if ([visible isKindOfClass:UINavigationController.class]) {
        visible = ((UINavigationController *)visible).visibleViewController;
    }
    if (!visible.viewIfLoaded.window || visible.presentedViewController || visible.transitionCoordinator) return NO;
    if ([visible isKindOfClass:TSAIWatchFaceVC.class]) return YES;
    UIViewController *preview = [TSAIWatchFaceVC watchPreviewController];
    self.automaticPreview = preview;
    self.automaticImageID = self.snapshot.imageID;
    self.automaticSessionID = self.snapshot.sessionID;
    __weak typeof(self) weakSelf = self;
    __weak UIViewController *weakPreview = preview;
    [visible presentViewController:preview animated:YES completion:^{
        if (weakSelf.automaticPreview == weakPreview) [weakSelf dismissFinishedPreview];
        [weakSelf presentPendingPreview];
    }];
    return preview.presentingViewController != nil;
}

// 预览已收起时也能看到失败原因。只在前台主界面空闲时展示，不打断其他操作。
- (BOOL)presentFailureIfPossible {
    TSAIWatchFaceSnapshot *failure = self.snapshot;
    if (failure.state != TSAIWatchFaceStateFailed ||
        ![self.pendingFailureSessionID isEqualToString:failure.sessionID]) {
        self.pendingFailureSessionID = nil;
        return YES;
    }
    if (UIApplication.sharedApplication.applicationState != UIApplicationStateActive) return NO;
    TSAppDelegate *delegate = (TSAppDelegate *)UIApplication.sharedApplication.delegate;
    UIViewController *root = delegate.window.rootViewController;
    if (![root isKindOfClass:TSMainTabBarController.class] || root.presentedViewController) return NO;
    UIViewController *visible = ((UITabBarController *)root).selectedViewController;
    if ([visible isKindOfClass:UINavigationController.class]) {
        visible = ((UINavigationController *)visible).visibleViewController;
    }
    if (!visible.viewIfLoaded.window || visible.transitionCoordinator || visible.presentedViewController) return NO;
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:@"AI 表盘"
        message:[TSAIWatchFaceVC failureMessageForSnapshot:failure] preferredStyle:UIAlertControllerStyleAlert];
    BOOL storage = [failure.error.domain isEqualToString:TSAIWatchFaceErrorDomain] &&
        failure.error.code == TSAIWatchFaceErrorInsufficientStorage &&
        (failure.outcome == TSAIWatchFaceInstallOutcomeNotStarted || failure.outcome == TSAIWatchFaceInstallOutcomeFailed);
    __weak UINavigationController *navigation = visible.navigationController;
    BOOL canManage = storage && self.dial && navigation && ![visible isKindOfClass:TSPeripheralDialVC.class];
    [alert addAction:[UIAlertAction actionWithTitle:canManage ? @"取消" : @"知道了"
        style:UIAlertActionStyleCancel handler:nil]];
    if (canManage) {
        NSUInteger generation = self.bindingGeneration;
        __weak typeof(self) weakSelf = self;
        [alert addAction:[UIAlertAction actionWithTitle:@"去清理" style:UIAlertActionStyleDefault
            handler:^(UIAlertAction *action) {
                if (weakSelf.bindingGeneration != generation || !weakSelf.dial ||
                    ![weakSelf.snapshot.sessionID isEqualToString:failure.sessionID]) return;
                [navigation pushViewController:TSPeripheralDialVC.new animated:YES];
            }]];
    }
    self.pendingFailureSessionID = nil;
    [visible presentViewController:alert animated:YES completion:nil];
    return YES;
}

// 宿主连接协调器和 SDK 快照均在主线程交付。
- (void)publish {
    [NSNotificationCenter.defaultCenter postNotificationName:TSAIWatchFaceDemoDidChangeNotification object:self];
}

@end
