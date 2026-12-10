#import "TSECardBagVC.h"
#import "TSCardDeleteConfirmationVC.h"
#import "TSCardDetailVC.h"
#import "TSCardEditorVC.h"
#import "TSCardListViews.h"
#import "TSCardPreviewVC.h"
#import "TSCardTypePickerVC.h"
#import "TSDeviceCoordinator.h"
#import "UIViewController+TSToast.h"

@interface TSECardBagVC ()
@property (nonatomic, strong) TSCardSession *session;
@property (nonatomic, assign) TSCardGroup group;
@property (nonatomic, copy) NSArray<NSNumber *> *filterGroups;
// 编辑期间固定使用本次回读的记录，同一张卡切换分类后仍对应同一对象。
@property (nonatomic, strong) NSMutableSet<TSECardModel *> *selectedCards;
@property (nonatomic, strong) UILabel *selectionCountLabel;
@property (nonatomic, assign) BOOL deleting;
@property (nonatomic, assign) BOOL needsDeleteRefresh;
@property (nonatomic, copy) NSString *deletionMessage;
@end

@implementation TSECardBagVC

#pragma mark - 生命周期

- (instancetype)init {
    return [self initWithGroup:TSCardGroupAll];
}

- (instancetype)initWithGroup:(TSCardGroup)group {
    self = [super init];
    if (self) {
        _group = group;
    }
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    // 大标题在内容区，系统导航栏保留设备返回键和模拟场景入口。
    self.title = nil;
    self.navigationItem.backBarButtonItem =
        [[UIBarButtonItem alloc] initWithTitle:NSLocalizedString(@"ecard.shortTitle", nil)
                                         style:UIBarButtonItemStylePlain
                                        target:nil
                                        action:nil];
    self.navigationItem.rightBarButtonItem =
        [[UIBarButtonItem alloc] initWithTitle:NSLocalizedString(@"ecard.preview", nil)
                                         style:UIBarButtonItemStylePlain
                                        target:self
                                        action:@selector(showPreview)];
    if (@available(iOS 13.0, *)) {
        self.navigationItem.rightBarButtonItem.image = [UIImage systemImageNamed:@"slider.horizontal.3"];
    }
    self.navigationItem.rightBarButtonItem.accessibilityLabel = NSLocalizedString(@"ecard.preview", nil);
    self.navigationItem.rightBarButtonItem.tintColor = self.view.tintColor;
    [self setPrimaryTitle:NSLocalizedString(@"ecard.addButton", nil) action:@selector(chooseType)];
    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(connectionChanged:)
                                               name:TSDeviceConnectionSnapshotDidChangeNotification
                                             object:nil];
    [self bindSession];
}

#pragma mark - 私有方法

- (void)bindSession {
    [self resetSelection];
    self.session = [self sessionForCurrentDevice];
    self.filterGroups = [@[ @(TSCardGroupAll) ] arrayByAddingObjectsFromArray:self.session.groups];
    if (![self.filterGroups containsObject:@(self.group)]) {
        self.group = TSCardGroupAll;
    }
    if (self.session.isCurrent && self.session.groups.count) {
        [self refresh];
    } else {
        [self renderList];
    }
}

// 每次连接创建独立会话，分类缓存不会跨设备复用。
- (TSCardSession *)sessionForCurrentDevice {
    return [TSCardSession new];
}

// 快照通知也会因电量等状态更新，同一会话无需丢弃正在编辑的草稿。
- (void)connectionChanged:(NSNotification *)notice {
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self.session.isCurrent || ![self.navigationController.viewControllers containsObject:self]) {
            return;
        }
        TSLog(@"[ECardBag] connection changed; clearing card screens");
        [self.navigationController.topViewController.view endEditing:YES];
        [self.navigationController dismissViewControllerAnimated:NO completion:nil];
        [self.navigationController popToViewController:self animated:NO];
        [self bindSession];
    });
}

