//  TSFileOTAVC.m
//  TopStepComKit_Example

#import "TSFileOTAVC.h"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import "TSDeviceCoordinator.h"
#import "TSFileOTAArtworkView.h"
#import "TSFileOTASession.h"
#import "TSFileOTASheetVC.h"
#import "TSFileOTATheme.h"

@interface TSFileOTAVC ()

// 页面只读取共享会话
@property (nonatomic, strong) TSFileOTASession *session;
// 内容滚动区
@property (nonatomic, strong) UIScrollView *scrollView;
// 纵向内容容器
@property (nonatomic, strong) UIStackView *contentStack;
// 手表、进度环或结果图
@property (nonatomic, strong) TSFileOTAArtworkView *artwork;
// 断连或取消时展示最近进度
@property (nonatomic, strong) UILabel *descriptionLabel;
// 活动任务的侧滑确认
@property (nonatomic, strong) UIScreenEdgePanGestureRecognizer *edgeGesture;
// 页面出现前系统侧滑是否可用
@property (nonatomic, assign) BOOL previousPopEnabled;
// 全屏侧滑原状态
@property (nonatomic, assign) BOOL previousContentPopEnabled;
// 只在页面可见时修改导航手势
@property (nonatomic, assign) BOOL controllingNavigation;
// 离开时是否已看到最终结果
@property (nonatomic, assign) BOOL acknowledgeOnExit;
// 打开文件选择器时的连接代次
@property (nonatomic, assign) NSUInteger pickerConnection;
// 当前页面呈现的任务代次
@property (nonatomic, assign) NSUInteger renderedGeneration;

@end

@implementation TSFileOTAVC

#pragma mark - 生命周期

// 接入现有任务，页面重建不重置进度
- (void)initData {
    self.session = TSFileOTASession.sharedInstance;
    self.title = TSLocalizedString(@"ota.page_title");
    self.view.backgroundColor = TSOTABackgroundColor();
}

// 配置滚动区和任务观察者
- (void)setupViews {
    [self configureNavigation];
    self.scrollView = [[UIScrollView alloc] init];
    self.scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    self.scrollView.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    self.scrollView.showsVerticalScrollIndicator = NO;
    [self.view addSubview:self.scrollView];
    self.contentStack = [self verticalStack:@[] spacing:0];
    self.contentStack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.scrollView addSubview:self.contentStack];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    UILayoutGuide *content = self.scrollView.contentLayoutGuide;
    UILayoutGuide *frame = self.scrollView.frameLayoutGuide;
    NSLayoutConstraint *fitsScreen = [self.contentStack.heightAnchor constraintEqualToAnchor:frame.heightAnchor constant:-24];
    fitsScreen.priority = UILayoutPriorityDefaultHigh - 1;
    [NSLayoutConstraint activateConstraints:@[
        fitsScreen,
        [self.scrollView.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [self.scrollView.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [self.scrollView.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [self.scrollView.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [self.contentStack.topAnchor constraintEqualToAnchor:content.topAnchor constant:14],
        [self.contentStack.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-10],
        [self.contentStack.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:16],
        [self.contentStack.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-16],
        [self.contentStack.widthAnchor constraintEqualToAnchor:frame.widthAnchor constant:-32],
        [self.contentStack.heightAnchor constraintGreaterThanOrEqualToAnchor:frame.heightAnchor constant:-24],
    ]];
    self.edgeGesture = [[UIScreenEdgePanGestureRecognizer alloc] initWithTarget:self action:@selector(edgePanned:)];
    self.edgeGesture.edges = UIRectEdgeLeft;
    self.edgeGesture.enabled = NO;
    [self.view addGestureRecognizer:self.edgeGesture];
    [self.scrollView.panGestureRecognizer requireGestureRecognizerToFail:self.edgeGesture];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(sessionChanged:)
                                              name:TSFileOTASessionDidChangeNotification object:self.session];
    [self render];
}

// 约束已由滚动区维护，跳过基类的表格布局
- (void)layoutViews {}

// 记录上个页面的导航设置
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    self.acknowledgeOnExit = NO;
    self.previousPopEnabled = self.navigationController.interactivePopGestureRecognizer.enabled;
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 260000
    if (@available(iOS 26.0, *)) {
        self.previousContentPopEnabled = self.navigationController.interactiveContentPopGestureRecognizer.enabled;
    }
#endif
    self.controllingNavigation = YES;
    [self.session refreshDevice];
    [self updateNavigationGestures];
}

// 返回动画开始时区分主动确认结果和传输途中离页
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    TSFileOTAPhase phase = self.session.phase;
    self.acknowledgeOnExit = self.isMovingFromParentViewController &&
        (phase == TSFileOTAPhaseSuccess || phase == TSFileOTAPhaseFailed || phase == TSFileOTAPhaseCancelled);
    self.controllingNavigation = NO;
    [self updateNavigationGestures];
}

