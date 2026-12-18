#import "TSCardDeleteConfirmationVC.h"
#import "TSCardPageVC.h"

@interface TSCardDeleteConfirmationVC ()
@property (nonatomic, copy) NSArray<TSECardModel *> *cards;
@property (nonatomic, copy) dispatch_block_t confirm;
@end

@implementation TSCardDeleteConfirmationVC

#pragma mark - 生命周期

// 固定本次确认的卡片快照，避免筛选或设备变化改变确认范围。
- (instancetype)initWithCards:(NSArray<TSECardModel *> *)cards confirm:(dispatch_block_t)confirm {
    self = [super init];
    if (self) {
        _cards = [cards copy];
        _confirm = [confirm copy];
        self.modalPresentationStyle = UIModalPresentationPageSheet;
        if (@available(iOS 15.0, *)) {
            self.sheetPresentationController.detents = @[UISheetPresentationControllerDetent.mediumDetent,
                                                        UISheetPresentationControllerDetent.largeDetent];
            self.sheetPresentationController.prefersGrabberVisible = YES;
        }
    }
    return self;
}

// 名单可滚动，确认和取消始终留在底部。
- (void)setupViews {
    NSString *question = [NSString stringWithFormat:NSLocalizedString(@"ecard.deleteQuestion", nil), (unsigned long)self.cards.count];
    UILabel *heading = [TSCardPageVC labelWithText:question style:UIFontTextStyleTitle2];
    heading.accessibilityTraits |= UIAccessibilityTraitHeader;
    UILabel *hint = [TSCardPageVC labelWithText:NSLocalizedString(@"ecard.deleteHint", nil) style:UIFontTextStyleBody];
    hint.textColor = TSColor_Gray;
    UITableView *table = self.sourceTableview;
    table.allowsSelection = NO;
    table.rowHeight = UITableViewAutomaticDimension;
    table.estimatedRowHeight = 48;
    table.layer.cornerRadius = 12;

    UIButton *remove = [self buttonWithKey:@"ecard.confirmDelete" action:@selector(confirmDeletion)];
    remove.backgroundColor = TSCardPageVC.destructiveColor;
    remove.layer.cornerRadius = 12;
    [remove setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    UIButton *cancel = [self buttonWithKey:@"general.cancel" action:@selector(cancel)];
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[heading, hint, table, remove, cancel]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 8;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.topAnchor constraintEqualToAnchor:safe.topAnchor constant:20],
        [stack.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor constant:-8],
        [stack.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:18],
        [stack.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-18]
    ]];
}

- (void)layoutViews { /* 使用安全区约束。 */ }

#pragma mark - 私有方法

- (UIButton *)buttonWithKey:(NSString *)key action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setTitle:NSLocalizedString(key, nil) forState:UIControlStateNormal];
    button.titleLabel.font = [UIFont preferredFontForTextStyle:UIFontTextStyleHeadline];
    [button.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    return button;
}

- (void)cancel {
    self.confirm = nil;
    [self dismissViewControllerAnimated:YES completion:nil];
}

- (void)confirmDeletion {
    dispatch_block_t confirm = self.confirm;
    self.confirm = nil;
    if (confirm) { [self dismissViewControllerAnimated:YES completion:confirm]; }
}

#pragma mark - UITableViewDataSource

- (CGFloat)tableView:(UITableView *)tableView heightForRowAtIndexPath:(NSIndexPath *)indexPath {
    return UITableViewAutomaticDimension;
}

- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    return self.cards.count;
}

- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    UITableViewCell *cell = [tableView dequeueReusableCellWithIdentifier:@"DeletionTarget"];
    if (!cell) { cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:@"DeletionTarget"]; }
    TSECardModel *card = self.cards[indexPath.row];
    if (@available(iOS 13.0, *)) {
        cell.imageView.image = [UIImage systemImageNamed:[TSCardCatalog symbolForType:card.cardType]];
        cell.imageView.tintColor = self.view.tintColor;
    }
    cell.textLabel.text = [TSCardCatalog titleForCard:card];
    cell.textLabel.numberOfLines = 0;
    cell.detailTextLabel.text = [TSCardCatalog titleForGroup:[TSCardCatalog groupForType:card.cardType]];
    return cell;
}
@end