- (void)refresh {
    [self refreshAfterWriting:nil result:TSCardWriteResultAcknowledged];
}

- (void)refreshAfterWriting:(TSECardModel *)card result:(TSCardWriteResult)result {
    if (!self.session.isCurrent || self.session.isReading || self.deleting) {
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self.session reloadWithCompletion:^{
        [weakSelf renderList];
        if (card) {
            [weakSelf openReadbackOfCard:card result:result];
        }
    }];
    [self renderList];
}

- (void)openReadbackOfCard:(TSECardModel *)card result:(TSCardWriteResult)result {
    NSString *feedback = NSLocalizedString(result == TSCardWriteResultVerified ? @"ecard.verified" : @"ecard.ack", nil);
    TSECardModel *readback =
        [TSCardCatalog recordMatching:card
                            inRecords:[self displayableCardsForGroup:[TSCardCatalog groupForType:card.cardType]]];
    if (readback) {
        [self showDetail:readback feedback:feedback];
    } else {
        [self showAlertWithMsg:[NSString stringWithFormat:@"%@\n%@", feedback,
                                                          NSLocalizedString(@"ecard.refreshAfterWrite", nil)]];
    }
}

- (void)renderList {
    [self resetContent];
    [self addPageHeading];
    if (!self.session.isCurrent || !self.session.groups.count) {
        NSString *key = self.session.isCurrent ? @"ecard.unsupported" : @"ecard.disconnected";
        [self addMessage:NSLocalizedString(key, nil)];
        self.primaryButton.hidden = YES;
        return;
    }
    self.primaryButton.hidden = NO;
    NSArray<NSString *> *failed = [self failedCategoryTitles];
    BOOL allFailed = failed.count == self.session.groups.count;
    BOOL loading = self.session.isReading;
    self.navigationItem.rightBarButtonItem.enabled = !loading && !self.selectedCards;
    [self addOverviewWithFailures:failed.count];
    [self addCategoryFilter];
    [self addListHeadingRetry:allFailed loading:loading];
    if (self.deletionMessage.length) { [self addMessage:self.deletionMessage]; }
    [self renderRecordsWithFailedCategories:failed];
    if (self.selectedCards) {
        [self updateSelectionControls];
        return;
    }
    self.primaryButton.backgroundColor = TSCardPageVC.accentColor;
    [self.primaryButton setTitleColor:[UIColor colorWithWhite:1 alpha:.5] forState:UIControlStateDisabled];
    BOOL writable = self.session.contentLimit > 0;
    self.primaryButton.enabled = writable && !loading && (!self.session.usesReportedSlots || !allFailed);
    self.primaryButton.alpha = self.primaryButton.enabled ? 1 : .55;
    [self setPrimaryTitle:NSLocalizedString(writable ? @"ecard.addButton" : @"ecard.readOnly", nil) action:@selector(chooseType)];
}

- (NSArray<NSString *> *)failedCategoryTitles {
    NSMutableArray *titles = [NSMutableArray array];
    for (NSNumber *category in self.session.groups) {
        if ([self.session failedToReadGroup:category.integerValue]) {
            [titles addObject:[TSCardCatalog titleForGroup:category.integerValue]];
        }
    }
    return titles;
}

// 设备可能返回空卡位。首页只使用有二维码原文的记录，添加和覆盖判断仍使用完整回包。
- (NSArray<TSECardModel *> *)displayableCardsForGroup:(TSCardGroup)group {
    NSMutableArray<TSECardModel *> *cards = [NSMutableArray array];
    for (TSECardModel *card in [self.session recordsForGroup:group]) {
        if (card.cardURL.length > 0) {
            [cards addObject:card];
        }
    }
    return cards;
}