// 交互式返回真正完成后才清除结果
- (void)viewDidDisappear:(BOOL)animated {
    [super viewDidDisappear:animated];
    if (self.acknowledgeOnExit && self.renderedGeneration == self.session.generation) {
        [self.session acknowledge];
    }
}

// 销毁详情不取消底层传输
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

#pragma mark - 私有方法

// 使用页面级外观，避免改变列表导航栏颜色
- (void)configureNavigation {
    if (@available(iOS 13.0, *)) {
        UINavigationBarAppearance *appearance = [[UINavigationBarAppearance alloc] init];
        [appearance configureWithOpaqueBackground];
        appearance.backgroundColor = TSOTABackgroundColor();
        appearance.shadowColor = UIColor.clearColor;
        appearance.titleTextAttributes = @{NSForegroundColorAttributeName: TSOTAInkColor()};
        self.navigationItem.standardAppearance = appearance;
        self.navigationItem.scrollEdgeAppearance = appearance;
        self.navigationItem.compactAppearance = appearance;
    }
    UIButton *back = [UIButton buttonWithType:UIButtonTypeSystem];
    back.frame = CGRectMake(0, 0, 44, 44);
    back.contentHorizontalAlignment = UIControlContentHorizontalAlignmentLeft;
    if (@available(iOS 13.0, *)) {
        [back setImage:[UIImage systemImageNamed:@"chevron.left"] forState:UIControlStateNormal];
    } else {
        [back setTitle:@"‹" forState:UIControlStateNormal];
        back.titleLabel.font = [UIFont systemFontOfSize:34];
    }
    back.accessibilityLabel = TSLocalizedString(@"ota.back");
    back.tintColor = TSOTAAccentColor();
    [back addTarget:self action:@selector(backTapped) forControlEvents:UIControlEventTouchUpInside];
    self.navigationItem.leftBarButtonItem = [[UIBarButtonItem alloc] initWithCustomView:back];
    UIButton *info = [UIButton buttonWithType:UIButtonTypeInfoLight];
    info.frame = CGRectMake(0, 0, 44, 44);
    info.contentHorizontalAlignment = UIControlContentHorizontalAlignmentRight;
    info.accessibilityLabel = TSLocalizedString(@"ota.sheet.guide.title");
    info.tintColor = TSOTAAccentColor();
    [info addTarget:self action:@selector(showGuide) forControlEvents:UIControlEventTouchUpInside];
    self.navigationItem.rightBarButtonItem = [[UIBarButtonItem alloc] initWithCustomView:info];
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 260000
    if (@available(iOS 26.0, *)) {
        self.navigationItem.leftBarButtonItem.hidesSharedBackground = YES;
        self.navigationItem.rightBarButtonItem.hidesSharedBackground = YES;
    }
#endif
}

// 活动任务统一走确认框，离页后立即恢复系统手势
- (void)updateNavigationGestures {
    BOOL confirm = self.controllingNavigation && self.session.isActive;
    self.edgeGesture.enabled = confirm;
    self.navigationController.interactivePopGestureRecognizer.enabled = !confirm && self.previousPopEnabled;
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 260000
    if (@available(iOS 26.0, *)) {
        self.navigationController.interactiveContentPopGestureRecognizer.enabled = !confirm && self.previousContentPopEnabled;
    }
#endif
}

// 返回键与侧滑共用一个出口
- (void)edgePanned:(UIScreenEdgePanGestureRecognizer *)gesture {
    if (gesture.state == UIGestureRecognizerStateEnded && [gesture translationInView:self.view].x > 32) {
        [self backTapped];
    }
}

// 只退出 UI，不中断设备任务
- (void)backTapped {
    if (self.presentedViewController) return;
    if (!self.session.isActive) {
        [self.navigationController popViewControllerAnimated:YES];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self presentSheet:TSFileOTASheetKindLeave confirmation:^{
        [weakSelf.navigationController popViewControllerAnimated:YES];
    }];
}

// 用户再次确认后才发出取消请求
- (void)requestCancel {
    if (!self.session.canCancel) return;
    __weak typeof(self) weakSelf = self;
    [self presentSheet:TSFileOTASheetKindCancel confirmation:^{
        [weakSelf.session cancel];
    }];
}

// 显示升级须知
- (void)showGuide {
    [self presentSheet:TSFileOTASheetKindGuide confirmation:nil];
}

