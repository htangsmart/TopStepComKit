//
//  TSRealtimeDanMuVC.m
//  TopStepComKit_Example
//

#import "TSRealtimeDanMuVC.h"

#import "TSDeviceCoordinator.h"
#import "TSDialEditorAppearance.h"
#import "TSRealtimeDanMuDraft.h"
#import "TSRealtimeDanMuEditorView.h"
#import "TSRealtimeDanMuLogView.h"
#import "TSRealtimeDanMuPreviewView.h"
#import "TSRealtimeDanMuSession.h"
#import "TSUgreenVC.h"
#import "UIViewController+TSToast.h"

/** 单一设备入页回调由最前面的弹幕页持有。 */
static __weak TSRealtimeDanMuVC *TSActiveDanMuPage;
/** 同一连接有未结束的写入时，重新进入页面继续等待该轮核对。 */
static __weak TSRealtimeDanMuSession *TSActiveDanMuSession;

/** 将本地草稿和独立的设备列表汇集到同一演示页面。 */
@interface TSRealtimeDanMuVC ()

/** 顶部导航。 */
@property (nonatomic, strong) UIView *headerView;
/** 返回上一页。 */
@property (nonatomic, strong) UIButton *backButton;
/** 页面标题。 */
@property (nonatomic, strong) UILabel *titleLabel;
/** 连接和能力状态底色。 */
@property (nonatomic, strong) UIView *statusPill;
/** 状态指示点。 */
@property (nonatomic, strong) UIView *statusDot;
/** 连接和能力状态。 */
@property (nonatomic, strong) UILabel *statusLabel;
/** 区分本地编辑和设备操作。 */
@property (nonatomic, strong) UISegmentedControl *sectionControl;
/** 跳转到绿联全局颜色配置。 */
@property (nonatomic, strong) UIButton *colorButton;
/** 显示读取进度、写后核对和恢复提示。 */
@property (nonatomic, strong) UILabel *messageLabel;
/** 按归属筛选设备弹幕。 */
@property (nonatomic, strong) UISegmentedControl *ownerControl;
/** 本地文字与动效预览。 */
@property (nonatomic, strong) TSRealtimeDanMuPreviewView *previewView;
/** 编辑区滚动容器。 */
@property (nonatomic, strong) UIScrollView *editorScroll;
/** 当前草稿编辑区。 */
@property (nonatomic, strong) TSRealtimeDanMuEditorView *editorView;
/** 操作记录。 */
@property (nonatomic, strong) TSRealtimeDanMuLogView *logView;
/** 底部操作栏。 */
@property (nonatomic, strong) UIView *footerView;
/** 按范围清除设备记录。 */
@property (nonatomic, strong) UIButton *clearButton;
/** 发送草稿或刷新设备列表。 */
@property (nonatomic, strong) UIButton *primaryButton;
/** 本地草稿，独立于设备回读结果。 */
@property (nonatomic, strong) NSMutableArray<TSRealtimeDanMuDraft *> *drafts;
/** 正在编辑的草稿位置。 */
@property (nonatomic, assign) NSUInteger selectedIndex;
/** 软键盘占用高度。 */
@property (nonatomic, assign) CGFloat keyboardHeight;
/** 进入前的系统导航栏状态。 */
@property (nonatomic, assign) BOOL previousNavigationHidden;
/** 当前页面订阅的设备会话。 */
@property (nonatomic, strong) TSRealtimeDanMuSession *session;
/** 临时进入配置页时保留会话，脱离监听的页面不接收任何回调。 */
@property (nonatomic, strong) TSRealtimeDanMuSession *suspendedSession;
/** 各展示行在完整设备列表中的原始位置。 */
@property (nonatomic, copy) NSArray<NSNumber *> *visibleIndices;
/** 手动刷新只记录本页发起的查询，写入记录由连接会话负责。 */
@property (nonatomic, assign) BOOL manualRefresh;

@end

@implementation TSRealtimeDanMuVC

#pragma mark - 生命周期

/** 进入页面时只创建本地样例，不向设备写入。 */
- (void)initData {
    self.view.backgroundColor = [TSDialEditorAppearance color:0xF6F5F2];
    TSRealtimeDanMuDraft *first = [TSRealtimeDanMuDraft defaultDraft];
    first.text = TSLocalizedString(@"realtime_danmu.sample.text");
    self.drafts = [NSMutableArray arrayWithObject:first];
}

/** 接管实时弹幕监听，保留系统导航栏原始状态。 */
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    self.previousNavigationHidden = self.navigationController.navigationBarHidden;
    [self.navigationController setNavigationBarHidden:YES animated:animated];
    [TSActiveDanMuPage releaseSubscription];
    TSActiveDanMuPage = self;
    [self syncConnection];
    self.suspendedSession = nil;
}

/** 仅在草稿可见时播放预览。 */
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if (!self.editorScroll.hidden) {
        [self.previewView resume];
    }
}

/** 离开页面后不再接收入页事件或更新预览。 */
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    [self.editorView endTextEditing];
    self.keyboardHeight = 0;
    [self releaseSubscription];
    [self.previewView suspend];
    [self.navigationController setNavigationBarHidden:self.previousNavigationHidden animated:animated];
}

