//
//  TSRealtimeDanMuSessionTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import <TopStepToolKit/TopStepToolKit.h>
#import "TSRealtimeDanMuSession.h"

// 记录请求并由测试决定回调顺序，避免依赖蓝牙和定时器。
@interface TSDanMuSessionDeviceStub : NSObject
// 按发起顺序保存查询回调。
@property (nonatomic, strong) NSMutableArray<TSDanMuListResultBlock> *queries;
// 记录实际发出的单删索引。
@property (nonatomic, strong) NSMutableArray<NSNumber *> *deletions;
// 记录实际下发的清除范围。
@property (nonatomic, strong) NSMutableArray<NSNumber *> *clears;
// 记录添加批次。
@property (nonatomic, assign) NSUInteger additions;
// 当前写入的完成回调。
@property (nonatomic, copy) TSCompletionBlock writeCompletion;
// 单一设备入页监听。
@property (nonatomic, copy) void (^pageHandler)(void);
@end

@implementation TSDanMuSessionDeviceStub

#pragma mark - 生命周期

// 每个用例使用独立的请求记录。
- (instancetype)init {
    self = [super init];
    if (self) {
        _queries = [NSMutableArray array];
        _deletions = [NSMutableArray array];
        _clears = [NSMutableArray array];
    }
    return self;
}

#pragma mark - 模拟设备接口

// 整体能力开启，单个方法可独立返回不支持。
- (BOOL)isSupport {
    return YES;
}

// 替换或注销设备入页监听。
- (void)registerDeviceDidEnterDanMuPage:(void (^)(void))block {
    self.pageHandler = block;
}

// 保留全部回调，允许较早发起的请求最后完成。
- (void)fetchDanMuItems:(TSDanMuListResultBlock)completion {
    [self.queries addObject:[completion copy]];
}

// 记录设备收到的完整列表索引。
- (void)deleteDanMuAtIndex:(NSInteger)index completion:(TSCompletionBlock)completion {
    [self.deletions addObject:@(index)];
    self.writeCompletion = completion;
}

// 记录清除命令并暂缓响应。
- (void)clearDanMuWithScope:(TSDanMuClearScope)scope completion:(TSCompletionBlock)completion {
    [self.clears addObject:@(scope)];
    self.writeCompletion = completion;
}

// 记录添加命令并暂缓响应。
- (void)addDanMuItems:(NSArray<TSDanMuItem *> *)items completion:(TSCompletionBlock)completion {
    self.additions += 1;
    self.writeCompletion = completion;
}

@end

// 验证设备列表、写入核对和页面订阅共享的会话状态。
@interface TSRealtimeDanMuSessionTests : XCTestCase
// 可按任意顺序回调的设备入口。
@property (nonatomic, strong) TSDanMuSessionDeviceStub *device;
// 当前被测会话。
@property (nonatomic, strong) TSRealtimeDanMuSession *session;
// 模拟首个订阅页面。
@property (nonatomic, strong) NSObject *owner;
// 原始设备列表。
@property (nonatomic, copy) NSArray<TSDanMuItem *> *original;
// 移除好友后的预期设备列表。
@property (nonatomic, copy) NSArray<TSDanMuItem *> *remaining;
// 模拟连接代次是否仍有效。
@property (nonatomic, assign) BOOL current;
// 首个页面收到的状态变更次数。
@property (nonatomic, assign) NSUInteger changes;
@end

@implementation TSRealtimeDanMuSessionTests

#pragma mark - 生命周期

// 在主线程按测试文档构造 A、B、C 并保留首次查询。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    XCTAssertTrue(NSThread.isMainThread);
    TSDanMuItem *first = [TSDanMuItem itemWithText:@"A"];
    TSDanMuItem *friendItem = [TSDanMuItem itemWithText:@"B"];
    friendItem.type = TSDanMuTypeFriend;
    friendItem.fontSize = 24;
    friendItem.animation = TSDanMuAnimationHeart;
    friendItem.speed = 80;
    friendItem.yCoordinate = 12;
    TSDanMuItem *last = [TSDanMuItem itemWithText:@"C"];
    last.fontSize = 28;
    last.animation = TSDanMuAnimationBirthday1;
    last.speed = 50;
    last.yCoordinate = 8;
    self.original = @[first, friendItem, last];
    self.remaining = @[first, last];
    self.device = [[TSDanMuSessionDeviceStub alloc] init];
    self.owner = [[NSObject alloc] init];
    self.current = YES;
    __weak typeof(self) weakSelf = self;
    self.session = [[TSRealtimeDanMuSession alloc] initWithInterface:(id)self.device isCurrent:^BOOL{
        return weakSelf.current;
    }];
    [self.session attachOwner:self.owner onChange:^{
        weakSelf.changes += 1;
    }];
    XCTAssertEqual(self.device.queries.count, 1u);
    XCTAssertNotNil(self.device.pageHandler);
}

