#import "TSCardTypePickerVC.h"
#import "TSCardPageVC.h"

@interface TSCardTypePickerVC ()
@property (nonatomic, strong) TSCardSession *session;
@property (nonatomic, assign) TSCardGroup group;
@property (nonatomic, copy) NSArray<NSNumber *> *groups;
@property (nonatomic, copy) NSArray<NSNumber *> *types;
@property (nonatomic, strong) UISegmentedControl *segments;
@property (nonatomic, strong) UILabel *countLabel;
@end

@implementation TSCardTypePickerVC

#pragma mark - 生命周期

- (instancetype)initWithSession:(TSCardSession *)session {
    self = [super init];
    if (self) {
        _session = session;
        NSMutableArray *groups = [NSMutableArray array];
        for (NSNumber *key in session.groups) {
            if (!session.usesReportedSlots || ![session failedToReadGroup:key.integerValue]) {
                [groups addObject:key];
            }
        }
        if (groups.count > 1) {
            [groups insertObject:@(TSCardGroupAll) atIndex:0];
        }
        _groups = [groups copy];
        _group = _groups.firstObject.integerValue;
        self.modalPresentationStyle = UIModalPresentationPageSheet;
        if (@available(iOS 15.0, *)) {
            self.sheetPresentationController.prefersGrabberVisible = YES;
            self.sheetPresentationController.prefersScrollingExpandsWhenScrolledToEdge = NO;
            if (@available(iOS 16.0, *)) {
                __weak typeof(self) weakSelf = self;
                UISheetPresentationControllerDetent *height = [UISheetPresentationControllerDetent
                    customDetentWithIdentifier:@"cardTypes"
                                      resolver:^CGFloat(
                                          id<UISheetPresentationControllerDetentResolutionContext> context) {
                                          CGFloat rowsHeight =
                                              [weakSelf.session typesForGroup:weakSelf.group].count * 48;
                                          return MIN(context.maximumDetentValue * .85, 170 + rowsHeight);
                                      }];
                self.sheetPresentationController.detents = @[ height, UISheetPresentationControllerDetent.largeDetent ];
            } else {
                self.sheetPresentationController.detents = @[
                    UISheetPresentationControllerDetent.mediumDetent, UISheetPresentationControllerDetent.largeDetent
                ];
            }
        }
    }
    return self;
}