// 弹层关闭时重新校验代次，防止确认过期操作
- (void)presentSheet:(TSFileOTASheetKind)kind confirmation:(void (^)(void))confirmation {
    if (self.presentedViewController) return;
    TSFileOTASheetVC *sheet = [[TSFileOTASheetVC alloc] initWithKind:kind session:self.session confirmation:confirmation];
    [self presentViewController:sheet animated:NO completion:nil];
}

// 由用户主动开始或重试
- (void)startTapped {
    [self.session start];
}

// 条件恢复后仍需确认开始
- (void)recheckTapped {
    [self.session recheck];
}

// 导入文件，拒绝在任务进行中重新选包
- (void)pickFile {
    if (self.session.isActive || self.session.phase == TSFileOTAPhaseBusy || self.presentedViewController) return;
    if (!self.session.isConnected) {
        [self showAlertWithMsg:TSLocalizedString(@"ota.connection_changed")];
        return;
    }
    self.pickerConnection = TSDeviceCoordinator.sharedInstance.snapshot.connectionGeneration;
    UIDocumentPickerViewController *picker;
    if (@available(iOS 14.0, *)) {
        picker = [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[UTTypeData] asCopy:YES];
    } else {
        picker = [[UIDocumentPickerViewController alloc] initWithDocumentTypes:@[@"public.data"] inMode:UIDocumentPickerModeImport];
    }
    picker.delegate = self;
    picker.allowsMultipleSelection = NO;
    picker.modalPresentationStyle = UIModalPresentationFormSheet;
    [self presentViewController:picker animated:YES completion:nil];
}

// 仅进度变化时保留原有视图、滚动位置和动画
- (void)sessionChanged:(NSNotification *)notification {
    if (self.controllingNavigation) [self updateNavigationGestures];
    if ([self.presentedViewController isKindOfClass:TSFileOTASheetVC.class]) {
        TSFileOTASheetVC *sheet = (TSFileOTASheetVC *)self.presentedViewController;
        if ((sheet.kind == TSFileOTASheetKindLeave && !self.session.isActive) ||
            (sheet.kind == TSFileOTASheetKindCancel && !self.session.canCancel)) {
            [sheet dismissViewControllerAnimated:NO completion:nil];
        }
    }
    if (self.session.isActive && self.artwork.phase == self.session.phase && self.artwork.progress != self.session.progress &&
        self.session.progress < 100 &&
        self.renderedGeneration == self.session.generation) {
        self.artwork.progress = self.session.progress;
        self.descriptionLabel.text = [self phaseDescription];
        return;
    }
    [self render];
}

// 阶段切换后重新组织摘要、设备与操作区
- (void)render {
    for (UIView *view in self.contentStack.arrangedSubviews) [view removeFromSuperview];
    BOOL changed = !self.artwork || self.artwork.phase != self.session.phase;
    self.renderedGeneration = self.session.generation;
    UIView *above = [[UIView alloc] init];
    UIView *below = [[UIView alloc] init];
    [self.contentStack addArrangedSubview:above];
    [self.contentStack addArrangedSubview:[self summaryView]];
    [self.contentStack addArrangedSubview:below];
    [above.heightAnchor constraintEqualToAnchor:below.heightAnchor].active = YES;
    [above.heightAnchor constraintGreaterThanOrEqualToConstant:0].active = YES;
    if (self.session.phase != TSFileOTAPhaseSuccess) {
        [self.contentStack setCustomSpacing:26 afterView:below];
        UIView *card = [self detailsCard];
        [self.contentStack addArrangedSubview:card];
        [self.contentStack setCustomSpacing:self.session.isActive ? 20 : 24 afterView:card];
    }
    [self.contentStack addArrangedSubview:[self actionsView]];
    if (changed) [self.scrollView setContentOffset:CGPointZero animated:NO];
}