// 释放替身为乱序测试保存的所有回调，避免它们持续持有会话。
- (void)tearDown {
    [self.device.queries removeAllObjects];
    self.device.writeCompletion = nil;
    self.device.pageHandler = nil;
    self.session = nil;
    self.device = nil;
    [super tearDown];
}

#pragma mark - 列表与选择

// 首次读取未结束时允许发送，迟到的初始列表不能覆盖写后回读或让旧位置可删。
- (void)testSendDuringInitialReadVerifiesOnlyAppendedItems {
    XCTAssertTrue(self.session.isBusy);
    XCTAssertFalse(self.session.hasSnapshot);
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    XCTAssertFalse([self.session canDeleteAtIndex:0]);
    TSDanMuListResultBlock initial = self.device.queries.firstObject;
    NSArray *batch = @[self.original[1], self.original.lastObject];
    [self.session addItems:batch];
    XCTAssertEqual(self.device.additions, 1u);
    XCTAssertFalse(self.session.canSend);
    XCTAssertFalse(self.session.canClear);
    [self.session addItems:batch];
    self.device.writeCompletion(YES, nil);
    XCTAssertEqual(self.device.queries.count, 2u);
    XCTAssertTrue(self.session.isVerifying);
    initial(@[self.original.firstObject], nil);
    XCTAssertFalse(self.session.hasSnapshot);
    XCTAssertFalse(self.session.canSend);
    [self.session clearScope:TSDanMuClearScopeAll];
    self.device.queries.lastObject(self.original, nil);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertTrue(self.session.hasSnapshot);
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    XCTAssertTrue([self.session canDeleteAtIndex:2]);
    XCTAssertEqual(self.device.additions, 1u);
    XCTAssertEqual(self.device.clears.count, 0u);
}

// 发送成功后收到连续入页通知，共享一次普通查询。该查询失败时新草稿仍能下发。
- (void)testPageEventsAfterSendDoNotBlockNextBatchOnRefreshFailure {
    self.device.queries.firstObject(@[], nil);
    [self.session addItems:@[self.original.firstObject]];
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(@[self.original.firstObject], nil);
    XCTAssertTrue(self.session.canSend);
    self.device.pageHandler();
    self.device.pageHandler();
    self.device.pageHandler();
    XCTAssertEqual(self.device.queries.count, 3u);
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    self.device.queries.lastObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    XCTAssertFalse(self.session.isBusy);
    XCTAssertFalse(self.session.hasSnapshot);
    XCTAssertFalse([self.session canDeleteAtIndex:0]);
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    [self.session addItems:@[self.original.lastObject]];
    XCTAssertEqual(self.device.additions, 2u);
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertTrue(self.session.canSend);
}

// 初读失败时不可使用索引，但允许按归属清除，未被清除的历史弹幕不应误报差异。
- (void)testClearFriendsWithoutSnapshotAcceptsRemainingPersonalItems {
    self.device.queries.firstObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    XCTAssertTrue(self.session.canClear);
    [self.session deleteAtIndex:0 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 0u);
    [self.session clearScope:TSDanMuClearScopeFriend];
    XCTAssertEqualObjects(self.device.clears, @[@(TSDanMuClearScopeFriend)]);
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertTrue(self.session.hasSnapshot);
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
}

// 没有初始快照也应检查清除结果，回读仍存在指定归属的条目时应报告差异。
- (void)testClearFriendsWithoutSnapshotDetectsUnexpectedFriend {
    [self.session clearScope:TSDanMuClearScopeFriend];
    XCTAssertEqual(self.device.clears.count, 1u);
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(self.original, nil);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"B", @"C"]));
}