/** 适配安全区、旋转和编辑器内容高度变化。 */
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutViews];
}

/** 释放预览计时器和通知。 */
- (void)dealloc {
    [_session detachOwner:self];
    [_previewView suspend];
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

#pragma mark - 公开方法

/** 沿用现有预览与编辑器，设备列表单独滚动。 */
- (void)setupViews {
    if (@available(iOS 13.0, *)) {
        self.overrideUserInterfaceStyle = UIUserInterfaceStyleLight;
    }
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(keyboardChanged:) name:UIKeyboardWillChangeFrameNotification object:nil];
    for (NSNotificationName name in @[TSDeviceConnectionSnapshotDidChangeNotification, TSDeviceBindingDidClearNotification]) {
        [center addObserver:self selector:@selector(connectionChanged:) name:name object:TSDeviceCoordinator.sharedInstance];
    }

    [self.view addSubview:self.headerView];
    [self.headerView addSubview:self.backButton];
    [self.headerView addSubview:self.titleLabel];
    [self.headerView addSubview:self.statusPill];
    [self.statusPill addSubview:self.statusDot];
    [self.statusPill addSubview:self.statusLabel];
    [self.view addSubview:self.sectionControl];
    [self.view addSubview:self.colorButton];
    [self.view addSubview:self.messageLabel];
    [self.view addSubview:self.ownerControl];
    [self.view addSubview:self.sourceTableview];
    self.sourceTableview.separatorInset = UIEdgeInsetsMake(0, 16, 0, 16);
    self.sourceTableview.estimatedRowHeight = 84;
    self.sourceTableview.backgroundColor = UIColor.clearColor;
    self.sourceTableview.layer.cornerRadius = 12;

    [self.view addSubview:self.editorScroll];
    [self.editorScroll addSubview:self.previewView];
    [self.editorScroll addSubview:self.editorView];
    [self.editorScroll addSubview:self.logView];
    [self.view addSubview:self.footerView];
    [self.footerView addSubview:self.clearButton];
    [self.footerView addSubview:self.primaryButton];

    [self bindEditorEvents];
    [self reloadAll];
    [self sectionChanged];
}

/** 固定导航、分段和底栏，为小屏与键盘保留可滚动的编辑空间。 */
- (void)layoutViews {
    CGFloat width = CGRectGetWidth(self.view.bounds);
    CGFloat height = CGRectGetHeight(self.view.bounds);
    CGFloat top = self.view.safeAreaInsets.top;
    CGFloat bottom = MAX(self.keyboardHeight, self.view.safeAreaInsets.bottom);
    CGFloat inset = MAX(18, self.view.safeAreaInsets.left);
    CGFloat contentWidth = MAX(1, width - 2 * inset);

    self.headerView.frame = CGRectMake(inset, top, contentWidth, 48);
    self.backButton.frame = CGRectMake(0, 0, 65, 48);
    CGFloat pillWidth = MIN(contentWidth * 0.3, [self.statusLabel sizeThatFits:CGSizeMake(CGFLOAT_MAX, 20)].width + 26);
    self.statusPill.frame = CGRectMake(contentWidth - pillWidth, 13, pillWidth, 23);
    self.statusDot.frame = CGRectMake(9, 9, 5, 5);
    self.statusLabel.frame = CGRectMake(18, 0, pillWidth - 24, 23);
    CGFloat margin = MAX(65, pillWidth);
    self.titleLabel.frame = CGRectMake(margin, 0, MAX(0, contentWidth - 2 * margin), 48);
    CGFloat colorWidth = MIN(contentWidth * 0.32, [self.colorButton sizeThatFits:CGSizeZero].width + 12);
    self.colorButton.frame = CGRectMake(width - inset - colorWidth, top + 44, colorWidth, 44);
    self.sectionControl.frame = CGRectMake(inset, top + 50, contentWidth - colorWidth - 8, 32);
    CGFloat messageHeight = MAX(18, ceil([self.messageLabel sizeThatFits:CGSizeMake(contentWidth, CGFLOAT_MAX)].height));
    self.messageLabel.frame = CGRectMake(inset, top + 90, contentWidth, messageHeight);

    CGFloat footerTop = height - bottom - 66;
    self.footerView.frame = CGRectMake(0, footerTop, width, 66 + self.view.safeAreaInsets.bottom);
    CGFloat clearWidth = self.clearButton.hidden ? 0 : floor(contentWidth * 0.4);
    self.clearButton.frame = CGRectMake(inset, 10, clearWidth, 46);
    CGFloat actionInset = self.clearButton.hidden ? 0 : clearWidth + 10;
    self.primaryButton.frame = CGRectMake(inset + actionInset, 10, contentWidth - actionInset, 46);

    CGFloat contentTop = CGRectGetMaxY(self.messageLabel.frame) + 8;
    self.ownerControl.frame = CGRectMake(inset, contentTop, contentWidth, 32);
    CGFloat listTop = CGRectGetMaxY(self.ownerControl.frame) + 12;
    self.sourceTableview.frame = CGRectMake(inset, listTop, contentWidth, MAX(0, footerTop - listTop));
    self.editorScroll.frame = CGRectMake(0, contentTop, width, MAX(0, footerTop - contentTop));
    CGFloat previewHeight = height <= 730 ? 262 : 312;
    self.previewView.frame = CGRectMake(0, 0, width, previewHeight);
    CGFloat editorTop = previewHeight + 16;
    self.editorView.frame = CGRectMake(inset, editorTop, contentWidth, MAX(1, self.editorView.preferredHeight));
    [self.editorView layoutIfNeeded];
    self.editorView.frame = CGRectMake(inset, editorTop, contentWidth, self.editorView.preferredHeight);
    self.logView.frame = CGRectMake(inset, CGRectGetMaxY(self.editorView.frame) + 10, contentWidth, self.logView.preferredHeight);
    self.editorScroll.contentSize = CGSizeMake(width, CGRectGetMaxY(self.logView.frame) + 20);
}