// 主图、标题、说明和当前步骤
- (UIView *)summaryView {
    TSFileOTAPhase phase = self.session.phase;
    BOOL success = phase == TSFileOTAPhaseSuccess;
    CGFloat height = success ? 246 : (self.session.isTerminal || phase == TSFileOTAPhaseInvalidFile ? 158 : 214);
    if (phase == TSFileOTAPhaseTransferring) height = 234;
    self.artwork = [[TSFileOTAArtworkView alloc] init];
    self.artwork.phase = phase;
    self.artwork.progress = self.session.progress;
    NSLayoutConstraint *preferredHeight = [self.artwork.heightAnchor constraintEqualToConstant:height];
    preferredHeight.priority = UILayoutPriorityDefaultHigh - 2;
    preferredHeight.active = YES;
    [self.artwork.heightAnchor constraintGreaterThanOrEqualToConstant:phase == TSFileOTAPhaseTransferring ? 142 : 108].active = YES;
    UILabel *title = [self label:self.session.statusTitle size:success ? 26 : 22
                            color:success ? TSOTASuccessColor() : TSOTAInkColor()];
    title.font = [UIFont systemFontOfSize:title.font.pointSize weight:UIFontWeightSemibold];
    title.accessibilityTraits |= UIAccessibilityTraitHeader;
    self.descriptionLabel = [self label:[self phaseDescription] size:15 color:TSOTASecondaryColor()];
    UIStackView *stack = [self verticalStack:@[self.artwork, title, self.descriptionLabel] spacing:7];
    [stack setCustomSpacing:15 afterView:self.artwork];
    if (success && self.session.confirmedVersion.length) {
        NSString *before = self.session.currentVersion;
        NSString *version = self.session.confirmedVersion;
        UILabel *label = [self label:version size:16 color:TSOTAInkColor()];
        label.font = [UIFont systemFontOfSize:16 weight:UIFontWeightSemibold];
        if (before.length) {
            NSString *prefix = [NSString stringWithFormat:@"%@   〉  ", before];
            NSMutableAttributedString *text = [[NSMutableAttributedString alloc] initWithString:[prefix stringByAppendingString:version]];
            [text addAttributes:@{NSForegroundColorAttributeName: TSOTASecondaryColor(), NSFontAttributeName: [UIFont systemFontOfSize:16]}
                          range:NSMakeRange(0, prefix.length)];
            label.attributedText = text;
        }
        [stack setCustomSpacing:16 afterView:self.descriptionLabel];
        [stack addArrangedSubview:label];
    }
    if (self.session.isActive && phase != TSFileOTAPhaseCancelling) {
        [stack setCustomSpacing:26 afterView:self.descriptionLabel];
        [stack addArrangedSubview:[self stepsView]];
    }
    return stack;
}

// 成功和失败信息只使用当前设备与本次传输的真实数据
- (NSString *)phaseDescription {
    NSString *lastProgress = self.session.progress >= 0 ?
        [NSString stringWithFormat:TSLocalizedString(@"ota.last_progress"), (long)self.session.progress] : @"";
    switch (self.session.phase) {
        case TSFileOTAPhaseIdle: return TSLocalizedString(@"ota.desc.idle");
        case TSFileOTAPhaseReady: return TSLocalizedString(@"ota.desc.ready");
        case TSFileOTAPhaseChecking: return TSLocalizedString(@"ota.desc.checking");
        case TSFileOTAPhaseTransferring: return TSLocalizedString(@"ota.desc.transfer");
        case TSFileOTAPhaseWaiting: return TSLocalizedString(@"ota.desc.waiting");
        case TSFileOTAPhaseReconnecting: return [lastProgress stringByAppendingString:TSLocalizedString(@"ota.desc.lost")];
        case TSFileOTAPhaseCancelling: return [lastProgress stringByAppendingString:TSLocalizedString(@"ota.desc.cancelling")];
        case TSFileOTAPhaseSuccess:
            return [NSString stringWithFormat:TSLocalizedString(@"ota.desc.success"), self.session.deviceName ?: TSLocalizedString(@"ota.device")];
        case TSFileOTAPhaseCancelled: return TSLocalizedString(@"ota.desc.cancelled");
        case TSFileOTAPhaseBusy: return TSLocalizedString(@"ota.desc.busy");
        case TSFileOTAPhaseLowBattery: return TSLocalizedString(@"ota.desc.low");
        case TSFileOTAPhaseInvalidFile:
        case TSFileOTAPhaseFailed: return [lastProgress stringByAppendingString:self.session.failureReason ?: @""];
    }
}