// 缺少历史快照也要识别批次只追加了一部分，不能仅因回读成功就显示一致。
- (void)testSendWithoutSnapshotDetectsPartialBatch {
    [self.session addItems:self.remaining];
    XCTAssertEqual(self.device.additions, 1u);
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(@[self.original.firstObject], nil);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertEqual(self.session.items.count, 1u);
    XCTAssertEqual(self.device.additions, 1u);
}

// 无初始列表时写后回读失败仍须手动核对，消费页面日志和再次读取失败均不能解除保护。
- (void)testSendWithoutSnapshotKeepsVerificationUntilSuccessfulRefresh {
    [self.session addItems:@[self.original.lastObject]];
    XCTAssertEqual(self.device.additions, 1u);
    self.device.writeCompletion(YES, nil);
    NSError *failure = TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName);
    self.device.queries.lastObject(nil, failure);
    [self.session consumeWriteResults:^(BOOL success, NSString *action, NSString *detail) {}];
    XCTAssertFalse(self.session.canSend);
    XCTAssertFalse(self.session.canClear);
    XCTAssertTrue(self.session.canRefresh);
    [self.session refresh];
    self.device.queries.lastObject(nil, failure);
    [self.session addItems:@[self.original.lastObject]];
    XCTAssertEqual(self.device.additions, 1u);
    XCTAssertFalse(self.session.canSend);
    [self.session refresh];
    self.device.queries.lastObject(self.original, nil);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    XCTAssertEqual(self.device.additions, 1u);
}

// TC-E-002：空数组表示已读到空列表，缺失载荷必须使旧位置失效。
- (void)testMissingPayloadCannotSubstituteForEmptyList {
    self.device.queries.firstObject(self.original, nil);
    [self.session refresh];
    self.device.queries.lastObject(nil, nil);
    XCTAssertEqual(self.session.lastError.code, eTSErrorDataFormatError);
    XCTAssertFalse([self.session canDeleteAtIndex:0]);
    [self.session refresh];
    self.device.queries.lastObject(@[], nil);
    XCTAssertNil(self.session.lastError);
    XCTAssertEqual(self.session.items.count, 0u);
    XCTAssertTrue(self.session.hasSnapshot);
    XCTAssertTrue(self.session.canWrite);
}

// TC-E-007、008：重复记录全部展示，超出约定范围的记录不能单删。
- (void)testDuplicateItemsKeepTheirPositionsBeyondDeletionLimit {
    NSMutableArray<TSDanMuItem *> *items = [NSMutableArray array];
    for (NSUInteger index = 0; index < 129; index++) {
        [items addObject:self.original[1]];
    }
    self.device.queries.firstObject(items, nil);
    NSArray<NSNumber *> *indices = [self.session indicesForScope:TSDanMuClearScopeFriend];
    XCTAssertEqual(indices.count, 129u);
    XCTAssertEqualObjects(indices.lastObject, @128);
    [self.session deleteAtIndex:-1 version:self.session.version];
    [self.session deleteAtIndex:128 version:self.session.version];
    [self.session deleteAtIndex:129 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 0u);
    [self.session deleteAtIndex:127 version:self.session.version];
    XCTAssertEqualObjects(self.device.deletions, @[@127]);
}

// TC-ST-001、002：可见第零行对应完整索引 1，核对后该位置才可重新使用。
- (void)testFilteredDeletionUsesOriginalIndexAndRequiresNewSelection {
    self.device.queries.firstObject(self.original, nil);
    NSArray<NSNumber *> *indices = [self.session indicesForScope:TSDanMuClearScopeFriend];
    XCTAssertEqualObjects(indices, @[@1]);
    NSUInteger version = self.session.version;
    [self.session deleteAtIndex:indices.firstObject.integerValue version:version];
    [self.session deleteAtIndex:1 version:version];
    XCTAssertEqualObjects(self.device.deletions, @[@1]);
    self.device.writeCompletion(YES, nil);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"C"]));
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
    [self.session deleteAtIndex:1 version:version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 2u);
}

// TC-ST-003：设备移除 A 后旧选择失效，重选 B 使用新索引 0。
- (void)testRefreshInvalidatesSelectionEvenWhenOldIndexStillExists {
    self.device.queries.firstObject(self.original, nil);
    NSUInteger version = self.session.version;
    [self.session refresh];
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(@[self.original[1], self.original[2]], nil);
    [self.session deleteAtIndex:1 version:version];
    XCTAssertEqual(self.device.deletions.count, 0u);
    [self.session deleteAtIndex:0 version:self.session.version];
    XCTAssertEqualObjects(self.device.deletions, @[@0]);
}