#pragma mark - 私有方法：连接与订阅

/** 仅当前页面响应协调器发布的连接变化。 */
- (void)connectionChanged:(NSNotification *)notification {
    if (self.suspendedSession && !self.suspendedSession.isCurrent) {
        self.suspendedSession = nil;
    }
    if (TSActiveDanMuPage == self) {
        [self syncConnection];
    }
}

/** 交接前解绑旧页面，避免旧页面迟退时覆盖新入口的回调。 */
- (void)releaseSubscription {
    [self.session detachOwner:self];
    if (self.session) {
        self.suspendedSession = self.session;
    }
    self.session = nil;
    self.manualRefresh = NO;
    if (TSActiveDanMuPage == self) {
        TSActiveDanMuPage = nil;
    }
}

/** 区分初始化、物理连接、业务就绪和接口支持，独立检查颜色配置能力。 */
- (void)syncConnection {
    TSDeviceConnectionSnapshot *snapshot = TSDeviceCoordinator.sharedInstance.snapshot;
    TopStepComKit *sdk = snapshot.sdkState == TSDemoSDKStateReady ? TopStepComKit.sharedInstance : nil;
    BOOL ready = snapshot.isReady && sdk.bleConnector.isConnected;
    id<TSRealtimeDanMuInterface> entry = ready ? sdk.realtimeDanMu : nil;
    BOOL supported = entry.isSupport;
    self.colorButton.enabled = ready && sdk.ugreen.isSupportConfig;
    NSString *state = TSLocalizedString(@"realtime_danmu.state.supported");
    if (!sdk || snapshot.isTransitioning || (snapshot.connectionState == eTSBleStateConnected && !snapshot.isReady)) {
        state = TSLocalizedString(@"realtime_danmu.state.preparing");
    } else if (!ready) {
        state = TSLocalizedString(@"realtime_danmu.state.disconnected");
    } else if (!entry) {
        state = TSLocalizedString(@"realtime_danmu.state.unavailable");
    } else if (!supported) {
        state = TSLocalizedString(@"realtime_danmu.state.unsupported");
    }
    self.statusLabel.text = state;
    self.statusLabel.textColor = [TSDialEditorAppearance color:supported ? 0x3D7A4B : 0x7C8078];
    self.statusPill.backgroundColor = [TSDialEditorAppearance color:supported ? 0xE7F2E6 : 0xEDEDE8];
    self.statusDot.backgroundColor = [TSDialEditorAppearance color:supported ? 0x4C9A5B : 0xA8ADA3];

    if (supported && self.session.isCurrent) {
        [self renderDeviceState];
        return;
    }
    [self.session detachOwner:self];
    self.session = nil;
    self.manualRefresh = NO;
    [self reloadAll];
    if (!supported) {
        [self renderDeviceState];
        return;
    }

    TSRealtimeDanMuSession *session = TSActiveDanMuSession;
    if (!session.isCurrent) {
        session = [[TSRealtimeDanMuSession alloc] initWithInterface:entry isCurrent:^BOOL{
            TSDeviceConnectionSnapshot *latest = TSDeviceCoordinator.sharedInstance.snapshot;
            return latest.isReady && latest.connectionGeneration == snapshot.connectionGeneration &&
                   latest.activeSDKType == snapshot.activeSDKType && sdk.bleConnector.isConnected &&
                   sdk.realtimeDanMu == entry && entry.isSupport &&
                   (snapshot.peripheral == latest.peripheral ||
                    [TSPeripheral isEqualPeripheral:snapshot.peripheral another:latest.peripheral]);
        }];
        TSActiveDanMuSession = session;
    }
    self.session = session;
    __weak typeof(self) weakSelf = self;
    [session attachOwner:self onChange:^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (strongSelf && TSActiveDanMuPage == strongSelf) {
            if (strongSelf.session.isCurrent) {
                [strongSelf renderDeviceState];
            } else {
                [strongSelf syncConnection];
            }
        }
    }];
}

