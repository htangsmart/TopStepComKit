#import "TSCardSession.h"
#import "TSDeviceCoordinator.h"

typedef void (^TSCardReadBlock)(NSArray<TSECardModel *> *records, NSError *error);

@interface TSCardSession ()
@property (nonatomic, strong) id<TSECardBagInterface> bag;
@property (nonatomic, strong) TSDeviceConnectionSnapshot *connection;
@property (nonatomic, copy) TSDeviceConnectionSnapshot * (^currentSnapshot)(void);
@property (nonatomic, copy, readwrite) NSArray<NSNumber *> *groups;
@property (nonatomic, strong) NSMutableDictionary<NSNumber *, NSArray<TSECardModel *> *> *records;
@property (nonatomic, strong) NSMutableSet<NSNumber *> *failedGroups;
@property (nonatomic, assign, readwrite, getter=isReading) BOOL reading;
@property (nonatomic, assign) BOOL writing;
// 最近一次删除的结果未知时，必须重新取得该分类的设备状态。
@property (nonatomic, strong) NSNumber *groupAwaitingReadback;
@end

@implementation TSCardSession

#pragma mark - 生命周期

- (instancetype)init {
    return [self initWithBag:TopStepComKit.sharedInstance.eCardBag
                    snapshot:TSDeviceCoordinator.sharedInstance.snapshot
             currentSnapshot:^TSDeviceConnectionSnapshot * {
                 return TSDeviceCoordinator.sharedInstance.snapshot;
             }];
}

- (instancetype)initWithBag:(id<TSECardBagInterface>)bag
                   snapshot:(TSDeviceConnectionSnapshot *)snapshot
            currentSnapshot:(TSDeviceConnectionSnapshot * (^)(void))currentSnapshot {
    self = [super init];
    if (self) {
        _connection = snapshot;
        _currentSnapshot = [currentSnapshot copy];
        _bag = bag;
        _groups = _connection.isReady ? [TSCardSession groupsForBag:_bag] : @[];
        if (_connection.isReady) {
            TSLog(@"[ECardBag] available categories wallet=%d business=%d titan=%d",
                  [_groups containsObject:@(TSCardGroupWallet)], [_groups containsObject:@(TSCardGroupBusiness)],
                  [_groups containsObject:@(TSCardGroupTitan)]);
        }
        _records = [NSMutableDictionary dictionary];
        _failedGroups = [NSMutableSet set];
    }
    return self;
}

#pragma mark - 公开方法

+ (NSArray<NSNumber *> *)groupsForBag:(id<TSECardBagInterface>)bag {
    NSMutableArray *groups = [NSMutableArray array];
    if ([bag respondsToSelector:@selector(isSupportPaymentCard)] && bag.isSupportPaymentCard) {
        [groups addObject:@(TSCardGroupWallet)];
    }
    if ([bag respondsToSelector:@selector(isSupportBusinessCard)] && bag.isSupportBusinessCard) {
        [groups addObject:@(TSCardGroupBusiness)];
    }
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if ([bag respondsToSelector:@selector(isSupportTitanQRCode)] &&
        [bag respondsToSelector:@selector(getAllTitanQRCodesCompletion:)] &&
        [bag respondsToSelector:@selector(setTitanQRCode:completion:)] && bag.isSupportTitanQRCode) {
        [groups addObject:@(TSCardGroupTitan)];
    }
#endif
    return groups;
}

- (BOOL)isCurrent {
    TSDeviceConnectionSnapshot *latest = self.currentSnapshot();
    return latest.isReady && latest.connectionGeneration == self.connection.connectionGeneration;
}

- (BOOL)usesReportedSlots {
    // FitCloud 的查询返回支持的卡位；一般卡片状态列表只描述已读取的卡片。
    return self.connection.activeSDKType == eTSSDKTypeFIT;
}

- (BOOL)supportsNames {
#ifdef TS_ECARD_HAS_TITAN_QR_API
    return self.connection.activeSDKType == eTSSDKTypeTPB && [self.bag respondsToSelector:@selector(setTitanQRCode:completion:)] &&
           [TSECardModel instancesRespondToSelector:@selector(setCardName:)];
#else
    return NO;
#endif
}

- (NSInteger)contentLimit {
    return [self.bag respondsToSelector:@selector(supportMaxCardURLByteCount)] ? self.bag.supportMaxCardURLByteCount
                                                                               : 0;
}

- (NSString *)deviceName {
    return self.connection.peripheral.systemInfo.bleName ?: @"";
}