// TC-ST-009：同一版本有多次查询时，旧请求先完成也不能结束最新请求的等待状态。
- (void)testSupersededQueryDoesNotFinishNewerRefresh {
    [self.session refresh];
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.firstObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    XCTAssertTrue(self.session.isBusy);
    XCTAssertNil(self.session.lastError);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertFalse(self.session.isBusy);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"C"]));
}

// TC-ST-009：写前的成功结果不得让已删除的 B 重新出现。
- (void)testLateSuccessCannotReplaceVerifiedList {
    [self verifyObsoleteQueryWithItems:self.original error:nil];
}

// TC-ST-009：写前的错误不得覆盖核对成功的状态。
- (void)testLateErrorCannotReplaceVerifiedResult {
    [self verifyObsoleteQueryWithItems:nil error:TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName)];
}

// 延迟入页查询至写后回读结束，再检查旧回调和旧选择。
- (void)verifyObsoleteQueryWithItems:(NSArray<TSDanMuItem *> *)items error:(NSError *)error {
    self.device.queries.firstObject(self.original, nil);
    NSUInteger selection = self.session.version;
    self.device.pageHandler();
    XCTAssertEqual(self.device.queries.count, 2u);
    TSDanMuListResultBlock delayed = self.device.queries.lastObject;
    [self.session deleteAtIndex:1 version:selection];
    XCTAssertEqualObjects(self.device.deletions, @[@1]);
    self.device.writeCompletion(YES, nil);
    XCTAssertEqual(self.device.queries.count, 3u);
    self.device.queries.lastObject(self.remaining, nil);
    NSUInteger verifiedVersion = self.session.version;
    delayed(items, error);
    XCTAssertEqual(self.session.version, verifiedVersion);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"C"]));
    XCTAssertNil(self.session.lastError);
    XCTAssertFalse(self.session.isBusy);
    [self.session deleteAtIndex:1 version:selection];
    XCTAssertEqual(self.device.deletions.count, 1u);
}

#pragma mark - 写入核对与能力降级

// TC-F-003、ST-014：追加后按提交时的六项快照核对，条数一致也可能存在差异。
- (void)testAppendVerifiesTheSubmittedValuesAndAdoptsActualSpeed {
    self.device.queries.firstObject(@[self.original.firstObject], nil);
    TSDanMuItem *draft = [self.original[1] copy];
    [self.session addItems:@[draft]];
    draft.speed = 25;
    self.device.writeCompletion(YES, nil);
    XCTAssertTrue(self.session.isVerifying);
    XCTAssertFalse(self.session.canWrite);
    self.device.queries.lastObject(@[self.original.firstObject, draft], nil);
    XCTAssertFalse(self.session.isVerifying);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertEqual(self.session.items.lastObject.speed, 25);
    XCTAssertEqual(self.session.differences.count, 1u);
    XCTAssertTrue([self.session.differences.firstObject containsString:@"80 → 25"]);
    XCTAssertEqual(self.device.additions, 1u);
}

// TC-ERR-014、015：写入超时作废位置，迟到成功不触发回读或重复追加。
- (void)testTimeoutRequiresFreshReadAndDoesNotReplayBatch {
    self.device.queries.firstObject(@[], nil);
    [self.session addItems:self.original];
    NSError *timeout = TSERROR_MESSAGE(kTSErrorDomainRealtimeDanMuName, eTSErrorTimeoutError, @"Timeout");
    self.device.writeCompletion(NO, timeout);
    self.device.writeCompletion(YES, nil);
    XCTAssertFalse(self.session.canWrite);
    XCTAssertFalse(self.session.canSend);
    XCTAssertFalse(self.session.canClear);
    XCTAssertEqualObjects(self.session.lastError, timeout);
    XCTAssertEqual(self.device.queries.count, 1u);
    [self.session refresh];
    self.device.queries.lastObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    XCTAssertFalse(self.session.canSend);
    [self.session addItems:self.original];
    XCTAssertEqual(self.device.additions, 1u);
    [self.session refresh];
    self.device.queries.lastObject(@[self.original.firstObject], nil);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertTrue(self.session.canSend);
    XCTAssertEqual(self.session.items.count, 1u);
    XCTAssertEqual(self.device.additions, 1u);
}