// 三步进度条，节点与等宽文案对齐
- (UIView *)stepsView {
    NSArray *steps = @[TSLocalizedString(@"ota.step.check"), TSLocalizedString(@"ota.step.send"), TSLocalizedString(@"ota.step.confirm")];
    NSInteger index = self.session.phase == TSFileOTAPhaseChecking ? 0 : (self.session.progress == 100 ? 2 : 1);
    UIStackView *row = [[UIStackView alloc] init];
    row.distribution = UIStackViewDistributionFillEqually;
    row.alignment = UIStackViewAlignmentTop;
    UIView *previous = nil;
    for (NSInteger i = 0; i < steps.count; i++) {
        BOOL current = i == index;
        UIView *dot = [self circleWithDiameter:18 color:i <= index ? TSOTAAccentColor() : TSOTALineColor()];
        if (i < index) {
            [self centerView:[self label:@"✓" size:12 color:TSOTAOnAccentColor()] inView:dot];
        } else {
            [self centerView:[self circleWithDiameter:14 color:TSOTABackgroundColor()] inView:dot];
            if (current) [self centerView:[self circleWithDiameter:9 color:TSOTAAccentColor()] inView:dot];
        }
        UILabel *caption = [self label:steps[i] size:12 color:current ? TSOTAAccentColor() : TSOTASecondaryColor()];
        if (current) {
            caption.font = [UIFont systemFontOfSize:12 weight:UIFontWeightSemibold];
            caption.accessibilityTraits |= UIAccessibilityTraitSelected;
        }
        UIStackView *item = [self verticalStack:@[dot, caption] spacing:8];
        item.alignment = UIStackViewAlignmentCenter;
        [row addArrangedSubview:item];
        if (previous) {
            UIView *line = [[UIView alloc] init];
            line.translatesAutoresizingMaskIntoConstraints = NO;
            line.backgroundColor = i <= index ? TSOTAAccentColor() : TSOTALineColor();
            [row addSubview:line];
            [NSLayoutConstraint activateConstraints:@[
                [line.leadingAnchor constraintEqualToAnchor:previous.trailingAnchor constant:5],
                [line.trailingAnchor constraintEqualToAnchor:dot.leadingAnchor constant:-5],
                [line.centerYAnchor constraintEqualToAnchor:dot.centerYAnchor],
                [line.heightAnchor constraintEqualToConstant:2],
            ]];
        }
        previous = dot;
    }
    return row;
}

// 设备和文件组成同一张信息卡
- (UIView *)detailsCard {
    UIView *card = [[UIView alloc] init];
    card.backgroundColor = TSOTACardColor();
    card.layer.cornerRadius = 12;
    card.layer.shadowColor = UIColor.blackColor.CGColor;
    card.layer.shadowOffset = CGSizeMake(0, 2);
    card.layer.shadowOpacity = 0.05;
    card.layer.shadowRadius = 4;
    UIStackView *rows = [self verticalStack:@[[self detailRowForFile:NO]] spacing:0];
    rows.translatesAutoresizingMaskIntoConstraints = NO;
    [card addSubview:rows];
    [NSLayoutConstraint activateConstraints:@[
        [rows.topAnchor constraintEqualToAnchor:card.topAnchor],
        [rows.bottomAnchor constraintEqualToAnchor:card.bottomAnchor],
        [rows.leadingAnchor constraintEqualToAnchor:card.leadingAnchor constant:16],
        [rows.trailingAnchor constraintEqualToAnchor:card.trailingAnchor constant:-16],
    ]];
    if (self.session.fileURL) {
        UIView *file = [self detailRowForFile:YES];
        [rows addArrangedSubview:file];
        UIView *line = [[UIView alloc] init];
        line.backgroundColor = TSOTALineColor();
        line.translatesAutoresizingMaskIntoConstraints = NO;
        [file addSubview:line];
        [NSLayoutConstraint activateConstraints:@[
            [line.leadingAnchor constraintEqualToAnchor:file.leadingAnchor constant:48],
            [line.trailingAnchor constraintEqualToAnchor:file.trailingAnchor],
            [line.topAnchor constraintEqualToAnchor:file.topAnchor],
            [line.heightAnchor constraintEqualToConstant:1 / UIScreen.mainScreen.scale],
        ]];
    }
    return card;
}