// 数量与首页列表使用同一条件，读取中或全部失败时显示未知数量。
- (void)addOverviewWithFailures:(NSUInteger)failureCount {
    NSMutableArray *categories = [NSMutableArray array];
    for (NSNumber *group in self.session.groups) {
        [categories addObject:[TSCardCatalog titleForGroup:group.integerValue]];
    }
    BOOL unknown = self.session.isReading || failureCount == self.session.groups.count;
    NSString *number = unknown ? @"—" : [@([self displayableCardsForGroup:TSCardGroupAll].count) stringValue];
    NSString *caption = failureCount ? @"ecard.loaded" : @"ecard.deviceBag";
    TSCardOverviewView *overview =
        [[TSCardOverviewView alloc] initWithCount:number
                                          caption:NSLocalizedString(caption, nil)
                                       categories:[categories componentsJoinedByString:@" · "]];
    [self.contentStack addArrangedSubview:overview];
}

- (void)renderRecordsWithFailedCategories:(NSArray<NSString *> *)failed {
    BOOL loading = self.session.isReading;
    if (loading) {
        [self addMessage:NSLocalizedString(@"ecard.loading", nil)];
        return;
    }
    BOOL relevantFailure =
        failed.count && (self.group == TSCardGroupAll || [self.session failedToReadGroup:self.group]);
    if (relevantFailure) {
        [self addMessage:[NSString stringWithFormat:NSLocalizedString(@"ecard.failedGroups", nil),
                                                    [failed componentsJoinedByString:@", "]]];
    }
    NSArray *records = [self displayableCardsForGroup:self.group];
    if (records.count) {
        [self addRows:records];
    } else if (!relevantFailure) {
        [self addMessage:NSLocalizedString(self.selectedCards ? @"ecard.emptySelectionGroup" : @"ecard.empty", nil)];
    }
}