// TC-ST-010：清除及核对期间拒绝其他写入，多次入页共享一次回读。
- (void)testClearCoalescesPageEventsAndBlocksWritesUntilReadback {
    self.device.queries.firstObject(self.original, nil);
    [self.session clearScope:TSDanMuClearScopeFriend];
    XCTAssertEqualObjects(self.device.clears, @[@(TSDanMuClearScopeFriend)]);
    self.device.pageHandler();
    self.device.pageHandler();
    XCTAssertEqual(self.device.queries.count, 1u);
    [self verifyWritesBlocked];
    self.device.writeCompletion(YES, nil);
    XCTAssertEqual(self.device.queries.count, 2u);
    [self verifyWritesBlocked];
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertEqual(self.device.queries.count, 2u);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"C"]));
}

// 同时验证界面可用性和会话实际拦截的命令。
- (void)verifyWritesBlocked {
    XCTAssertFalse(self.session.canWrite);
    XCTAssertFalse(self.session.canSend);
    XCTAssertFalse(self.session.canClear);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    [self.session deleteAtIndex:1 version:self.session.version];
    [self.session addItems:self.remaining];
    [self.session clearScope:TSDanMuClearScopeAll];
    XCTAssertEqual(self.device.deletions.count, 0u);
    XCTAssertEqual(self.device.additions, 0u);
    XCTAssertEqual(self.device.clears.count, 1u);
}

// 回读失败后手动刷新才能重建索引，期间不能按旧位置再次删除。
- (void)testFailedReadbackRequiresManualRefreshForDeletion {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    self.device.writeCompletion(YES, nil);
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    XCTAssertNotNil(self.session.lastError);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    XCTAssertTrue(self.session.canRefresh);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    [self.session refresh];
    XCTAssertEqual(self.device.queries.count, 3u);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertNil(self.session.lastError);
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
}

// TC-ERR-001：查询不支持时，添加和范围清除仍可独立完成，无需反复查询。
- (void)testUnsupportedQueryStillAllowsAddingAndClearing {
    self.device.queries.firstObject(nil, TSERROR_NOTSUPPORT(kTSErrorDomainRealtimeDanMuName));
    XCTAssertTrue(self.session.canSend);
    XCTAssertTrue(self.session.canClear);
    XCTAssertFalse(self.session.canRefresh);
    XCTAssertFalse([self.session canDeleteAtIndex:0]);
    [self.session addItems:self.remaining];
    XCTAssertEqual(self.device.additions, 1u);
    self.device.writeCompletion(YES, nil);
    [self.session clearScope:TSDanMuClearScopeAll];
    XCTAssertEqualObjects(self.device.clears, @[@(TSDanMuClearScopeAll)]);
    self.device.writeCompletion(YES, nil);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertEqual(self.device.queries.count, 1u);
}

// TC-ERR-001：单删不支持仅停用该能力，刷新后也不重试单删。
- (void)testUnsupportedDeletionKeepsOtherOperationsAvailable {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    self.device.writeCompletion(NO, TSERROR_NOTSUPPORT(kTSErrorDomainRealtimeDanMuName));
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    XCTAssertEqual(self.device.queries.count, 1u);
    [self.session refresh];
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(self.original, nil);
    XCTAssertTrue(self.session.canRefresh);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    [self.session addItems:self.remaining];
    XCTAssertEqual(self.device.additions, 1u);
}