/** 提交操作前再次核对原会话，过期选择不向新设备转发。 */
- (BOOL)acceptsSession:(TSRealtimeDanMuSession *)session version:(NSUInteger)version {
    if (TSActiveDanMuPage != self) {
        return NO;
    }
    if (self.session == session && session.isCurrent && session.version == version) {
        return YES;
    }
    [self syncConnection];
    [self ts_showToast:TSLocalizedString(@"realtime_danmu.state.reselect")];
    return NO;
}

#pragma mark - 私有方法：刷新

/** 切换两个数据来源，草稿预览只在编辑时运行。 */
- (void)sectionChanged {
    BOOL device = self.sectionControl.selectedSegmentIndex == 1;
    self.editorScroll.hidden = device;
    self.ownerControl.hidden = !device;
    self.sourceTableview.hidden = !device;
    self.clearButton.hidden = !device;
    if (device) {
        [self.editorView endTextEditing];
        [self.previewView suspend];
    } else if (self.view.window) {
        [self.previewView resume];
    }
    [self renderDeviceState];
}

/** 列表回调不会重建编辑器或替换用户正在输入的草稿。 */
- (void)renderDeviceState {
    TSRealtimeDanMuSession *session = self.session;
    NSString *message = session.message ?: self.statusLabel.text;
    if (session.lastError) {
        message = [NSString stringWithFormat:@"%@ (%ld)", message, (long)session.lastError.code];
    }
    BOOL failed = session.mismatch || session.lastError != nil;
    BOOL showsDifferences = session.differences.count > 0;
    self.messageLabel.text = showsDifferences
        ? [NSString stringWithFormat:@"%@  %@", message, TSLocalizedString(@"realtime_danmu.action.differences")]
        : message;
    self.messageLabel.userInteractionEnabled = showsDifferences;
    self.messageLabel.accessibilityTraits = showsDifferences ? UIAccessibilityTraitButton : UIAccessibilityTraitStaticText;
    self.messageLabel.textColor = [TSDialEditorAppearance color:failed ? 0xAC462C : 0x647757];
    [session consumeWriteResults:^(BOOL success, NSString *action, NSString *detail) {
        [self.logView appendSuccess:success action:action detail:detail];
    }];
    if (session && !session.isBusy && self.manualRefresh) {
        NSString *detail = session.lastError ? [NSString stringWithFormat:@"%@ · %@", message,
                                                session.lastError.localizedDescription] : message;
        [self.logView appendSuccess:!failed action:TSLocalizedString(@"realtime_danmu.action.refresh") detail:detail];
        self.manualRefresh = NO;
    }
    [self updateFilter];
    [self refreshFooter];
    [self.view setNeedsLayout];
}

/** 只筛选原始索引，完整列表由会话保留。 */
- (void)updateFilter {
    TSDanMuClearScope scope = (TSDanMuClearScope)self.ownerControl.selectedSegmentIndex;
    self.visibleIndices = [self.session indicesForScope:scope];
    self.ownerControl.enabled = self.session.items.count > 0;
    self.sourceTableview.backgroundView = nil;
    if (self.session.hasSnapshot && !self.session.isBusy && !self.visibleIndices.count) {
        NSString *hint = self.session.items.count ? TSLocalizedString(@"realtime_danmu.list.filtered_empty")
                                                  : TSLocalizedString(@"realtime_danmu.state.empty");
        UILabel *empty = [TSDialEditorAppearance label:hint size:14 color:0x647757];
        empty.textAlignment = NSTextAlignmentCenter;
        empty.numberOfLines = 0;
        self.sourceTableview.backgroundView = empty;
    }
    [self.sourceTableview reloadData];
}

/** 草稿或设备屏幕变化时更新编辑器和预览。 */
- (void)reloadAll {
    TSPeripheralScreen *screen = TSDeviceCoordinator.sharedInstance.snapshot.peripheral.screenInfo;
    self.previewView.screen = screen;
    [self.previewView reloadWithDrafts:self.drafts];
    [self.editorView configureWithDrafts:self.drafts selectedIndex:self.selectedIndex screen:screen];
    [self refreshFooter];
    [self.view setNeedsLayout];
}

/** 连续输入期间保留当前键盘和输入法状态。 */
- (void)reloadPreviewOnly {
    [self.previewView reloadWithDrafts:self.drafts];
    [self refreshFooter];
}

