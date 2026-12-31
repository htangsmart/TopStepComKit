//
//  TSFileOTASheetVC.m
//  TopStepComKit-Git_Example
//

#import "TSFileOTASheetVC.h"

#import "TSFileOTASession.h"
#import "TSFileOTATheme.h"

@interface TSFileOTASheetVC ()

// 需要确认操作的升级会话。
@property (nonatomic, strong) TSFileOTASession *session;
// 打开弹层时的代次，避免操作影响新任务。
@property (nonatomic, assign) NSUInteger generation;
// 关闭弹层后才执行的确认操作。
@property (nonatomic, copy) dispatch_block_t confirmation;
// 防止连续点击导致重复关闭或多次回调。
@property (nonatomic, assign) BOOL closing;
// 点击空白处只关闭弹层。
@property (nonatomic, strong) UIControl *backdrop;
// 内容过高时整个面板可以滚动。
@property (nonatomic, strong) UIScrollView *sheet;
// 保留底部系统手势区。
@property (nonatomic, strong) NSLayoutConstraint *bottomInset;

@end

@implementation TSFileOTASheetVC

#pragma mark - 生命周期

// 固定本次确认对应的任务，使用透明全屏容器保留原页面。
- (instancetype)initWithKind:(TSFileOTASheetKind)kind
                     session:(TSFileOTASession *)session
                confirmation:(void (^)(void))confirmation {
    self = [super init];
    if (self) {
        _kind = kind;
        _session = session;
        _generation = session.generation;
        _confirmation = [confirmation copy];
        self.modalPresentationStyle = UIModalPresentationOverFullScreen;
    }
    return self;
}

// 遮罩淡入，弹层从底部轻移至目标位置。
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    BOOL reduceMotion = UIAccessibilityIsReduceMotionEnabled();
    [UIView animateWithDuration:reduceMotion ? 0 : 0.18 animations:^{
        self.backdrop.alpha = 1;
    }];
    [UIView animateWithDuration:reduceMotion ? 0 : 0.23 delay:0 options:UIViewAnimationOptionCurveEaseOut
                     animations:^{
        self.sheet.alpha = 1;
        self.sheet.transform = CGAffineTransformIdentity;
    } completion:nil];
}

#pragma mark - 公开方法

// 弹层独占辅助功能焦点。
- (void)initData {
    self.view.backgroundColor = UIColor.clearColor;
    self.view.accessibilityViewIsModal = YES;
}