// TC-ST-014：回读不一致时采纳设备实值，并拒绝复用旧选择。
- (void)testUnexpectedReadbackPreservesActualItemsAndInvalidatesSelection {
    self.device.queries.firstObject(self.original, nil);
    NSUInteger version = self.session.version;
    [self.session deleteAtIndex:1 version:version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    self.device.writeCompletion(YES, nil);
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(self.original, nil);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertEqualObjects(self.session.message,
                          ([NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.state.different_count", nil),
                            2L, 3L]));
    XCTAssertEqualObjects(self.session.differences.firstObject, self.session.message);
    NSString *changes = [self.session.differences componentsJoinedByString:@"\n"];
    XCTAssertTrue([changes containsString:@"“C” → “B”"]);
    XCTAssertTrue([changes containsString:@"— → “C”"]);
    XCTAssertEqualObjects([self.session.items valueForKey:@"text"], (@[@"A", @"B", @"C"]));
    [self.session deleteAtIndex:1 version:version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
}

#pragma mark - 订阅和连接

// 同码异域的回读失败仍需核对，不能把失败当作没有查询能力。
- (void)testForeignUnsupportedCodeKeepsVerificationPending {
    self.device.queries.firstObject(@[], nil);
    [self.session addItems:self.remaining];
    self.device.writeCompletion(YES, nil);
    NSError *error = [NSError errorWithDomain:@"DeviceTransport" code:eTSErrorNotSupport
                                     userInfo:@{NSLocalizedDescriptionKey: @"Transport failed"}];
    self.device.queries.lastObject(nil, error);
    XCTAssertEqualObjects(self.session.lastError, error);
    XCTAssertTrue(self.session.canRefresh);
    XCTAssertFalse(self.session.canWrite);
    [self.session refresh];
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertFalse(self.session.mismatch);
    XCTAssertEqual(self.device.additions, 1u);
}

// 异域同码的单删失败应在重新查询后恢复单删能力。
- (void)testForeignUnsupportedCodeDoesNotDisableDeletion {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    NSError *error = [NSError errorWithDomain:@"DeviceTransport" code:eTSErrorNotSupport
                                     userInfo:@{NSLocalizedDescriptionKey: @"Transport failed"}];
    self.device.writeCompletion(NO, error);
    XCTAssertEqualObjects(self.session.lastError, error);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    [self.session refresh];
    self.device.queries.lastObject(self.original, nil);
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
}

// 跳转配置页期间写成功、回读失败。返回后依次记录两阶段结果，须手动核对。
- (void)testReturningOwnerReceivesDetachedResultsOnceAndKeepsPendingVerification {
    self.device.queries.firstObject(@[], nil);
    [self.session addItems:self.original];
    [self.session detachOwner:self.owner];
    XCTAssertNil(self.device.pageHandler);
    NSUInteger before = self.changes;
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainRealtimeDanMuName));
    self.device.writeCompletion = nil;
    [self.device.queries removeAllObjects];
    XCTAssertEqual(self.changes, before);
    NSMutableArray<NSNumber *> *results = [NSMutableArray array];
    void (^record)(BOOL, NSString *, NSString *) = ^(BOOL success, NSString *action, NSString *detail) {
        [results addObject:@(success)];
    };
    [self.session consumeWriteResults:record];
    XCTAssertEqual(results.count, 0u);
    [self.session attachOwner:self.owner onChange:^{}];
    [self.session consumeWriteResults:record];
    [self.session consumeWriteResults:record];
    XCTAssertEqualObjects(results, (@[@YES, @NO]));
    XCTAssertEqual(self.device.queries.count, 0u);
    XCTAssertTrue(self.session.canRefresh);
    XCTAssertFalse(self.session.canWrite);
    XCTAssertEqualObjects(self.session.message, NSLocalizedString(@"realtime_danmu.state.pending", nil));
    [self.session refresh];
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertTrue(self.session.canWrite);
    XCTAssertEqual(self.device.additions, 1u);
}

// 离页期间回读成功，返回时须重新确认当前列表，避免使用离页期间的旧索引。
- (void)testDetachedSuccessfulReadbackRevalidatesBeforeAllowingDeletion {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    [self.session detachOwner:self.owner];
    self.device.writeCompletion(YES, nil);
    self.device.queries.lastObject(self.remaining, nil);
    NSMutableArray<NSNumber *> *results = [NSMutableArray array];
    __weak typeof(self) weakSelf = self;
    [self.session attachOwner:self.owner onChange:^{
        [weakSelf.session consumeWriteResults:^(BOOL success, NSString *action, NSString *detail) {
            [results addObject:@(success)];
        }];
    }];
    XCTAssertEqualObjects(results, (@[@YES, @YES]));
    XCTAssertEqual(self.device.queries.count, 3u);
    XCTAssertFalse([self.session canDeleteAtIndex:1]);
    self.device.queries.lastObject(self.original, nil);
    XCTAssertTrue(self.session.mismatch);
    XCTAssertTrue([self.session canDeleteAtIndex:1]);
    XCTAssertEqual(self.device.deletions.count, 1u);
    XCTAssertEqual(results.count, 2u);
}