/** 普通查询不阻塞发送，写入结果待确认时提供只读刷新入口。 */
- (void)refreshFooter {
    TSRealtimeDanMuSession *session = self.session;
    BOOL refresh = self.sectionControl.selectedSegmentIndex == 1 || session.requiresRefresh;
    NSString *title = nil;
    if (session.isVerifying || (session.requiresRefresh && session.isBusy)) {
        title = TSLocalizedString(@"realtime_danmu.state.verifying");
    } else if (session.isBusy && !session.canRefresh) {
        title = TSLocalizedString(@"realtime_danmu.state.writing");
    } else if (session.requiresRefresh) {
        title = TSLocalizedString(@"realtime_danmu.action.verify");
    } else if (refresh) {
        title = TSLocalizedString(@"realtime_danmu.action.refresh");
    } else {
        title = [NSString stringWithFormat:TSLocalizedString(@"realtime_danmu.action.send"), (long)self.drafts.count];
    }
    [UIView performWithoutAnimation:^{
        [self.primaryButton setTitle:title forState:UIControlStateNormal];
        [self.primaryButton layoutIfNeeded];
    }];
    self.primaryButton.enabled = refresh ? (session.canRefresh && !session.isBusy)
                                         : (session.canSend && [self hasOnlyValidTexts]);
    self.clearButton.enabled = session.canClear;
    self.clearButton.alpha = self.clearButton.enabled ? 1 : 0.45;
    self.primaryButton.backgroundColor = [TSDialEditorAppearance color:self.primaryButton.enabled ? 0xF16D43 : 0xE3C3B6];
}

/** 发送前要求全部草稿非空且 UTF-8 长度有效。 */
- (BOOL)hasOnlyValidTexts {
    if (!self.drafts.count) {
        return NO;
    }
    for (TSRealtimeDanMuDraft *draft in self.drafts) {
        if (draft.text.length == 0 || [draft textByteLength] > kTSRealtimeDanMuMaxTextBytes) {
            return NO;
        }
    }
    return YES;
}

#pragma mark - 私有方法：编辑事件

/** 仅操作本地草稿，删除草稿不发送设备指令。 */
- (void)bindEditorEvents {
    __weak typeof(self) weakSelf = self;

    self.editorView.onSelectDraft = ^(NSUInteger index) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || index >= strongSelf.drafts.count) {
            return;
        }
        strongSelf.selectedIndex = index;
        [strongSelf reloadAll];
    };

    self.editorView.onAddDraft = ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.drafts.count >= kTSRealtimeDanMuMaxDraftCount) {
            return;
        }
        [strongSelf.drafts addObject:[TSRealtimeDanMuDraft defaultDraft]];
        strongSelf.selectedIndex = strongSelf.drafts.count - 1;
        [strongSelf reloadAll];
    };

    self.editorView.onRemoveDraft = ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.drafts.count <= 1) {
            return;
        }
        [strongSelf.drafts removeObjectAtIndex:strongSelf.selectedIndex];
        strongSelf.selectedIndex = strongSelf.selectedIndex > 0 ? strongSelf.selectedIndex - 1 : 0;
        [strongSelf reloadAll];
    };

    self.editorView.onValueChanged = ^(NSString *field, id value) {
        [weakSelf applyField:field value:value];
    };
}

/** 滑块与文本只刷预览；结构性变更才整块重建 */
- (void)applyField:(NSString *)field value:(id)value {
    if (self.selectedIndex >= self.drafts.count) {
        return;
    }
    TSRealtimeDanMuDraft *draft = self.drafts[self.selectedIndex];
    BOOL structural = NO;

    if ([field isEqualToString:kTSRealtimeDanMuFieldText]) {
        draft.text = value;
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldFontSize]) {
        draft.fontSize = [value integerValue];
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldSpeed]) {
        draft.speed = [value integerValue];
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldYCoordinate]) {
        draft.yCoordinate = [value integerValue];
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldType]) {
        draft.type = (TSDanMuType)[value integerValue];
        structural = YES;
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldAnimation]) {
        draft.animation = (TSDanMuAnimation)[value integerValue];
        structural = YES;
    } else if ([field isEqualToString:kTSRealtimeDanMuFieldPositionRandom]) {
        if ([value boolValue]) {
            [draft useRandomPosition];
        } else {
            CGFloat screenHeight = TSDeviceCoordinator.sharedInstance.snapshot.peripheral.screenInfo.screenSize.height;
            draft.yCoordinate = lround((screenHeight > 0 ? screenHeight : 448) / 3.0);
        }
        structural = YES;
    }

    if (structural) {
        [self reloadAll];
    } else {
        [self reloadPreviewOnly];
    }
}

#pragma mark - 私有方法：设备操作

/** 将完整字段差异留在屏幕上，避免将弹幕原文写入日志。 */
- (void)showDifferences {
    TSRealtimeDanMuSession *session = self.session;
    if (!session.differences.count || ![self acceptsSession:session version:session.version]) {
        return;
    }
    UIAlertController *alert = [UIAlertController
        alertControllerWithTitle:TSLocalizedString(@"realtime_danmu.differences.title")
                         message:[session.differences componentsJoinedByString:@"\n"]
                  preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"realtime_danmu.differences.close")
                                              style:UIAlertActionStyleDefault handler:nil]];
    [self presentViewController:alert animated:YES completion:nil];
}

/** 仅进入配置页修改全局颜色，不从弹幕页直接写配置。 */
- (void)openColorSettings {
    [self.editorView endTextEditing];
    [self syncConnection];
    if (self.colorButton.enabled) {
        [self.navigationController pushViewController:[[TSUgreenVC alloc] init] animated:YES];
    }
}