- (void)setupViews {
    self.view.tintColor = TSAdaptiveColor(TSCardPageVC.accentColor, TSColor_Success);
    UILabel *title = [TSCardPageVC labelWithText:NSLocalizedString(@"ecard.add", nil) style:UIFontTextStyleTitle2];
    UIButton *close = [UIButton buttonWithType:UIButtonTypeSystem];
    [close setTitle:@"×" forState:UIControlStateNormal];
    close.titleLabel.font = [UIFont systemFontOfSize:26];
    close.accessibilityLabel = NSLocalizedString(@"general.cancel", nil);
    [close addTarget:self action:@selector(closeSheet) forControlEvents:UIControlEventTouchUpInside];
    [close.widthAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [close.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    UIStackView *header = [[UIStackView alloc] initWithArrangedSubviews:@[ title, close ]];
    NSMutableArray *titles = [NSMutableArray array];
    for (NSNumber *group in self.groups) {
        [titles addObject:[TSCardCatalog titleForGroup:group.integerValue]];
    }
    self.segments = [[UISegmentedControl alloc] initWithItems:titles];
    self.segments.selectedSegmentIndex = [self.groups indexOfObject:@(self.group)];
    [self.segments.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [self.segments addTarget:self action:@selector(groupChanged) forControlEvents:UIControlEventValueChanged];
    self.countLabel = [TSCardPageVC labelWithText:nil style:UIFontTextStyleFootnote];
    self.countLabel.textColor = TSColor_Gray;
    UIStackView *stack = [[UIStackView alloc]
        initWithArrangedSubviews:@[ header, self.segments, self.countLabel, self.sourceTableview ]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 10;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    self.sourceTableview.layer.cornerRadius = 16;
    self.sourceTableview.rowHeight = UITableViewAutomaticDimension;
    self.sourceTableview.estimatedRowHeight = 48;
    self.sourceTableview.showsVerticalScrollIndicator = YES;
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.topAnchor constraintEqualToAnchor:safe.topAnchor constant:18],
        [stack.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor constant:-12],
        [stack.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:18],
        [stack.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-18]
    ]];
    [self groupChanged];
}

- (void)layoutViews { /* 标题和分类固定，只有下方表格滚动。 */
}

#pragma mark - 私有方法

- (void)groupChanged {
    if (self.segments.selectedSegmentIndex == UISegmentedControlNoSegment) {
        return;
    }
    self.group = self.groups[self.segments.selectedSegmentIndex].integerValue;
    self.types = [self.session typesForGroup:self.group];
    NSString *key = self.session.usesReportedSlots
                        ? @"ecard.slotCount"
                        : (self.group == TSCardGroupTitan ? @"ecard.titanCount" : @"ecard.typeCount");
    self.countLabel.text = [NSString stringWithFormat:NSLocalizedString(key, nil), (unsigned long)self.types.count];
    [self.sourceTableview reloadData];
    [self.sourceTableview setContentOffset:CGPointZero animated:NO];
    if (@available(iOS 16.0, *)) {
        [self.sheetPresentationController invalidateDetents];
    }
}

- (void)closeSheet {
    [self dismissViewControllerAnimated:YES completion:nil];
}

#pragma mark - UITableViewDataSource / UITableViewDelegate

- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section {
    return self.types.count;
}

- (CGFloat)tableView:(UITableView *)tableView heightForRowAtIndexPath:(NSIndexPath *)indexPath {
    return UITableViewAutomaticDimension;
}

- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)indexPath {
    UITableViewCell *cell = [tableView dequeueReusableCellWithIdentifier:@"CardType"];
    if (!cell) {
        cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleValue1 reuseIdentifier:@"CardType"];
    }
    TSECardType type = self.types[indexPath.row].integerValue;
    TSCardGroup category = [TSCardCatalog groupForType:type];
    NSString *categoryTitle = [TSCardCatalog titleForGroup:category];
    BOOL readFailed = [self.session failedToReadGroup:category];
    cell.textLabel.text = [TSCardCatalog titleForType:type];
    cell.textLabel.numberOfLines = 0;
    cell.textLabel.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    cell.textLabel.adjustsFontForContentSizeCategory = YES;
    BOOL named = self.session.supportsNames && [TSCardCatalog isCustomType:type];
    NSString *kind = NSLocalizedString(named ? @"ecard.nameAllowed" : @"ecard.fixed", nil);
    cell.detailTextLabel.text = self.group == TSCardGroupAll
        ? [NSString stringWithFormat:@"%@ · %@", categoryTitle, kind]
        : kind;
    if (readFailed) {
        cell.detailTextLabel.text = [NSString stringWithFormat:NSLocalizedString(@"ecard.failedGroups", nil), categoryTitle];
    }
    cell.textLabel.enabled = !readFailed;
    cell.userInteractionEnabled = !readFailed;
    cell.detailTextLabel.font = [UIFont preferredFontForTextStyle:UIFontTextStyleCaption1];
    cell.accessoryType = readFailed ? UITableViewCellAccessoryNone : UITableViewCellAccessoryDisclosureIndicator;
    return cell;
}

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath {
    TSECardType type = self.types[indexPath.row].integerValue;
    if ([self.session failedToReadGroup:[TSCardCatalog groupForType:type]]) {
        return;
    }
    [self dismissViewControllerAnimated:YES
                             completion:^{
                                 if (self.session.isCurrent && self.onSelectType) {
                                     self.onSelectType(type);
                                 }
                             }];
}
@end