// 离开前已记录指令，接替页面只取得成功核对的结果。
- (void)testNewOwnerOnlyReceivesOutstandingVerification {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    self.device.writeCompletion(YES, nil);
    NSMutableArray<NSString *> *actions = [NSMutableArray array];
    void (^record)(BOOL, NSString *, NSString *) = ^(BOOL success, NSString *action, NSString *detail) {
        [actions addObject:action];
    };
    [self.session consumeWriteResults:record];
    XCTAssertEqual(actions.count, 1u);
    [self.session detachOwner:self.owner];
    NSObject *nextOwner = [NSObject new];
    [self.session attachOwner:nextOwner onChange:^{}];
    [self.session consumeWriteResults:record];
    XCTAssertEqual(actions.count, 1u);
    self.device.queries.lastObject(self.remaining, nil);
    [self.session consumeWriteResults:record];
    XCTAssertEqual(actions.count, 2u);
    XCTAssertEqualObjects(actions.lastObject, NSLocalizedString(@"realtime_danmu.log.verify", nil));
    XCTAssertEqual(self.device.queries.count, 2u);
    XCTAssertTrue(self.session.canWrite);
}

// TC-ST-005、013：旧页面迟退和排队事件均不能影响接管后的监听。
- (void)testOnlyCurrentOwnerCanReceiveEventsAndUnregister {
    self.device.queries.firstObject(self.original, nil);
    dispatch_block_t previousHandler = self.device.pageHandler;
    NSUInteger previousChanges = self.changes;
    NSObject *nextOwner = [[NSObject alloc] init];
    __block NSUInteger nextChanges = 0;
    [self.session attachOwner:nextOwner onChange:^{
        nextChanges += 1;
    }];
    [self.session detachOwner:self.owner];
    previousHandler();
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(self.remaining, nil);
    XCTAssertNotNil(self.device.pageHandler);
    dispatch_block_t nextHandler = self.device.pageHandler;
    NSUInteger beforeEvent = nextChanges;
    nextHandler();
    XCTAssertEqual(self.device.queries.count, 3u);
    self.device.queries.lastObject(self.original, nil);
    XCTAssertGreaterThan(nextChanges, beforeEvent);
    XCTAssertEqual(self.changes, previousChanges);
    [self.session detachOwner:nextOwner];
    XCTAssertNil(self.device.pageHandler);
    nextHandler();
    XCTAssertEqual(self.device.queries.count, 3u);
}

// TC-ST-006：连接失效后，旧查询和旧入页事件不能恢复列表或下发命令。
- (void)testExpiredConnectionRejectsDelayedQueryAndPageEvent {
    dispatch_block_t delayedEvent = self.device.pageHandler;
    self.current = NO;
    self.device.queries.firstObject(self.original, nil);
    delayedEvent();
    [self.session addItems:self.remaining];
    XCTAssertEqual(self.session.items.count, 0u);
    XCTAssertFalse(self.session.isBusy);
    XCTAssertFalse(self.session.canWrite);
    XCTAssertFalse(self.session.canSend);
    XCTAssertFalse(self.session.canClear);
    XCTAssertFalse(self.session.canRefresh);
    XCTAssertEqual(self.device.queries.count, 1u);
    XCTAssertEqual(self.device.additions, 0u);
}

// TC-ST-006：相同入口已在新连接使用时，旧写入完成也不能跨连接回读。
- (void)testExpiredWriteDoesNotReadFromReconnectedDevice {
    self.device.queries.firstObject(self.original, nil);
    [self.session deleteAtIndex:1 version:self.session.version];
    XCTAssertEqual(self.device.deletions.count, 1u);
    self.current = NO;
    [self.session detachOwner:self.owner];
    TSRealtimeDanMuSession *nextSession = [[TSRealtimeDanMuSession alloc] initWithInterface:(id)self.device
                                                                               isCurrent:^BOOL{
        return YES;
    }];
    NSObject *nextOwner = [[NSObject alloc] init];
    [nextSession attachOwner:nextOwner onChange:^{}];
    XCTAssertEqual(self.device.queries.count, 2u);
    self.device.queries.lastObject(self.original, nil);
    self.device.writeCompletion(YES, nil);
    XCTAssertFalse(self.session.isBusy);
    XCTAssertEqual(self.device.queries.count, 2u);
    XCTAssertEqualObjects([nextSession.items valueForKey:@"text"], (@[@"A", @"B", @"C"]));
    XCTAssertTrue(nextSession.canWrite);
    [nextSession detachOwner:nextOwner];
}

@end