- (void)reloadWithCompletion:(void (^)(void))completion {
    if (!self.isCurrent || self.reading || self.writing) {
        return;
    }
    self.reading = YES;
    [self.failedGroups removeAllObjects];
    [self.records removeAllObjects];
    TSLog(@"[ECardBag] refresh groups=%lu session=%lu", (unsigned long)self.groups.count,
          (unsigned long)self.connection.connectionGeneration);
    [self readGroupAtIndex:0 completion:completion];
}

- (NSArray<TSECardModel *> *)recordsForGroup:(TSCardGroup)group {
    if (group != TSCardGroupAll) {
        return self.records[@(group)] ?: @[];
    }
    NSMutableArray *all = [NSMutableArray array];
    for (NSNumber *key in self.groups) {
        [all addObjectsFromArray:self.records[key] ?: @[]];
    }
    return all;
}

- (BOOL)failedToReadGroup:(TSCardGroup)group {
    return [self.failedGroups containsObject:@(group)];
}

- (NSArray<NSNumber *> *)typesForGroup:(TSCardGroup)group {
    if (group == TSCardGroupAll) {
        NSMutableArray *types = [NSMutableArray array];
        for (NSNumber *category in self.groups) {
            [types addObjectsFromArray:[self typesForGroup:category.integerValue]];
        }
        return types;
    }
    if (![self.groups containsObject:@(group)]) {
        return @[];
    }
    if (!self.usesReportedSlots) {
        return [TSCardCatalog candidateTypesForGroup:group];
    }
    NSMutableOrderedSet *slots = [NSMutableOrderedSet orderedSet];
    for (TSECardModel *card in [self recordsForGroup:group]) {
        [slots addObject:@(card.cardType)];
    }
    return slots.array;
}

- (void)saveCard:(TSECardModel *)card completion:(void (^)(TSCardWriteResult, NSError *))completion {
    TSCardGroup group = [TSCardCatalog groupForType:card.cardType];
    if (!self.isCurrent || self.writing || self.reading || [self failedToReadGroup:group] ||
        ![[self typesForGroup:group] containsObject:@(card.cardType)]) {
        TSLog(@"[ECardBag] write unavailable type=%ld", (long)card.cardType);
        completion(TSCardWriteResultRejected, nil);
        return;
    }
    self.writing = YES;
    BOOL needsVerification =
        group == TSCardGroupTitan || (self.supportsNames && [TSCardCatalog nameOfCard:card].length > 0);
    TSLog(@"[ECardBag] write type=%ld bytes=%lu", (long)card.cardType,
          (unsigned long)[card.cardURL lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
    TSCompletionBlock finished = ^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            self.writing = NO;
            if (!self.isCurrent) {
                TSLog(@"[ECardBag] discard write from previous session");
                return;
            }
            TSCardWriteResult result = [self resultForSuccess:success error:error requiresVerification:needsVerification];
            TSLog(@"[ECardBag] write result=%ld type=%ld error=%ld", (long)result, (long)card.cardType,
                  (long)error.code);
            completion(result, error);
        });
    };
    switch (group) {
    case TSCardGroupWallet:
        [self.bag setPaymentCard:card completion:finished];
        break;
    case TSCardGroupBusiness:
        [self.bag setBusinessCard:card completion:finished];
        break;
#ifdef TS_ECARD_HAS_TITAN_QR_API
    case TSCardGroupTitan:
        [self.bag setTitanQRCode:card completion:finished];
        break;
#endif
    default:
        finished(NO, nil);
        break;
    }
}

- (BOOL)supportsDeletion {
#ifdef TS_ECARD_HAS_DELETION_CAPABILITY_API
    return self.isCurrent &&
           [self.bag respondsToSelector:@selector(isSupportCardDeletion)] &&
           [self.bag respondsToSelector:@selector(deleteCards:completion:)] &&
           [self.bag isSupportCardDeletion];
#else
    return NO;
#endif
}

