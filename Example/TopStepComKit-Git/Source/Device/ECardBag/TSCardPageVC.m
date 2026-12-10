#import "TSCardPageVC.h"

@interface TSCardPageVC ()
@property (nonatomic, strong, readwrite) UIStackView *contentStack;
@property (nonatomic, strong, readwrite) UIScrollView *scrollView;
@property (nonatomic, strong, readwrite) UIButton *primaryButton;
@property (nonatomic, strong) NSLayoutConstraint *footerBottom;
@end

@implementation TSCardPageVC

#pragma mark - 生命周期

- (void)setupViews {
    self.view.tintColor = TSAdaptiveColor(TSCardPageVC.accentColor, TSColor_Success);
    self.view.backgroundColor =
        TSAdaptiveColor([UIColor colorWithRed:.98 green:.984 blue:.969 alpha:1], UIColor.blackColor);
    if (@available(iOS 13.0, *)) {
        // 栏背景与页面一致，滚动至顶部时返回键仍有足够对比度。
        UINavigationBarAppearance *bar = [UINavigationBarAppearance new];
        [bar configureWithOpaqueBackground];
        bar.backgroundColor = self.view.backgroundColor;
        bar.shadowColor = UIColor.clearColor;
        NSDictionary *buttonText = @{ NSForegroundColorAttributeName : self.view.tintColor };
        bar.buttonAppearance.normal.titleTextAttributes = buttonText;
        bar.backButtonAppearance.normal.titleTextAttributes = buttonText;
        self.navigationItem.standardAppearance = bar;
        self.navigationItem.scrollEdgeAppearance = bar;
    }
    self.scrollView = [UIScrollView new];
    self.scrollView.keyboardDismissMode = UIScrollViewKeyboardDismissModeInteractive;
    self.contentStack = [UIStackView new];
    self.contentStack.axis = UILayoutConstraintAxisVertical;
    self.contentStack.spacing = 14;
    self.primaryButton = [UIButton buttonWithType:UIButtonTypeSystem];
    self.primaryButton.backgroundColor = TSCardPageVC.accentColor;
    self.primaryButton.layer.cornerRadius = 14;
    self.primaryButton.titleLabel.font = [UIFont preferredFontForTextStyle:UIFontTextStyleHeadline];
    self.primaryButton.titleLabel.adjustsFontForContentSizeCategory = YES;
    [self.primaryButton setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    [self.primaryButton setTitleColor:[UIColor colorWithWhite:1 alpha:.5] forState:UIControlStateDisabled];
    [self.view addSubview:self.scrollView];
    [self.scrollView addSubview:self.contentStack];
    [self.view addSubview:self.primaryButton];
    for (UIView *view in @[ self.scrollView, self.contentStack, self.primaryButton ]) {
        view.translatesAutoresizingMaskIntoConstraints = NO;
    }
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    UILayoutGuide *content = self.scrollView.contentLayoutGuide;
    self.footerBottom = [self.primaryButton.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor constant:-8];
    if (@available(iOS 15.0, *)) {
        self.footerBottom.active = NO;
        NSLayoutConstraint *keyboard =
            [self.primaryButton.bottomAnchor constraintLessThanOrEqualToAnchor:self.view.keyboardLayoutGuide.topAnchor
                                                                      constant:-8];
        keyboard.active = YES;
        self.footerBottom.priority = UILayoutPriorityDefaultHigh;
    } else {
        [NSNotificationCenter.defaultCenter addObserver:self
                                               selector:@selector(keyboardChanged:)
                                                   name:UIKeyboardWillChangeFrameNotification
                                                 object:nil];
    }
    [NSLayoutConstraint activateConstraints:@[
        [self.scrollView.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [self.scrollView.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [self.scrollView.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [self.scrollView.bottomAnchor constraintEqualToAnchor:self.primaryButton.topAnchor constant:-8],
        [self.contentStack.topAnchor constraintEqualToAnchor:content.topAnchor constant:8],
        [self.contentStack.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-16],
        [self.contentStack.leadingAnchor constraintEqualToAnchor:content.leadingAnchor constant:20],
        [self.contentStack.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],
        [self.contentStack.widthAnchor constraintEqualToAnchor:self.scrollView.frameLayoutGuide.widthAnchor
                                                      constant:-40],
        [self.primaryButton.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:20],
        [self.primaryButton.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-20],
        [self.primaryButton.heightAnchor constraintGreaterThanOrEqualToConstant:48], self.footerBottom
    ]];
}

- (void)layoutViews {
    // 此系列页面由 Auto Layout 和键盘布局指引驱动，无需基类的表格布局。
}

- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

#pragma mark - 公开方法

+ (UIColor *)accentColor {
    return [UIColor colorWithRed:.126 green:.31 blue:.227 alpha:1];
}

// 与列表编辑按钮和确认按钮共用同一危险操作色。
+ (UIColor *)destructiveColor {
    return [UIColor colorWithRed:174 / 255.0 green:48 / 255.0 blue:43 / 255.0 alpha:1];
}

+ (UILabel *)labelWithText:(NSString *)text style:(UIFontTextStyle)style {
    UILabel *label = [UILabel new];
    label.text = text;
    label.font = [UIFont preferredFontForTextStyle:style];
    label.adjustsFontForContentSizeCategory = YES;
    label.numberOfLines = 0;
    return label;
}

+ (UIView *)tileForType:(TSECardType)type {
    TSCardGroup group = [TSCardCatalog groupForType:type];
    UIColor *tint = group == TSCardGroupBusiness ? TSColor_Purple : TSCardPageVC.accentColor;
    if (group == TSCardGroupTitan) {
        tint = [UIColor colorWithRed:.59 green:.39 blue:.14 alpha:1];
    }
    if (type == TSECardTypeAlipay) {
        tint = TSColor_Primary;
    }
    UIView *tile = [UIView new];
    tile.layer.cornerRadius = 12;
    tile.backgroundColor = [tint colorWithAlphaComponent:.13];
    if (@available(iOS 13.0, *)) {
        UIImageView *symbol =
            [[UIImageView alloc] initWithImage:[UIImage systemImageNamed:[TSCardCatalog symbolForType:type]]];
        symbol.tintColor = tint;
        symbol.contentMode = UIViewContentModeScaleAspectFit;
        symbol.frame = CGRectMake(9, 9, 22, 22);
        [tile addSubview:symbol];
    }
    [NSLayoutConstraint activateConstraints:@[
        [tile.widthAnchor constraintEqualToConstant:40], [tile.heightAnchor constraintEqualToConstant:40]
    ]];
    return tile;
}

- (void)setPrimaryTitle:(NSString *)title action:(SEL)action {
    [self.primaryButton setTitle:title forState:UIControlStateNormal];
    [self.primaryButton removeTarget:self action:NULL forControlEvents:UIControlEventTouchUpInside];
    [self.primaryButton addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
}

- (void)resetContent {
    for (UIView *view in self.contentStack.arrangedSubviews) {
        [view removeFromSuperview];
    }
}

#pragma mark - 私有方法

// 旧系统将键盘的屏幕坐标换算为当前页面下边距。
- (void)keyboardChanged:(NSNotification *)notice {
    CGRect keyboard = [self.view convertRect:[notice.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue] fromView:nil];
    CGFloat overlap =
        MAX(0, CGRectGetMaxY(self.view.bounds) - CGRectGetMinY(keyboard) - self.view.safeAreaInsets.bottom);
    self.footerBottom.constant = -8 - overlap;
    [self.view layoutIfNeeded];
}
@end