/** 待确认时草稿页也只刷新，用户核对后再主动发送下一批。 */
- (void)performPrimaryAction {
    [self.editorView endTextEditing];
    TSRealtimeDanMuSession *session = self.session;
    if (![self acceptsSession:session version:session.version]) {
        return;
    }
    if (self.sectionControl.selectedSegmentIndex == 1 || session.requiresRefresh) {
        if (session.canRefresh && !session.isBusy) {
            self.manualRefresh = YES;
            [session refresh];
        }
        return;
    }
    if (!session.canSend) {
        return;
    }
    NSString *action = [NSString stringWithFormat:TSLocalizedString(@"realtime_danmu.log.action.send"),
                        (long)self.drafts.count];
    NSMutableArray<TSDanMuItem *> *items = [NSMutableArray arrayWithCapacity:self.drafts.count];
    for (TSRealtimeDanMuDraft *draft in self.drafts) {
        NSError *error = [draft validate];
        TSDanMuItem *item = error ? nil : [draft danMuItem];
        if (!item) {
            NSString *detail = [NSString stringWithFormat:@"#%ld %@",
                                (long)items.count + 1, error.localizedDescription ?: TSLocalizedString(@"realtime_danmu.invalid.style")];
            [self.logView appendSuccess:NO action:action detail:detail];
            [self ts_showToast:detail];
            return;
        }
        [items addObject:item];
    }
    self.manualRefresh = NO;
    [session addItems:items];
}

/** 明确选择清除范围，弹窗期间若列表或连接变化则要求重选。 */
- (void)chooseClearScope {
    TSRealtimeDanMuSession *session = self.session;
    NSUInteger version = session.version;
    if (![self acceptsSession:session version:version] || !session.canClear) {
        return;
    }
    UIAlertController *sheet = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"realtime_danmu.clear.title")
                                                                   message:nil
                                                            preferredStyle:UIAlertControllerStyleActionSheet];
    NSArray<NSString *> *titles = [self scopeTitles];
    __weak typeof(self) weakSelf = self;
    for (NSUInteger index = 0; index < titles.count; index++) {
        TSDanMuClearScope scope = (TSDanMuClearScope)index;
        NSString *title = titles[index];
        [sheet addAction:[UIAlertAction actionWithTitle:title style:UIAlertActionStyleDestructive
                                               handler:^(UIAlertAction *action) {
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if ([strongSelf acceptsSession:session version:version] && session.canClear) {
                strongSelf.manualRefresh = NO;
                [session clearScope:scope];
            }
        }]];
    }
    [sheet addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"realtime_danmu.clear.cancel")
                                              style:UIAlertActionStyleCancel handler:nil]];
    sheet.popoverPresentationController.sourceView = self.clearButton;
    sheet.popoverPresentationController.sourceRect = self.clearButton.bounds;
    [self presentViewController:sheet animated:YES completion:nil];
}

/** 与清除范围枚举保持全部、我的、好友的顺序。 */
- (NSArray<NSString *> *)scopeTitles {
    return @[TSLocalizedString(@"realtime_danmu.clear.all"), TSLocalizedString(@"realtime_danmu.clear.mine"),
             TSLocalizedString(@"realtime_danmu.clear.friend")];
}

/** 记录原始索引与列表版本，按用户看到的内容二次确认。 */
- (void)confirmDeletionAtIndex:(NSInteger)index {
    TSRealtimeDanMuSession *session = self.session;
    NSUInteger version = session.version;
    if (![self acceptsSession:session version:version] || ![session canDeleteAtIndex:index]) {
        return;
    }
    NSString *title = [NSString stringWithFormat:TSLocalizedString(@"realtime_danmu.delete.title"), (long)index + 1];
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:title message:session.items[index].text
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"realtime_danmu.clear.cancel")
                                              style:UIAlertActionStyleCancel handler:nil]];
    __weak typeof(self) weakSelf = self;
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"realtime_danmu.action.delete")
                                              style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if ([strongSelf acceptsSession:session version:version] && [session canDeleteAtIndex:index]) {
            strongSelf.manualRefresh = NO;
            [session deleteAtIndex:index version:version];
        }
    }]];
    [self presentViewController:alert animated:YES completion:nil];
}

/** 展示设备实值，未知归属、动画和负坐标保留原始数值。 */
- (NSString *)detailForItem:(TSDanMuItem *)item {
    NSString *owner = [NSString stringWithFormat:@"%@ %ld", TSLocalizedString(@"realtime_danmu.section.owner"),
                       (long)item.type];
    if (item.type == TSDanMuTypeMine || item.type == TSDanMuTypeFriend) {
        owner = item.type == TSDanMuTypeMine ? TSLocalizedString(@"realtime_danmu.owner.mine")
                                             : TSLocalizedString(@"realtime_danmu.owner.friend");
    }
    NSArray<NSString *> *effects = @[TSLocalizedString(@"realtime_danmu.animation.none"),
                                     TSLocalizedString(@"realtime_danmu.animation.heart"),
                                     TSLocalizedString(@"realtime_danmu.animation.birthday1"),
                                     TSLocalizedString(@"realtime_danmu.animation.birthday2")];
    NSString *effect = (NSUInteger)item.animation < effects.count ? effects[item.animation] : @(item.animation).stringValue;
    NSString *position = item.yCoordinate == TSDanMuRandomYCoordinate ? TSLocalizedString(@"realtime_danmu.position.random")
                                                                     : @(item.yCoordinate).stringValue;
    return [NSString stringWithFormat:@"%@ · %u px · %u px/s\nY %@ · %@ %@", owner, item.fontSize, item.speed,
            position, TSLocalizedString(@"realtime_danmu.section.animation"), effect];
}