// 用内容高度决定面板高度，横屏或大字体下限制在屏幕可用区域内。
- (void)setupViews {
    self.backdrop = [[UIControl alloc] init];
    self.backdrop.translatesAutoresizingMaskIntoConstraints = NO;
    self.backdrop.backgroundColor = [TSOTAColor(0x09142C) colorWithAlphaComponent:0.376];
    self.backdrop.alpha = 0;
    self.backdrop.isAccessibilityElement = NO;
    [self.backdrop addTarget:self action:@selector(closeSheet) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:self.backdrop];

    self.sheet = [[UIScrollView alloc] init];
    self.sheet.translatesAutoresizingMaskIntoConstraints = NO;
    self.sheet.backgroundColor = TSOTACardColor();
    self.sheet.layer.cornerRadius = 24;
    self.sheet.layer.maskedCorners = kCALayerMinXMinYCorner | kCALayerMaxXMinYCorner;
    self.sheet.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    self.sheet.alpha = 0;
    if (!UIAccessibilityIsReduceMotionEnabled()) {
        self.sheet.transform = CGAffineTransformMakeTranslation(0, 20);
    }
    [self.view addSubview:self.sheet];

    UIStackView *stack = [self sheetContent];
    [self.sheet addSubview:stack];
    UILayoutGuide *content = self.sheet.contentLayoutGuide;
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    NSLayoutConstraint *preferredHeight = [self.sheet.heightAnchor constraintEqualToAnchor:content.heightAnchor];
    preferredHeight.priority = UILayoutPriorityDefaultHigh - 1;
    self.bottomInset = [content.bottomAnchor constraintEqualToAnchor:stack.bottomAnchor constant:30];
    [NSLayoutConstraint activateConstraints:@[
        [self.backdrop.topAnchor constraintEqualToAnchor:self.view.topAnchor],
        [self.backdrop.bottomAnchor constraintEqualToAnchor:self.view.bottomAnchor],
        [self.backdrop.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
        [self.backdrop.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
        [self.sheet.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
        [self.sheet.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
        [self.sheet.bottomAnchor constraintEqualToAnchor:self.view.bottomAnchor],
        [self.sheet.topAnchor constraintGreaterThanOrEqualToAnchor:safe.topAnchor],
        [self.sheet.heightAnchor constraintLessThanOrEqualToAnchor:self.view.heightAnchor multiplier:0.95],
        preferredHeight,
        [content.widthAnchor constraintEqualToAnchor:self.sheet.frameLayoutGuide.widthAnchor],
        [stack.centerXAnchor constraintEqualToAnchor:content.centerXAnchor],
        [stack.widthAnchor constraintEqualToAnchor:safe.widthAnchor constant:-44],
        [stack.topAnchor constraintEqualToAnchor:content.topAnchor constant:12],
        self.bottomInset
    ]];
}

// 安全区变化只调整最后一个按钮下方的空间。
- (void)layoutViews {
    CGFloat padding = CGRectGetHeight(self.view.bounds) < 700 ? 16 : 30;
    self.bottomInset.constant = MAX(padding, self.view.safeAreaInsets.bottom);
}

// VoiceOver 双指轻擦等同于点按遮罩。
- (BOOL)accessibilityPerformEscape {
    [self closeSheet];
    return YES;
}

#pragma mark - 私有方法

// 标题、图标和操作顺序随弹层类型变化。
- (UIStackView *)sheetContent {
    UIStackView *stack = [[UIStackView alloc] init];
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    stack.axis = UILayoutConstraintAxisVertical;
    stack.alignment = UIStackViewAlignmentCenter;
    stack.spacing = 10;

    UIView *grip = [[UIView alloc] init];
    grip.backgroundColor = TSOTALineColor();
    grip.layer.cornerRadius = 2;
    [stack addArrangedSubview:grip];
    [grip.widthAnchor constraintEqualToConstant:36].active = YES;
    [grip.heightAnchor constraintEqualToConstant:4].active = YES;
    [stack setCustomSpacing:24 afterView:grip];

    UIView *badge = [self iconBadge];
    [stack addArrangedSubview:badge];
    [stack setCustomSpacing:15 afterView:badge];

    BOOL guide = self.kind == TSFileOTASheetKindGuide;
    BOOL leave = self.kind == TSFileOTASheetKindLeave;
    NSString *title = guide ? TSLocalizedString(@"ota.sheet.guide.title") :
        (leave ? TSLocalizedString(@"ota.sheet.leave.title") : TSLocalizedString(@"ota.sheet.cancel.title"));
    UILabel *heading = [self textLabel:title size:20 weight:UIFontWeightSemibold];
    heading.accessibilityTraits |= UIAccessibilityTraitHeader;
    [stack addArrangedSubview:heading];
    [heading.widthAnchor constraintEqualToAnchor:stack.widthAnchor].active = YES;
    if (guide) {
        [stack setCustomSpacing:18 afterView:heading];
        UIView *instructions = [self guideList];
        [stack addArrangedSubview:instructions];
        [instructions.widthAnchor constraintEqualToAnchor:stack.widthAnchor].active = YES;
        [stack setCustomSpacing:24 afterView:instructions];
        [self addButton:TSLocalizedString(@"ota.sheet.guide.done") primary:YES toStack:stack];
    } else {
        UILabel *message = [self textLabel:[self messageText] size:15 weight:UIFontWeightRegular];
        [stack addArrangedSubview:message];
        [message.widthAnchor constraintEqualToAnchor:stack.widthAnchor constant:-4].active = YES;
        [stack setCustomSpacing:21 afterView:message];
        NSString *primary = leave ? TSLocalizedString(@"ota.sheet.leave.confirm") :
                                     TSLocalizedString(@"ota.sheet.cancel.resume");
        NSString *secondary = leave ? TSLocalizedString(@"ota.sheet.leave.stay") :
                                       TSLocalizedString(@"ota.sheet.cancel.confirm");
        [self addButton:primary primary:YES toStack:stack];
        [self addButton:secondary primary:NO toStack:stack];
    }
    return stack;
}

// 对正在取消和仅重新检查的任务分别说明离开后的行为。
- (NSString *)messageText {
    if (self.kind == TSFileOTASheetKindCancel) {
        return TSLocalizedString(@"ota.sheet.cancel.message");
    }
    if (self.session.phase == TSFileOTAPhaseCancelling) {
        return TSLocalizedString(@"ota.sheet.leave.cancelling");
    }
    if (self.session.rechecking) {
        return TSLocalizedString(@"ota.sheet.leave.rechecking");
    }
    return TSLocalizedString(@"ota.sheet.leave.message");
}

// 指引内容采用等宽序号列，多行文字与第一行正文对齐。
- (UIStackView *)guideList {
    NSArray<NSString *> *lines = @[
        TSLocalizedString(@"ota.sheet.guide.package"),
        TSLocalizedString(@"ota.sheet.guide.device"),
        TSLocalizedString(@"ota.sheet.guide.foreground"),
        TSLocalizedString(@"ota.sheet.guide.result")
    ];
    UIStackView *list = [[UIStackView alloc] init];
    list.axis = UILayoutConstraintAxisVertical;
    list.spacing = 9;
    UILabel *firstNumber = nil;
    NSUInteger position = 0;
    for (NSString *line in lines) {
        NSString *number = [NSString stringWithFormat:@"%lu.", (unsigned long)++position];
        UILabel *indexLabel = [self textLabel:number size:14 weight:UIFontWeightRegular];
        indexLabel.numberOfLines = 1;
        UILabel *body = [self textLabel:line size:14 weight:UIFontWeightRegular];
        UIStackView *row = [[UIStackView alloc] initWithArrangedSubviews:@[indexLabel, body]];
        row.alignment = UIStackViewAlignmentFirstBaseline;
        row.spacing = 4;
        [list addArrangedSubview:row];
        // 常规字号为正文留出整行，大字号按最宽的序号统一扩展。
        if (firstNumber) {
            [indexLabel.widthAnchor constraintEqualToAnchor:firstNumber.widthAnchor].active = YES;
        } else {
            firstNumber = indexLabel;
            NSLayoutConstraint *width = [indexLabel.widthAnchor constraintEqualToConstant:18];
            width.priority = UILayoutPriorityRequired - 1;
            width.active = YES;
        }
        [indexLabel setContentCompressionResistancePriority:UILayoutPriorityRequired
                                                   forAxis:UILayoutConstraintAxisHorizontal];
        row.isAccessibilityElement = YES;
        row.accessibilityLabel = [NSString stringWithFormat:@"%@ %@", number, line];
    }
    return list;
}

// 保留原型字号和最小行高，系统字体增大时允许内容换行。
- (UILabel *)textLabel:(NSString *)text size:(CGFloat)size weight:(UIFontWeight)weight {
    UILabel *label = [[UILabel alloc] init];
    UIFont *baseFont = [UIFont systemFontOfSize:size weight:weight];
    label.font = [UIFontMetrics.defaultMetrics scaledFontForFont:baseFont];
    label.adjustsFontForContentSizeCategory = YES;
    label.numberOfLines = 0;
    label.textColor = weight == UIFontWeightRegular ? TSOTASecondaryColor() : TSOTAInkColor();
    label.textAlignment = size == 14 ? NSTextAlignmentNatural : NSTextAlignmentCenter;
    if (weight == UIFontWeightRegular) {
        NSMutableParagraphStyle *style = [[NSMutableParagraphStyle alloc] init];
        style.minimumLineHeight = size == 14 ? 24.5 : 24;
        style.alignment = label.textAlignment;
        label.attributedText = [[NSAttributedString alloc] initWithString:text
                                                               attributes:@{NSParagraphStyleAttributeName: style}];
    } else {
        label.text = text;
    }
    return label;
}

// 按钮内文字按可用宽度完整换行，取消升级仅用次级危险按钮确认。
- (void)addButton:(NSString *)title primary:(BOOL)primary toStack:(UIStackView *)stack {
    BOOL cancel = self.kind == TSFileOTASheetKindCancel;
    BOOL confirms = (self.kind == TSFileOTASheetKindLeave && primary) || (cancel && !primary);
    UIButton *button = [UIButton buttonWithType:UIButtonTypeCustom];
    button.accessibilityLabel = title;
    button.layer.cornerRadius = 26;
    button.backgroundColor = primary ? TSOTAAccentColor() : TSOTABackgroundColor();
    if (primary) {
        button.layer.shadowColor = TSOTAColor(0x003D43).CGColor;
        button.layer.shadowOpacity = 0.11;
        button.layer.shadowRadius = 7;
        button.layer.shadowOffset = CGSizeMake(0, 5);
    }
    SEL action = confirms ? @selector(confirmAction) : @selector(closeSheet);
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    UILabel *label = [self textLabel:title size:17 weight:UIFontWeightSemibold];
    label.translatesAutoresizingMaskIntoConstraints = NO;
    label.isAccessibilityElement = NO;
    label.textColor = primary ? TSOTAOnAccentColor() : (cancel ? TSOTADangerColor() : TSOTAInkColor());
    [button addSubview:label];
    [stack addArrangedSubview:button];
    [NSLayoutConstraint activateConstraints:@[
        [button.widthAnchor constraintEqualToAnchor:stack.widthAnchor],
        [button.heightAnchor constraintGreaterThanOrEqualToConstant:52],
        [label.leadingAnchor constraintEqualToAnchor:button.leadingAnchor constant:14],
        [label.trailingAnchor constraintEqualToAnchor:button.trailingAnchor constant:-14],
        [label.topAnchor constraintEqualToAnchor:button.topAnchor constant:12],
        [label.bottomAnchor constraintEqualToAnchor:button.bottomAnchor constant:-12]
    ]];
}

// 以 24 点图标网格绘制首页、警告和须知，兼容 iOS 12。
- (UIView *)iconBadge {
    BOOL caution = self.kind == TSFileOTASheetKindCancel;
    UIView *badge = [[UIView alloc] init];
    badge.backgroundColor = caution ? [TSOTAColor(0xFF4949) colorWithAlphaComponent:0.094] : TSOTATintColor();
    badge.layer.cornerRadius = 17;
    [badge.widthAnchor constraintEqualToConstant:51].active = YES;
    [badge.heightAnchor constraintEqualToConstant:51].active = YES;

    UIBezierPath *path = [UIBezierPath bezierPath];
    if (self.kind == TSFileOTASheetKindLeave) {
        [path moveToPoint:CGPointMake(3, 10)];
        [path addLineToPoint:CGPointMake(12, 3)];
        [path addLineToPoint:CGPointMake(21, 10)];
        [path addLineToPoint:CGPointMake(21, 20)];
        [path addQuadCurveToPoint:CGPointMake(20, 21) controlPoint:CGPointMake(21, 21)];
        [path addLineToPoint:CGPointMake(15, 21)];
        [path addLineToPoint:CGPointMake(15, 14)];
        [path addLineToPoint:CGPointMake(9, 14)];
        [path addLineToPoint:CGPointMake(9, 21)];
        [path addLineToPoint:CGPointMake(4, 21)];
        [path addQuadCurveToPoint:CGPointMake(3, 20) controlPoint:CGPointMake(3, 21)];
        [path closePath];
    } else if (caution) {
        [path moveToPoint:CGPointMake(10, 4)];
        [path addLineToPoint:CGPointMake(2, 18)];
        [path addQuadCurveToPoint:CGPointMake(3.8, 21) controlPoint:CGPointMake(0.5, 21)];
        [path addLineToPoint:CGPointMake(20.2, 21)];
        [path addQuadCurveToPoint:CGPointMake(22, 18) controlPoint:CGPointMake(23.5, 21)];
        [path addLineToPoint:CGPointMake(14, 4)];
        [path addQuadCurveToPoint:CGPointMake(10, 4) controlPoint:CGPointMake(12, 0.5)];
        [path moveToPoint:CGPointMake(12, 9)];
        [path addLineToPoint:CGPointMake(12, 14)];
        [path moveToPoint:CGPointMake(12, 17)];
        [path addLineToPoint:CGPointMake(12, 17.1)];
    } else {
        [path appendPath:[UIBezierPath bezierPathWithOvalInRect:CGRectMake(2.5, 2.5, 19, 19)]];
        [path moveToPoint:CGPointMake(12, 11)];
        [path addLineToPoint:CGPointMake(12, 16)];
        [path moveToPoint:CGPointMake(12, 7)];
        [path addLineToPoint:CGPointMake(12, 7.4)];
    }
    [path applyTransform:CGAffineTransformMakeScale(26.0 / 24, 26.0 / 24)];
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(26, 26)];
    UIImage *icon = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        path.lineWidth = 1.95;
        path.lineJoinStyle = kCGLineJoinRound;
        path.lineCapStyle = kCGLineCapRound;
        [path stroke];
    }];
    UIImage *templateIcon = [icon imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
    UIImageView *image = [[UIImageView alloc] initWithImage:templateIcon];
    image.frame = CGRectMake(12.5, 12.5, 26, 26);
    image.tintColor = caution ? TSOTADangerColor() : TSOTAAccentColor();
    [badge addSubview:image];
    return badge;
}

// 保留当前任务原状并收起面板。
- (void)closeSheet {
    [self dismissConfirming:NO];
}

// 用户点按确认操作后先移除面板。
- (void)confirmAction {
    [self dismissConfirming:YES];
}

// 确认回调仅在弹层仍可用且原任务仍允许该操作时触发一次。
- (void)dismissConfirming:(BOOL)confirmed {
    if (self.closing || self.isBeingDismissed || !self.presentingViewController) {
        return;
    }
    self.closing = YES;
    self.view.userInteractionEnabled = NO;
    BOOL reduceMotion = UIAccessibilityIsReduceMotionEnabled();
    [UIView animateWithDuration:reduceMotion ? 0 : 0.18 delay:0
                        options:UIViewAnimationOptionBeginFromCurrentState | UIViewAnimationOptionCurveEaseIn
                     animations:^{
        self.backdrop.alpha = 0;
        self.sheet.alpha = 0;
        if (!reduceMotion) {
            self.sheet.transform = CGAffineTransformMakeTranslation(0, 20);
        }
    } completion:^(BOOL finished) {
        if (!self.presentingViewController || self.isBeingDismissed || !self.view.window) {
            return;
        }
        [self dismissViewControllerAnimated:NO completion:^{
            BOOL valid = self.kind == TSFileOTASheetKindCancel ? self.session.canCancel : self.session.isActive;
            if (confirmed && self.confirmation && self.generation == self.session.generation && valid) {
                self.confirmation();
            }
        }];
    }];
}

@end