// 只接受最近一次设备回包中的记录，防止外部旧快照触发删除。
- (void)deleteCards:(NSArray<TSECardModel *> *)cards didDelete:(void (^)(TSECardModel *))didDelete
         completion:(void (^)(TSCardWriteResult, TSECardModel *))completion {
    if (!self.isCurrent || !self.supportsDeletion || self.reading || self.writing || !cards.count) {
        completion(TSCardWriteResultRejected, cards.firstObject);
        return;
    }
    if (self.groupAwaitingReadback) {
        completion(TSCardWriteResultUnconfirmed, cards.firstObject);
        return;
    }
    self.writing = YES;
    NSArray<TSECardModel *> *selection = [cards copy];
    for (TSECardModel *card in selection) {
        TSCardGroup group = [TSCardCatalog groupForType:card.cardType];
        if (!card.cardURL.length || ![[self recordsForGroup:group] containsObject:card]) {
            self.writing = NO;
            completion(TSCardWriteResultRejected, card);
            return;
        }
    }
#ifdef TS_ECARD_HAS_BATCH_DELETE_API
    [self.bag deleteCards:selection completion:^(NSUInteger confirmed, TSECardDeletionOutcome outcome, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            self.writing = NO;
            if (!self.isCurrent) {
                completion(TSCardWriteResultUnconfirmed, selection.firstObject);
                return;
            }
            // 只移除设备已确认的前缀；停止项和后续条目继续保持选中。
            for (NSUInteger index = 0; index < confirmed && index < selection.count; index++) {
                TSECardModel *card = selection[index];
                NSNumber *group = @([TSCardCatalog groupForType:card.cardType]);
                NSMutableArray *remaining = [self.records[group] mutableCopy];
                [remaining removeObjectIdenticalTo:card];
                self.records[group] = [remaining copy];
                didDelete(card);
            }
            TSLog(@"[ECardBag] delete confirmed=%lu/%lu outcome=%ld error=%ld", (unsigned long)confirmed,
                  (unsigned long)selection.count, (long)outcome, (long)error.code);
            if (outcome == TSECardDeletionCompleted && confirmed == selection.count) {
                completion(TSCardWriteResultVerified, nil);
                return;
            }
            TSECardModel *stopped = confirmed < selection.count ? selection[confirmed] : selection.lastObject;
            if (outcome == TSECardDeletionUnconfirmed) {
                self.groupAwaitingReadback = @([TSCardCatalog groupForType:stopped.cardType]);
                completion(TSCardWriteResultUnconfirmed, stopped);
            } else {
                completion(TSCardWriteResultRejected, stopped);
            }
        });
    }];
#else
    self.writing = NO;
    completion(TSCardWriteResultRejected, selection.firstObject);
#endif
}

#pragma mark - 私有方法

// 仅将 Provider 包装的回读错误标记为“已应答但未确认”，避免按错误文案猜测。
- (TSCardWriteResult)resultForSuccess:(BOOL)success error:(NSError *)error requiresVerification:(BOOL)verified {
    if (success && !error) {
        return verified ? TSCardWriteResultVerified : TSCardWriteResultAcknowledged;
    }
    if (verified && [error.domain isEqualToString:kTSErrorDomainECardBagName] &&
        error.code == eTSErrorDataSetFailed && error.userInfo[NSUnderlyingErrorKey]) {
        return TSCardWriteResultUnconfirmed;
    }
    return TSCardWriteResultRejected;
}

// 一个 GET 完成后再发下一个，避免同一 BLE 命令下的分类请求相互覆盖。
- (void)readGroupAtIndex:(NSUInteger)index completion:(void (^)(void))completion {
    if (!self.isCurrent) {
        self.reading = NO;
        return;
    }
    if (index == self.groups.count) {
        self.reading = NO;
        completion();
        return;
    }
    NSNumber *key = self.groups[index];
    TSCardReadBlock finished = ^(NSArray<TSECardModel *> *records, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!self.isCurrent) {
                self.reading = NO;
                TSLog(@"[ECardBag] discard read from previous session");
                return;
            }
            if (error || !records) {
                [self.failedGroups addObject:key];
            } else {
                self.records[key] = [records copy];
                if ([key isEqual:self.groupAwaitingReadback]) { self.groupAwaitingReadback = nil; }
            }
            TSLog(@"[ECardBag] read group=%@ success=%d count=%lu error=%ld", key, records != nil && error == nil,
                  (unsigned long)records.count, (long)error.code);
            [self readGroupAtIndex:index + 1 completion:completion];
        });
    };
    [self fetchGroup:key.integerValue completion:finished];
}

// 分类读取由同一入口路由，刷新与提交前的快照使用完全相同的设备查询。
- (void)fetchGroup:(TSCardGroup)group completion:(TSCardReadBlock)finished {
    switch (group) {
    case TSCardGroupWallet:
        [self.bag getAllPaymentCardsCompletion:finished];
        break;
    case TSCardGroupBusiness:
        [self.bag getAllBusinessCardsCompletion:finished];
        break;
#ifdef TS_ECARD_HAS_TITAN_QR_API
    case TSCardGroupTitan:
        [self.bag getAllTitanQRCodesCompletion:finished];
        break;
#endif
    default:
        finished(nil, nil);
        break;
    }
}
@end