/** 返回上级页面。 */
- (void)goBack {
    [self.navigationController popViewControllerAnimated:YES];
}

/** 仅响应当前页面的键盘，保留底栏的操作空间。 */
- (void)keyboardChanged:(NSNotification *)notification {
    if (TSActiveDanMuPage != self) {
        return;
    }
    CGRect frame = [notification.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
    CGRect local = [self.view convertRect:frame fromView:nil];
    self.keyboardHeight = CGRectGetHeight(CGRectIntersection(self.view.bounds, local));
    NSTimeInterval duration = [notification.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue];
    [UIView animateWithDuration:duration animations:^{
        [self layoutViews];
    }];
}

#pragma mark - UITableViewDataSource / UITableViewDelegate

/** 仅展示筛选后的设备记录。 */
- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    return self.visibleIndices.count;
}

/** 长文本按实际内容换行。 */
- (CGFloat)tableView:(UITableView *)tableView heightForRowAtIndexPath:(NSIndexPath *)indexPath {
    return UITableViewAutomaticDimension;
}

/** 以原始序号标记记录，不支持单删时只显示详情。 */
- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    static NSString *const identifier = @"TSRealtimeDanMuDeviceItem";
    UITableViewCell *cell = [tableView dequeueReusableCellWithIdentifier:identifier];
    if (!cell) {
        cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:identifier];
        cell.textLabel.numberOfLines = 0;
        cell.textLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightSemibold];
        cell.detailTextLabel.numberOfLines = 0;
        cell.detailTextLabel.font = [UIFont systemFontOfSize:13];
        cell.detailTextLabel.textColor = [TSDialEditorAppearance color:0x647757];
        cell.accessoryView = [TSDialEditorAppearance label:TSLocalizedString(@"realtime_danmu.action.delete")
                                                     size:14 color:0xBE4728];
        [cell.accessoryView sizeToFit];
    }
    NSInteger index = self.visibleIndices[indexPath.row].integerValue;
    TSDanMuItem *item = self.session.items[index];
    cell.textLabel.text = [NSString stringWithFormat:@"#%ld  %@", (long)index + 1, item.text];
    cell.detailTextLabel.text = [self detailForItem:item];
    BOOL deletable = [self.session canDeleteAtIndex:index];
    cell.accessoryView.hidden = !deletable;
    cell.selectionStyle = deletable ? UITableViewCellSelectionStyleDefault : UITableViewCellSelectionStyleNone;
    return cell;
}

/** 将可见行映射回完整列表的位置。 */
- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    [tableView deselectRowAtIndexPath:indexPath animated:YES];
    if (indexPath.row < self.visibleIndices.count) {
        [self confirmDeletionAtIndex:self.visibleIndices[indexPath.row].integerValue];
    }
}

#pragma mark - 懒加载

/** 创建草稿与设备列表切换控件。 */
- (UISegmentedControl *)sectionControl {
    if (!_sectionControl) {
        _sectionControl = [[UISegmentedControl alloc] initWithItems:@[TSLocalizedString(@"realtime_danmu.section.queue"),
                                                                       TSLocalizedString(@"realtime_danmu.section.device")]];
        _sectionControl.selectedSegmentIndex = 0;
        [_sectionControl addTarget:self action:@selector(sectionChanged) forControlEvents:UIControlEventValueChanged];
    }
    return _sectionControl;
}

/** 创建归属筛选控件。 */
- (UISegmentedControl *)ownerControl {
    if (!_ownerControl) {
        _ownerControl = [[UISegmentedControl alloc] initWithItems:[self scopeTitles]];
        _ownerControl.selectedSegmentIndex = TSDanMuClearScopeAll;
        [_ownerControl addTarget:self action:@selector(updateFilter) forControlEvents:UIControlEventValueChanged];
    }
    return _ownerControl;
}

/** 创建绿联配置入口。 */
- (UIButton *)colorButton {
    if (!_colorButton) {
        _colorButton = [UIButton buttonWithType:UIButtonTypeSystem];
        _colorButton.tintColor = [TSDialEditorAppearance color:0x526B45];
        _colorButton.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightMedium];
        _colorButton.titleLabel.adjustsFontSizeToFitWidth = YES;
        [_colorButton setTitle:TSLocalizedString(@"realtime_danmu.action.color") forState:UIControlStateNormal];
        [_colorButton addTarget:self action:@selector(openColorSettings) forControlEvents:UIControlEventTouchUpInside];
    }
    return _colorButton;
}