// 设备名称、固件文件名优先换行，右侧按钮保持完整
- (UIView *)detailRowForFile:(BOOL)isFile {
    NSString *title = isFile ? self.session.fileURL.lastPathComponent : self.session.deviceName;
    UILabel *name = [self label:title.length ? title : TSLocalizedString(@"ota.device") size:15 color:TSOTAInkColor()];
    name.font = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
    name.textAlignment = NSTextAlignmentNatural;
    name.lineBreakMode = isFile ? NSLineBreakByCharWrapping : NSLineBreakByWordWrapping;
    UIView *badge = [self badgeForFile:isFile];
    UIStackView *labels = [self verticalStack:@[name] spacing:5];
    UIStackView *row = [[UIStackView alloc] initWithArrangedSubviews:@[badge, labels]];
    row.spacing = 12;
    row.alignment = UIStackViewAlignmentCenter;
    row.layoutMarginsRelativeArrangement = YES;
    row.layoutMargins = UIEdgeInsetsMake(10, 0, 10, 0);
    [row.heightAnchor constraintGreaterThanOrEqualToConstant:74].active = YES;
    UIView *side;
    if (isFile) {
        UILabel *size = [self label:self.session.fileSize size:13 color:TSOTASecondaryColor()];
        size.textAlignment = NSTextAlignmentNatural;
        [labels addArrangedSubview:size];
        if (self.session.phase == TSFileOTAPhaseReady) {
            UIButton *change = [self link:TSLocalizedString(@"ota.change") action:@selector(pickFile) color:TSOTAAccentColor()];
            [change setContentHuggingPriority:UILayoutPriorityDefaultHigh forAxis:UILayoutConstraintAxisHorizontal];
            change.enabled = self.session.isConnected;
            [change.widthAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
            side = change;
        }
    } else {
        NSString *version = self.session.currentVersion;
        NSString *details = version.length ? [NSString stringWithFormat:TSLocalizedString(@"ota.version"), version] : @"";
        BOOL hasBattery = self.session.isConnected && self.session.batteryPercentage;
        if (details.length || hasBattery) {
            UIStackView *metadata = [[UIStackView alloc] init];
            metadata.spacing = 4;
            metadata.alignment = UIStackViewAlignmentCenter;
            if (details.length) {
                NSString *text = hasBattery ? [details stringByAppendingString:@" ·"] : details;
                UILabel *versionLabel = [self label:text size:13 color:TSOTASecondaryColor()];
                versionLabel.textAlignment = NSTextAlignmentNatural;
                [metadata addArrangedSubview:versionLabel];
            }
            if (hasBattery) {
                NSInteger level = (self.session.batteryPercentage.integerValue + 12) / 25 * 25;
                NSString *symbol = [NSString stringWithFormat:@"battery.%ld", (long)level];
                UIView *icon = [self icon:symbol size:12 color:TSOTASecondaryColor()];
                [icon.widthAnchor constraintEqualToConstant:16].active = YES;
                [metadata addArrangedSubview:icon];
                NSString *percentage = [NSString stringWithFormat:@"%@%%", self.session.batteryPercentage];
                UILabel *charge = [self label:percentage size:13 color:TSOTASecondaryColor()];
                [charge setContentCompressionResistancePriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
                [metadata addArrangedSubview:charge];
            }
            [metadata addArrangedSubview:[[UIView alloc] init]];
            [labels addArrangedSubview:metadata];
        }
        BOOL connected = self.session.isConnected;
        NSString *state = connected ? TSLocalizedString(@"ota.connected") :
            (self.session.phase == TSFileOTAPhaseReconnecting ? TSLocalizedString(@"ota.reconnecting") : TSLocalizedString(@"ota.offline"));
        UILabel *status = [self label:state size:12 color:connected ? TSOTASuccessColor() : TSOTASecondaryColor()];
        [status setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
        [status setContentCompressionResistancePriority:UILayoutPriorityDefaultHigh + 1 forAxis:UILayoutConstraintAxisHorizontal];
        if (connected) {
            UIStackView *online = [[UIStackView alloc] initWithArrangedSubviews:@[[self circleWithDiameter:6 color:TSOTASuccessColor()], status]];
            online.spacing = 5;
            online.alignment = UIStackViewAlignmentCenter;
            side = online;
        } else {
            side = status;
        }
    }
    if (side) {
        [side setContentCompressionResistancePriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
        [row addArrangedSubview:side];
        [side.widthAnchor constraintLessThanOrEqualToAnchor:row.widthAnchor multiplier:0.4].active = YES;
    }
    return row;
}

// 传输时在设备行保留手表缩略图
- (UIView *)badgeForFile:(BOOL)isFile {
    BOOL thumbnail = !isFile && self.session.phase == TSFileOTAPhaseTransferring;
    UIView *badge;
    if (thumbnail) {
        badge = [[TSFileOTAArtworkView alloc] init];
    } else {
        badge = [[UIView alloc] init];
        badge.backgroundColor = TSOTATintColor();
        badge.layer.cornerRadius = 10;
        [self centerView:[self icon:isFile ? @"doc.text" : @"applewatch" size:18 color:TSOTAAccentColor()] inView:badge];
    }
    [badge.widthAnchor constraintEqualToConstant:36].active = YES;
    [badge.heightAnchor constraintEqualToConstant:thumbnail ? 48 : 36].active = YES;
    return badge;
}

// 当前阶段仅提供有效操作，进行中禁止重复选包
- (UIView *)actionsView {
    UIStackView *actions = [self verticalStack:@[] spacing:8];
    TSFileOTAPhase phase = self.session.phase;
    if (self.session.isActive) {
        if (self.session.cancellationDeclined) {
            NSString *message = TSLocalizedString(@"ota.cancel_refused");
            if (self.session.failureReason.length) message = [message stringByAppendingFormat:@" %@", self.session.failureReason];
            [actions addArrangedSubview:[self label:message size:14 color:TSOTAWarningColor()]];
        }
        NSString *note = TSLocalizedString(@"ota.note.transfer");
        if (phase == TSFileOTAPhaseChecking) {
            note = self.session.rechecking ? TSLocalizedString(@"ota.note.recheck") : TSLocalizedString(@"ota.note.check");
        } else if (phase == TSFileOTAPhaseWaiting) {
            note = TSLocalizedString(@"ota.note.waiting");
        } else if (phase == TSFileOTAPhaseReconnecting) {
            note = self.session.managesReconnect ? TSLocalizedString(@"ota.note.auto_reconnect") : TSLocalizedString(@"ota.note.lost");
        } else if (phase == TSFileOTAPhaseCancelling) {
            note = TSLocalizedString(@"ota.note.cancelling");
        }
        [actions addArrangedSubview:[self label:note size:13 color:TSOTASecondaryColor()]];
        if (self.session.canCancel) {
            [actions addArrangedSubview:[self link:TSLocalizedString(@"ota.cancel_upgrade") action:@selector(requestCancel) color:TSOTADangerColor()]];
        } else {
            UIView *space = [[UIView alloc] init];
            [space.heightAnchor constraintEqualToConstant:44].active = YES;
            [actions addArrangedSubview:space];
        }
        return actions;
    }
    NSString *note;
    NSString *title;
    SEL action = @selector(pickFile);
    switch (phase) {
        case TSFileOTAPhaseReady: {
            [actions addArrangedSubview:[self tip:TSLocalizedString(@"ota.tip.version") icon:@"info.circle" warning:YES]];
            [actions addArrangedSubview:[self tip:TSLocalizedString(@"ota.tip.battery") icon:@"battery.75" warning:NO]];
            UIView *tip = [self tip:TSLocalizedString(@"ota.tip.near") icon:@"info.circle" warning:NO];
            [actions addArrangedSubview:tip];
            [actions setCustomSpacing:24 afterView:tip];
            title = TSLocalizedString(@"ota.start");
            action = @selector(startTapped);
            break;
        }
        case TSFileOTAPhaseSuccess:
            title = TSLocalizedString(@"ota.done");
            action = @selector(backTapped);
            break;
        case TSFileOTAPhaseFailed:
            note = TSLocalizedString(@"ota.note.failed");
            title = TSLocalizedString(@"ota.retry");
            action = @selector(startTapped);
            break;
        case TSFileOTAPhaseCancelled:
            title = TSLocalizedString(@"ota.restart");
            action = @selector(startTapped);
            break;
        case TSFileOTAPhaseBusy:
        case TSFileOTAPhaseLowBattery:
            if (phase == TSFileOTAPhaseBusy) note = TSLocalizedString(@"ota.note.busy");
            title = TSLocalizedString(@"ota.recheck");
            action = @selector(recheckTapped);
            break;
        default:
            note = TSLocalizedString(@"ota.formats");
            title = phase == TSFileOTAPhaseInvalidFile ? TSLocalizedString(@"ota.reselect") : TSLocalizedString(@"ota.select");
            break;
    }
    BOOL needsConnection = phase != TSFileOTAPhaseSuccess && !self.session.isConnected;
    if (needsConnection) note = TSLocalizedString(@"ota.connection_changed");
    if (note.length) {
        UILabel *message = [self label:note size:14 color:TSOTASecondaryColor()];
        [actions addArrangedSubview:message];
        [actions setCustomSpacing:14 afterView:message];
    }
    UIButton *primary = [self link:title action:action color:TSOTAOnAccentColor()];
    primary.enabled = !needsConnection;
    primary.alpha = needsConnection ? 0.5 : 1;
    primary.backgroundColor = TSOTAAccentColor();
    primary.titleLabel.font = [UIFont systemFontOfSize:17 weight:UIFontWeightSemibold];
    primary.layer.cornerRadius = 26;
    primary.layer.shadowOpacity = 0.08;
    primary.layer.shadowRadius = 5;
    primary.layer.shadowOffset = CGSizeMake(0, 3);
    [primary.heightAnchor constraintEqualToConstant:52].active = YES;
    if (action == @selector(pickFile)) {
        if (@available(iOS 13.0, *)) {
            [primary setImage:[UIImage systemImageNamed:@"folder"] forState:UIControlStateNormal];
            [primary setTitle:[@"  " stringByAppendingString:title] forState:UIControlStateNormal];
        }
    }
    [actions addArrangedSubview:primary];
    if (phase == TSFileOTAPhaseFailed || phase == TSFileOTAPhaseCancelled || phase == TSFileOTAPhaseLowBattery) {
        UIButton *again = [self link:TSLocalizedString(@"ota.reselect") action:@selector(pickFile) color:TSOTAAccentColor()];
        again.enabled = !needsConnection;
        [again.heightAnchor constraintEqualToConstant:52].active = YES;
        again.layer.cornerRadius = 26;
        again.layer.borderWidth = 1;
        again.layer.borderColor = TSOTALineColor().CGColor;
        [actions addArrangedSubview:again];
    }
    return actions;
}

// 升级条件和风险提示行
- (UIView *)tip:(NSString *)message icon:(NSString *)symbol warning:(BOOL)warning {
    UILabel *label = [self label:message size:13 color:warning ? TSOTAWarningColor() : TSOTASecondaryColor()];
    label.textAlignment = NSTextAlignmentNatural;
    UIView *icon = [self icon:symbol size:16 color:warning ? TSOTAWarningColor() : TSOTAAccentColor()];
    [icon.widthAnchor constraintEqualToConstant:18].active = YES;
    UIStackView *row = [[UIStackView alloc] initWithArrangedSubviews:@[icon, label]];
    row.spacing = 8;
    row.alignment = UIStackViewAlignmentCenter;
    [row.heightAnchor constraintGreaterThanOrEqualToConstant:21].active = YES;
    return row;
}

// 图标使用系统矢量符号，旧系统使用文本替代
- (UIView *)icon:(NSString *)symbol size:(CGFloat)size color:(UIColor *)color {
    if (@available(iOS 13.0, *)) {
        UIImage *image = [UIImage systemImageNamed:symbol withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:size]];
        if (image) {
            UIImageView *view = [[UIImageView alloc] initWithImage:image];
            view.contentMode = UIViewContentModeScaleAspectFit;
            view.tintColor = color;
            return view;
        }
    }
    return [self label:[symbol isEqualToString:@"applewatch"] ? @"⌚︎" : @"ⓘ" size:size color:color];
}

// 统一操作按钮点击范围
- (UIButton *)link:(NSString *)title action:(SEL)action color:(UIColor *)color {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    button.tintColor = color;
    [button setTitle:title forState:UIControlStateNormal];
    [button setTitleColor:color forState:UIControlStateNormal];
    button.titleLabel.font = [UIFont systemFontOfSize:15 weight:UIFontWeightMedium];
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [button.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    return button;
}

// 允许文案在小屏上自然换行
- (UILabel *)label:(NSString *)text size:(CGFloat)size color:(UIColor *)color {
    UILabel *label = [[UILabel alloc] init];
    label.text = text;
    label.textColor = color;
    label.font = [UIFont systemFontOfSize:size];
    label.numberOfLines = 0;
    label.textAlignment = NSTextAlignmentCenter;
    [label setContentCompressionResistancePriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisVertical];
    return label;
}

// 纵向自适应排版
- (UIStackView *)verticalStack:(NSArray<UIView *> *)views spacing:(CGFloat)spacing {
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:views];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = spacing;
    return stack;
}

// 绘制步骤节点和连接标识
- (UIView *)circleWithDiameter:(CGFloat)diameter color:(UIColor *)color {
    UIView *circle = [[UIView alloc] init];
    circle.layer.cornerRadius = diameter / 2;
    circle.backgroundColor = color;
    [circle.widthAnchor constraintEqualToConstant:diameter].active = YES;
    [circle.heightAnchor constraintEqualToConstant:diameter].active = YES;
    return circle;
}

// 将状态图标居中
- (void)centerView:(UIView *)view inView:(UIView *)container {
    view.translatesAutoresizingMaskIntoConstraints = NO;
    [container addSubview:view];
    [view.centerXAnchor constraintEqualToAnchor:container.centerXAnchor].active = YES;
    [view.centerYAnchor constraintEqualToAnchor:container.centerYAnchor].active = YES;
}

#pragma mark - UIDocumentPickerDelegate

// 选包期间发生断连或切换设备时不使用旧选择
- (void)documentPicker:(UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls {
    if (!self.session.isConnected || self.pickerConnection != TSDeviceCoordinator.sharedInstance.snapshot.connectionGeneration) {
        [self showAlertWithMsg:TSLocalizedString(@"ota.connection_changed")];
    } else if (urls.firstObject) {
        [self.session selectFileURL:urls.firstObject];
    } else {
        [self showAlertWithMsg:TSLocalizedString(@"ota.no_file")];
    }
}

@end