- (void)addPageHeading {
    UILabel *title = [TSCardPageVC labelWithText:NSLocalizedString(@"ecard.title", nil)
                                           style:UIFontTextStyleLargeTitle];
    title.accessibilityTraits |= UIAccessibilityTraitHeader;
    title.font = [[UIFontMetrics metricsForTextStyle:UIFontTextStyleLargeTitle]
        scaledFontForFont:[UIFont systemFontOfSize:32 weight:UIFontWeightBold]];
    UIStackView *header = [[UIStackView alloc] initWithArrangedSubviews:@[title]];
    if (self.session.deviceName.length && self.session.isCurrent) {
        UILabel *device = [TSCardPageVC labelWithText:self.session.deviceName style:UIFontTextStyleCaption1];
        device.textColor = self.view.tintColor;
        device.numberOfLines = 1;
        UIStackView *pill = [[UIStackView alloc] initWithArrangedSubviews:@[device]];
        pill.layoutMarginsRelativeArrangement = YES;
        pill.layoutMargins = UIEdgeInsetsMake(5, 9, 5, 9);
        pill.backgroundColor = [TSCardPageVC.accentColor colorWithAlphaComponent:.09];
        pill.layer.cornerRadius = 12;
        [device setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
        [header addArrangedSubview:pill];
        [pill.widthAnchor constraintLessThanOrEqualToAnchor:header.widthAnchor multiplier:.45].active = YES;
    }
    header.alignment = UIStackViewAlignmentCenter;
    header.spacing = 8;
    [self.contentStack addArrangedSubview:header];
}

- (void)addCategoryFilter {
    NSMutableArray *titles = [NSMutableArray array];
    for (NSNumber *group in self.filterGroups) {
        [titles addObject:[TSCardCatalog titleForGroup:group.integerValue]];
    }
    UISegmentedControl *filter = [[UISegmentedControl alloc] initWithItems:titles];
    filter.selectedSegmentIndex = [self.filterGroups indexOfObject:@(self.group)];
    filter.enabled = !self.deleting && !self.needsDeleteRefresh;
    [filter.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [filter addTarget:self action:@selector(filterChanged:) forControlEvents:UIControlEventValueChanged];
    [self.contentStack addArrangedSubview:filter];
}

- (void)filterChanged:(UISegmentedControl *)filter {
    self.group = self.filterGroups[filter.selectedSegmentIndex].integerValue;
    [self renderList];
}

- (void)addListHeadingRetry:(BOOL)retry loading:(BOOL)loading {
    NSString *title = self.group == TSCardGroupAll ? NSLocalizedString(@"ecard.myCards", nil)
                                                   : [TSCardCatalog titleForGroup:self.group];
    UILabel *heading = [TSCardPageVC labelWithText:title style:UIFontTextStyleHeadline];
    UIStackView *line = [[UIStackView alloc] initWithArrangedSubviews:@[heading]];
    line.alignment = UIStackViewAlignmentCenter;
    line.spacing = 8;
    if (self.selectedCards) {
        self.selectionCountLabel = [TSCardPageVC labelWithText:nil style:UIFontTextStyleFootnote];
        [self.selectionCountLabel setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
        [line addArrangedSubview:self.selectionCountLabel];
        UIButton *cancel = [self listButton:@"general.cancel" action:@selector(cancelSelection)];
        cancel.enabled = !self.deleting;
        [line addArrangedSubview:cancel];
    } else {
        UIButton *refresh = [self listButton:retry ? @"ecard.retry" : @"ecard.refresh" action:@selector(refresh)];
        refresh.enabled = !loading;
        [line addArrangedSubview:refresh];
        if (!loading && self.session.supportsDeletion && [self displayableCardsForGroup:self.group].count) {
            [line addArrangedSubview:[self listButton:@"ecard.manage" action:@selector(beginSelection)]];
        }
    }
    [self.contentStack addArrangedSubview:line];
}

// 列表标题旁的操作共用触控区域和字号。
- (UIButton *)listButton:(NSString *)key action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setTitle:NSLocalizedString(key, nil) forState:UIControlStateNormal];
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [button.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [button.widthAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [button setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    return button;
}
- (void)addRows:(NSArray<TSECardModel *> *)records {
    UIStackView *list = [UIStackView new];
    list.axis = UILayoutConstraintAxisVertical;
    list.clipsToBounds = YES;
    list.layer.cornerRadius = 17;
    list.layer.borderWidth = 1;
    list.layer.borderColor = TSColor_Separator.CGColor;
    list.backgroundColor = TSAdaptiveColor(UIColor.whiteColor, [UIColor colorWithWhite:.13 alpha:1]);
    for (TSECardModel *card in records) {
        if (list.arrangedSubviews.count) {
            UIView *line = [UIView new];
            line.backgroundColor = TSColor_Separator;
            [line.heightAnchor constraintEqualToConstant:1 / UIScreen.mainScreen.scale].active = YES;
            [list addArrangedSubview:line];
        }
        TSCardRowControl *row = [[TSCardRowControl alloc] initWithCard:card];
        [row showEditing:self.selectedCards != nil checked:[self.selectedCards containsObject:card]];
        row.enabled = !self.deleting && !self.needsDeleteRefresh;
        [row addTarget:self action:@selector(rowTapped:) forControlEvents:UIControlEventTouchUpInside];
        [list addArrangedSubview:row];
    }
    [self.contentStack addArrangedSubview:list];
}

- (void)addMessage:(NSString *)message {
    UILabel *label = [TSCardPageVC labelWithText:message style:UIFontTextStyleBody];
    label.textColor = TSColor_Gray;
    label.textAlignment = NSTextAlignmentCenter;
    [self.contentStack addArrangedSubview:label];
}

- (void)rowTapped:(TSCardRowControl *)row {
    if (!self.selectedCards) {
        [self showDetail:row.card feedback:nil];
        return;
    }
    if (self.deleting || self.needsDeleteRefresh) { return; }
    BOOL checked = ![self.selectedCards containsObject:row.card];
    if (checked) { [self.selectedCards addObject:row.card]; }
    else { [self.selectedCards removeObject:row.card]; }
    [row showEditing:YES checked:checked];
    [self updateSelectionControls];
}

// 复用同一滚动容器和分类筛选。
- (void)beginSelection {
    if (self.selectedCards || self.session.isReading || !self.session.isCurrent || !self.session.supportsDeletion ||
        ![self displayableCardsForGroup:self.group].count) { return; }
    self.selectedCards = [NSMutableSet set];
    [self renderKeepingScrollPosition];
}

// 切换模式时保留浏览位置。若最后几行已删除，最多滚到新的列表底部。
- (void)renderKeepingScrollPosition {
    UIScrollView *scroll = self.scrollView;
    CGPoint offset = scroll.contentOffset;
    [self renderList];
    [self.view layoutIfNeeded];
    CGFloat top = -scroll.adjustedContentInset.top;
    CGFloat bottom = MAX(top, scroll.contentSize.height - CGRectGetHeight(scroll.bounds) + scroll.adjustedContentInset.bottom);
    offset.y = MIN(MAX(top, offset.y), bottom);
    [scroll setContentOffset:offset animated:NO];
}

- (void)resetSelection {
    self.selectedCards = nil;
    self.selectionCountLabel = nil;
    self.deleting = NO;
    self.needsDeleteRefresh = NO;
    self.deletionMessage = nil;
}

- (void)cancelSelection {
    if (self.deleting) { return; }
    BOOL refresh = self.needsDeleteRefresh;
    [self resetSelection];
    if (refresh) { [self refresh]; }
    else { [self renderKeepingScrollPosition]; }
}

// 勾选变化仅更新当前行、已选数量与底部操作。
- (void)updateSelectionControls {
    unsigned long count = (unsigned long)self.selectedCards.count;
    self.selectionCountLabel.text = [NSString stringWithFormat:NSLocalizedString(@"ecard.selectedCount", nil), count];
    NSString *title = NSLocalizedString(@"general.delete", nil);
    if (self.needsDeleteRefresh) { title = NSLocalizedString(@"ecard.reloadAfterDelete", nil); }
    else if (self.deleting) { title = NSLocalizedString(@"ecard.deleting", nil); }
    else if (count) { title = [NSString stringWithFormat:NSLocalizedString(@"ecard.deleteCount", nil), count]; }
    [self setPrimaryTitle:title action:self.needsDeleteRefresh ? @selector(cancelSelection) : @selector(reviewDeletion)];
    self.primaryButton.enabled = !self.deleting && (self.needsDeleteRefresh || count > 0);
    UIColor *activeColor = self.needsDeleteRefresh ? TSCardPageVC.accentColor : TSCardPageVC.destructiveColor;
    self.primaryButton.backgroundColor = self.primaryButton.enabled ? activeColor : TSColor_Separator;
    [self.primaryButton setTitleColor:TSColor_Gray forState:UIControlStateDisabled];
    self.primaryButton.alpha = 1;
}

// 确认面板列出所有分类的勾选项，之后按设备列表顺序执行。
- (void)reviewDeletion {
    if (!self.session.isCurrent || self.deleting || self.needsDeleteRefresh || !self.selectedCards.count ||
        self.presentedViewController) { return; }
    NSMutableArray *ordered = [NSMutableArray array];
    for (TSECardModel *card in [self displayableCardsForGroup:TSCardGroupAll]) {
        if ([self.selectedCards containsObject:card]) { [ordered addObject:card]; }
    }
    if (!ordered.count) { return; }
    NSArray *cards = [ordered copy];
    TSCardSession *session = self.session;
    __weak typeof(self) weakSelf = self;
    TSCardDeleteConfirmationVC *sheet = [[TSCardDeleteConfirmationVC alloc] initWithCards:cards confirm:^{
        if (weakSelf.session == session && session.isCurrent) { [weakSelf deleteSelection:cards]; }
    }];
    [self presentViewController:sheet animated:YES completion:nil];
}

// 一次提交整个选择；批次结束时移除已确认项并保留尚未完成的选择。
- (void)deleteSelection:(NSArray<TSECardModel *> *)cards {
    if (!self.selectedCards || self.deleting || self.needsDeleteRefresh || !self.session.isCurrent) { return; }
    TSCardSession *session = self.session;
    self.deleting = YES;
    self.deletionMessage = nil;
    [self renderList];
    __weak typeof(self) weakSelf = self;
    [session deleteCards:cards didDelete:^(TSECardModel *card) {
        if (weakSelf.session != session || !session.isCurrent) { return; }
        [weakSelf.selectedCards removeObject:card];
    } completion:^(TSCardWriteResult result, TSECardModel *stoppedAt) {
        if (weakSelf.session != session || !session.isCurrent) { return; }
        weakSelf.deleting = NO;
        if (result == TSCardWriteResultVerified) {
            [weakSelf resetSelection];
            NSString *message = [NSString stringWithFormat:NSLocalizedString(@"ecard.deletedCount", nil), (unsigned long)cards.count];
            [weakSelf ts_showToast:message];
            UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, message);
        } else {
            weakSelf.needsDeleteRefresh = result == TSCardWriteResultUnconfirmed;
            weakSelf.deletionMessage = weakSelf.needsDeleteRefresh ? NSLocalizedString(@"ecard.deleteUnknown", nil) :
                [NSString stringWithFormat:NSLocalizedString(@"ecard.deleteStopped", nil),
                    (unsigned long)[cards indexOfObjectIdenticalTo:stoppedAt], [TSCardCatalog titleForCard:stoppedAt]];
        }
        [weakSelf renderKeepingScrollPosition];
    }];
}

- (void)showDetail:(TSECardModel *)card feedback:(NSString *)feedback {
    if (!self.session.isCurrent || self.navigationController.topViewController != self) {
        return;
    }
    TSCardDetailVC *detail = [[TSCardDetailVC alloc] initWithCard:card
                                                         writable:self.session.contentLimit > 0
                                                         feedback:feedback];
    __weak typeof(self) weakSelf = self;
    detail.onEdit = ^{
        [weakSelf editType:card.cardType existingCard:card];
    };
    [self.navigationController pushViewController:detail animated:YES];
}

- (void)chooseType {
    if (!self.session.isCurrent || !self.primaryButton.enabled) {
        return;
    }
    TSCardTypePickerVC *picker = [[TSCardTypePickerVC alloc] initWithSession:self.session];
    __weak typeof(self) weakSelf = self;
    picker.onSelectType = ^(TSECardType type) {
        TSECardModel *existing = nil;
        if (![TSCardCatalog isCustomType:type]) {
            NSArray *records = [weakSelf.session recordsForGroup:[TSCardCatalog groupForType:type]];
            existing = [TSCardCatalog recordWithType:type name:nil inRecords:records];
        }
        [weakSelf editType:type existingCard:existing];
    };
    [self presentViewController:picker animated:YES completion:nil];
}

- (void)editType:(TSECardType)type existingCard:(TSECardModel *)card {
    if (!self.session.isCurrent) {
        return;
    }
    TSCardEditorVC *editor = [[TSCardEditorVC alloc] initWithSession:self.session type:type existingCard:card];
    __weak typeof(self) weakSelf = self;
    editor.onFinish = ^(TSECardModel *saved, TSCardWriteResult result) {
        [weakSelf.navigationController popToViewController:weakSelf animated:NO];
        [weakSelf refreshAfterWriting:saved result:result];
    };
    [self.navigationController pushViewController:editor animated:YES];
}

- (void)showPreview {
    TSCardPreviewVC *preview = [TSCardPreviewVC new];
    UINavigationController *navigation = [[UINavigationController alloc] initWithRootViewController:preview];
    navigation.modalPresentationStyle = UIModalPresentationFullScreen;
    [self presentViewController:navigation animated:YES completion:nil];
}
@end