/** 创建非阻塞的结果提示。 */
- (UILabel *)messageLabel {
    if (!_messageLabel) {
        _messageLabel = [TSDialEditorAppearance label:@"" size:13 color:0x647757];
        _messageLabel.numberOfLines = 0;
        _messageLabel.textAlignment = NSTextAlignmentCenter;
        [_messageLabel addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self
                                                                                    action:@selector(showDifferences)]];
    }
    return _messageLabel;
}

/** 创建导航容器。 */
- (UIView *)headerView {
    if (!_headerView) {
        _headerView = [[UIView alloc] init];
    }
    return _headerView;
}

/** 创建返回按钮。 */
- (UIButton *)backButton {
    if (!_backButton) {
        _backButton = [UIButton buttonWithType:UIButtonTypeSystem];
        [_backButton setTitle:TSLocalizedString(@"realtime_danmu.back") forState:UIControlStateNormal];
        _backButton.tintColor = [TSDialEditorAppearance color:0x647757];
        _backButton.titleLabel.font = [UIFont systemFontOfSize:14];
        _backButton.contentHorizontalAlignment = UIControlContentHorizontalAlignmentLeft;
        [_backButton addTarget:self action:@selector(goBack) forControlEvents:UIControlEventTouchUpInside];
    }
    return _backButton;
}

/** 创建自适应标题。 */
- (UILabel *)titleLabel {
    if (!_titleLabel) {
        _titleLabel = [TSDialEditorAppearance label:TSLocalizedString(@"realtime_danmu.title") size:18 color:0x252823];
        _titleLabel.font = [UIFont systemFontOfSize:18 weight:UIFontWeightSemibold];
        _titleLabel.textAlignment = NSTextAlignmentCenter;
        _titleLabel.adjustsFontSizeToFitWidth = YES;
        _titleLabel.minimumScaleFactor = 0.65;
    }
    return _titleLabel;
}

/** 创建状态底色视图。 */
- (UIView *)statusPill {
    if (!_statusPill) {
        _statusPill = [[UIView alloc] init];
        _statusPill.layer.cornerRadius = 7;
        _statusPill.clipsToBounds = YES;
    }
    return _statusPill;
}

/** 创建状态指示点。 */
- (UIView *)statusDot {
    if (!_statusDot) {
        _statusDot = [[UIView alloc] init];
        _statusDot.layer.cornerRadius = 2.5;
    }
    return _statusDot;
}

/** 创建状态标签。 */
- (UILabel *)statusLabel {
    if (!_statusLabel) {
        _statusLabel = [TSDialEditorAppearance label:@"" size:10 color:0x3D7A4B];
        _statusLabel.font = [UIFont systemFontOfSize:10 weight:UIFontWeightSemibold];
        _statusLabel.adjustsFontSizeToFitWidth = YES;
        _statusLabel.minimumScaleFactor = 0.7;
    }
    return _statusLabel;
}

/** 创建本地预览。 */
- (TSRealtimeDanMuPreviewView *)previewView {
    if (!_previewView) {
        _previewView = [[TSRealtimeDanMuPreviewView alloc] init];
    }
    return _previewView;
}

/** 创建编辑滚动区。 */
- (UIScrollView *)editorScroll {
    if (!_editorScroll) {
        _editorScroll = [[UIScrollView alloc] init];
        _editorScroll.alwaysBounceVertical = YES;
        _editorScroll.keyboardDismissMode = UIScrollViewKeyboardDismissModeOnDrag;
    }
    return _editorScroll;
}

/** 创建草稿编辑器。 */
- (TSRealtimeDanMuEditorView *)editorView {
    if (!_editorView) {
        _editorView = [[TSRealtimeDanMuEditorView alloc] init];
    }
    return _editorView;
}

/** 创建调用记录。 */
- (TSRealtimeDanMuLogView *)logView {
    if (!_logView) {
        _logView = [[TSRealtimeDanMuLogView alloc] init];
    }
    return _logView;
}

/** 创建底栏。 */
- (UIView *)footerView {
    if (!_footerView) {
        _footerView = [[UIView alloc] init];
        _footerView.backgroundColor = UIColor.whiteColor;
        UIView *separator = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 1000, 1)];
        separator.backgroundColor = [TSDialEditorAppearance color:0xE7EADE];
        [_footerView addSubview:separator];
        _footerView.clipsToBounds = YES;
    }
    return _footerView;
}

/** 创建设备清除按钮。 */
- (UIButton *)clearButton {
    if (!_clearButton) {
        _clearButton = [TSDialEditorAppearance button:TSLocalizedString(@"realtime_danmu.action.clear") primary:NO];
        [_clearButton addTarget:self action:@selector(chooseClearScope) forControlEvents:UIControlEventTouchUpInside];
    }
    return _clearButton;
}

/** 创建当前分区的主操作按钮。 */
- (UIButton *)primaryButton {
    if (!_primaryButton) {
        _primaryButton = [TSDialEditorAppearance button:@"" primary:YES];
        [_primaryButton addTarget:self action:@selector(performPrimaryAction) forControlEvents:UIControlEventTouchUpInside];
    }
    return _primaryButton;
}

@end
