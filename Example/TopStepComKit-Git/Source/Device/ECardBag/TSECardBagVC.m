#import "TSECardBagVC.h"
#import "TSCardDetailVC.h"
#import "TSCardEditorVC.h"
#import "TSCardListViews.h"
#import "TSCardPreviewVC.h"
#import "TSCardTypePickerVC.h"
#import "TSDeviceCoordinator.h"

@interface TSECardBagVC ()
@property (nonatomic, strong) TSCardSession *session;
@property (nonatomic, assign) TSCardGroup group;
@property (nonatomic, copy) NSArray<NSNumber *> *filterGroups;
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
    if (!self.session.isCurrent || self.session.isReading) {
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
    self.navigationItem.rightBarButtonItem.enabled = !loading;
    [self addOverviewWithFailures:failed.count];
    [self addCategoryFilter];
    [self addListHeadingRetry:allFailed loading:loading];
    [self renderRecordsWithFailedCategories:failed];
    BOOL writable = self.session.contentLimit > 0;
    self.primaryButton.enabled = writable && !loading && (!self.session.usesReportedSlots || !allFailed);
    self.primaryButton.alpha = self.primaryButton.enabled ? 1 : .55;
    [self.primaryButton setTitle:NSLocalizedString(writable ? @"ecard.addButton" : @"ecard.readOnly", nil)
                        forState:UIControlStateNormal];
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
        [self addMessage:NSLocalizedString(@"ecard.empty", nil)];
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
    UIButton *refresh = [UIButton buttonWithType:UIButtonTypeSystem];
    [refresh setTitle:NSLocalizedString(retry ? @"ecard.retry" : @"ecard.refresh", nil) forState:UIControlStateNormal];
    [refresh.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [refresh.widthAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    refresh.enabled = !loading;
    [refresh addTarget:self action:@selector(refresh) forControlEvents:UIControlEventTouchUpInside];
    UIStackView *line = [[UIStackView alloc] initWithArrangedSubviews:@[ heading, refresh ]];
    [self.contentStack addArrangedSubview:line];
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
    [self showDetail:row.card feedback:nil];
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
