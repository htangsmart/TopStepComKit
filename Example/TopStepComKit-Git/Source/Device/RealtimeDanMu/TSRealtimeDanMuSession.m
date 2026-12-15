//
//  TSRealtimeDanMuSession.m
//  TopStepComKit_Example
//

#import "TSRealtimeDanMuSession.h"

#import <TopStepToolKit/TopStepToolKit.h>

/** 单删索引按当前接口约定限制在有符号字节的非负范围内。 */
static const NSInteger kTSMaxDanMuDeleteIndex = 127;

/** 仅在主线程维护一次连接内的订阅、请求和写后核对状态。 */
@interface TSRealtimeDanMuSession ()

/** 本次连接使用的弹幕入口。 */
@property (nonatomic, strong) id<TSRealtimeDanMuInterface> interface;
/** 发包和处理结果前核对连接身份。 */
@property (nonatomic, copy) BOOL (^checkConnection)(void);
/** 当前监听所属页面。 */
@property (nonatomic, weak) id owner;
/** 每次交接都更新，防止已排队的旧事件进入新页面。 */
@property (nonatomic, assign) NSUInteger subscription;
/** 仅通知当前页面刷新。 */
@property (nonatomic, copy) dispatch_block_t onChange;
/** 最近一次回读的完整列表，未取到可靠数据时为 nil。 */
@property (nonatomic, copy) NSArray<TSDanMuItem *> *snapshot;
/** 选择依赖的列表版本。 */
@property (nonatomic, assign, readwrite) NSUInteger version;
/** 最新请求序号，用于排除迟到和重复的完成回调。 */
@property (nonatomic, assign) NSUInteger request;
/** 正在读取列表。 */
@property (nonatomic, assign) BOOL reading;
/** 从提交写入到首次核对结束期间独占写权限。 */
@property (nonatomic, assign) BOOL writing;
/** 预期列表或无历史快照时提交的追加批次，读取失败时保留到手动刷新。 */
@property (nonatomic, copy) NSArray<TSDanMuItem *> *expectedItems;
/** 追加前没有历史列表时，只能核对本次批次和设备列表的末尾。 */
@property (nonatomic, assign) BOOL verifyAppendedBatch;
/** 清除前没有历史列表时，只核对这个范围内是否仍有条目。 */
@property (nonatomic, copy, nullable) NSNumber *scopeToVerify;
/** 写入未确认或回读失败时等待新列表，独立于普通查询和日志消费。 */
@property (nonatomic, assign, readwrite) BOOL requiresRefresh;
/** 尚未交给当前页面记录的写指令名称。 */
@property (nonatomic, copy) NSString *pendingCommand;
/** 指令成功后单独记录核对结果，直到页面取得该结果。 */
@property (nonatomic, assign) BOOL pendingVerification;
/** 仅在页面内展示的逐项差异，可能包含弹幕原文。 */
@property (nonatomic, copy, readwrite) NSArray<NSString *> *differences;
/** 当前设备缺少查询能力。 */
@property (nonatomic, assign) BOOL queryUnsupported;
/** 当前设备缺少单删能力。 */
@property (nonatomic, assign) BOOL deleteUnsupported;
/** 回读是否与预期不一致。 */
@property (nonatomic, assign, readwrite) BOOL mismatch;
/** 最近一次失败信息。 */
@property (nonatomic, strong, readwrite) NSError *lastError;
/** 显示给用户的操作状态。 */
@property (nonatomic, copy, readwrite) NSString *message;

@end

@implementation TSRealtimeDanMuSession

#pragma mark - 生命周期

/** 固定入口实例，避免跨连接继续提交。 */
- (instancetype)initWithInterface:(id<TSRealtimeDanMuInterface>)interface
                        isCurrent:(BOOL (^)(void))isCurrent {
    self = [super init];
    if (self) {
        _interface = interface;
        _checkConnection = [isCurrent copy];
        _message = @"";
        _differences = @[];
    }
    return self;
}

#pragma mark - 公开方法

/** 新页面接管单一监听，保留同一连接正在执行的写入和核对。 */
- (void)attachOwner:(id)owner onChange:(dispatch_block_t)onChange {
    self.owner = owner;
    self.onChange = onChange;
    NSUInteger subscription = ++self.subscription;
    if (![self checkCurrent]) {
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self.interface registerDeviceDidEnterDanMuPage:^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        // 同一轮读取可处理连续的入页通知，避免旧结果不断被新请求作废。
        if (strongSelf.owner && strongSelf.subscription == subscription && !strongSelf.isBusy) {
            [strongSelf refresh];
        }
    }];
    if (self.writing || self.queryUnsupported) {
        [self notifyOwner];
        return;
    }
    BOOL hadSnapshot = self.snapshot != nil;
    self.snapshot = nil;
    self.version++;
    if (self.pendingCommand || self.pendingVerification || self.expectedItems || self.requiresRefresh) {
        // 先交付离页期间的结果。失败留给用户手动核对，成功也要重新读取才能使用位置。
        [self notifyOwner];
        if (!hadSnapshot || self.subscription != subscription) {
            return;
        }
    }
    [self refresh];
}

/** 退出旧页面不能清除新页面的注册或中断写后核对。 */
- (void)detachOwner:(id)owner {
    if (self.owner != owner) {
        return;
    }
    self.subscription++;
    self.owner = nil;
    self.onChange = nil;
    [self.interface registerDeviceDidEnterDanMuPage:nil];
    if (!self.writing) {
        if (self.reading && self.expectedItems) {
            self.message = NSLocalizedString(@"realtime_danmu.state.pending", nil);
        }
        self.reading = NO;
        self.request++;
        self.snapshot = nil;
        self.version++;
    }
}

/** 消费两阶段结果，页面暂时离开时保留尚未交付的部分。 */
- (void)consumeWriteResults:(void (^)(BOOL, NSString *, NSString *))handler {
    if (!self.owner || !self.isCurrent || (self.writing && !self.reading)) {
        return;
    }
    NSString *command = self.pendingCommand;
    BOOL verifying = self.pendingVerification;
    if (!command && !verifying) {
        return;
    }
    self.pendingCommand = nil;
    BOOL completed = !self.writing;
    if (completed) {
        self.pendingVerification = NO;
    }
    NSString *detail = self.message;
    NSError *error = self.lastError;
    BOOL success = !error && !self.mismatch;
    if (command && verifying) {
        handler(YES, command, NSLocalizedString(@"realtime_danmu.log.completed", nil));
    }
    if (completed) {
        if (error) {
            detail = [NSString stringWithFormat:@"%@ (%ld) · %@", detail, (long)error.code, error.localizedDescription];
        }
        handler(success, verifying ? NSLocalizedString(@"realtime_danmu.log.verify", nil) : command, detail);
    }
}

/** 设备入页和手动刷新共用查询入口，写入期间由写后回读接管。 */
- (void)refresh {
    if (self.owner && [self checkCurrent] && self.canRefresh) {
        [self readList];
    }
}

/** 按设备原顺序保留位置，相同文本也各占一个索引。 */
- (NSArray<NSNumber *> *)indicesForScope:(TSDanMuClearScope)scope {
    NSMutableArray<NSNumber *> *indices = [NSMutableArray array];
    [self.snapshot enumerateObjectsUsingBlock:^(TSDanMuItem *item, NSUInteger index, BOOL *stop) {
        if (scope == TSDanMuClearScopeAll ||
            (scope == TSDanMuClearScopeMine && item.type == TSDanMuTypeMine) ||
            (scope == TSDanMuClearScopeFriend && item.type == TSDanMuTypeFriend)) {
            [indices addObject:@(index)];
        }
    }];
    return indices.copy;
}

/** 数值范围和当前列表长度都必须有效。 */
- (BOOL)canDeleteAtIndex:(NSInteger)index {
    return self.canWrite && !self.deleteUnsupported && index >= 0 &&
           index <= kTSMaxDanMuDeleteIndex && (NSUInteger)index < self.snapshot.count;
}

/** 复制批次，防止用户继续编辑草稿影响待核对的数据。 */
- (void)addItems:(NSArray<TSDanMuItem *> *)items {
    if (![self checkCurrent] || !self.canSend || !items.count) {
        return;
    }
    NSArray *batch = [[NSArray alloc] initWithArray:items copyItems:YES];
    NSArray *expected = self.snapshot ? [self.snapshot arrayByAddingObjectsFromArray:batch] : batch;
    self.pendingCommand = [NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.log.action.send", nil),
                           (long)batch.count];
    [self.interface addDanMuItems:batch completion:[self beginWriteExpecting:expected deleting:NO clearScope:nil]];
}

/** 按用户确认时所属的列表版本和完整索引删除。 */
- (void)deleteAtIndex:(NSInteger)index version:(NSUInteger)version {
    if (![self checkCurrent] || version != self.version || ![self canDeleteAtIndex:index]) {
        return;
    }
    NSMutableArray *expected = self.snapshot.mutableCopy;
    [expected removeObjectAtIndex:(NSUInteger)index];
    self.pendingCommand = [NSString stringWithFormat:@"%@ #%ld", NSLocalizedString(@"realtime_danmu.action.delete", nil),
                           (long)index + 1];
    [self.interface deleteDanMuAtIndex:index completion:[self beginWriteExpecting:expected deleting:YES clearScope:nil]];
}

/** 按归属预测清除结果，不使用筛选后的行号。 */
- (void)clearScope:(TSDanMuClearScope)scope {
    if (![self checkCurrent] || !self.canClear ||
        (scope != TSDanMuClearScopeAll && scope != TSDanMuClearScopeMine && scope != TSDanMuClearScopeFriend)) {
        return;
    }
    NSMutableArray *expected = self.snapshot.mutableCopy;
    for (NSNumber *index in [self indicesForScope:scope].reverseObjectEnumerator) {
        [expected removeObjectAtIndex:index.unsignedIntegerValue];
    }
    NSArray<NSString *> *titles = @[NSLocalizedString(@"realtime_danmu.clear.all", nil),
                                    NSLocalizedString(@"realtime_danmu.clear.mine", nil),
                                    NSLocalizedString(@"realtime_danmu.clear.friend", nil)];
    self.pendingCommand = [NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.log.action.clear", nil),
                           titles[scope]];
    [self.interface clearDanMuWithScope:scope
                             completion:[self beginWriteExpecting:expected ?: @[] deleting:NO clearScope:@(scope)]];
}

#pragma mark - 私有方法

/** 失效时让持有页面重新判断入口，不向新设备转发旧请求。 */
- (BOOL)checkCurrent {
    if (self.isCurrent) {
        return YES;
    }
    self.request++;
    self.version++;
    self.reading = NO;
    self.writing = NO;
    self.snapshot = nil;
    self.expectedItems = nil;
    self.requiresRefresh = NO;
    self.pendingCommand = nil;
    self.pendingVerification = NO;
    self.differences = @[];
    [self notifyOwner];
    return NO;
}

/** 仅更新仍持有订阅的页面。 */
- (void)notifyOwner {
    if (self.owner && self.onChange) {
        self.onChange();
    }
}

/** 只将工具层弹幕域的不支持错误视作能力缺失，底层同码错误仍可重试。 */
- (BOOL)isUnsupportedError:(NSError *)error {
    return error.code == eTSErrorNotSupport && [error.domain isEqualToString:kTSErrorDomainRealtimeDanMuName];
}

/** 先作废在途查询和原选择，再下发一条写命令。 */
- (TSCompletionBlock)beginWriteExpecting:(NSArray<TSDanMuItem *> *)expected
                               deleting:(BOOL)deleting
                             clearScope:(nullable NSNumber *)clearScope {
    NSUInteger request = ++self.request;
    self.version++;
    self.expectedItems = expected;
    self.verifyAppendedBatch = !self.hasSnapshot && !clearScope && !deleting;
    self.scopeToVerify = self.hasSnapshot ? nil : clearScope;
    self.pendingVerification = NO;
    self.differences = @[];
    self.reading = NO;
    self.writing = YES;
    self.lastError = nil;
    self.mismatch = NO;
    self.message = NSLocalizedString(@"realtime_danmu.state.writing", nil);
    [self notifyOwner];

    // SDK 在主线程完成一次。页面交接期间保留本次写入，直到回读结束。
    return ^(BOOL success, NSError *error) {
        if (request != self.request || ![self checkCurrent]) {
            return;
        }
        self.request++;
        if (!success || error) {
            self.writing = NO;
            self.lastError = error ?: TSERROR_DATA_SET_FAILED(kTSErrorDomainRealtimeDanMuName);
            self.expectedItems = nil;
            if (deleting && [self isUnsupportedError:error]) {
                self.deleteUnsupported = YES;
                self.message = NSLocalizedString(@"realtime_danmu.state.no_delete", nil);
            } else {
                self.snapshot = nil;
                self.requiresRefresh = !self.queryUnsupported;
                self.message = NSLocalizedString(@"realtime_danmu.state.write_failed", nil);
            }
            [self notifyOwner];
        } else if (self.queryUnsupported) {
            self.writing = NO;
            self.expectedItems = nil;
            self.message = NSLocalizedString(@"realtime_danmu.state.unverifiable", nil);
            [self notifyOwner];
        } else {
            self.pendingVerification = YES;
            [self readList];
        }
    };
}

/** 只接纳当前会话、当前版本的最新一次查询结果，错误也遵循同一规则。 */
- (void)readList {
    NSUInteger request = ++self.request;
    NSUInteger version = self.version;
    self.reading = YES;
    self.differences = @[];
    self.mismatch = NO;
    self.lastError = nil;
    self.message = self.expectedItems ? NSLocalizedString(@"realtime_danmu.state.verifying", nil)
                                      : NSLocalizedString(@"realtime_danmu.state.loading", nil);
    [self notifyOwner];
    [self.interface fetchDanMuItems:^(NSArray<TSDanMuItem *> *items, NSError *error) {
        if (request != self.request || version != self.version || ![self checkCurrent]) {
            return;
        }
        self.request++;
        self.version++;
        self.reading = NO;
        self.writing = NO;
        if (!items || error) {
            self.snapshot = nil;
            self.lastError = error ?: TSERROR_DATA_ERROR(kTSErrorDomainRealtimeDanMuName);
            self.queryUnsupported = [self isUnsupportedError:error];
            self.requiresRefresh = !self.queryUnsupported && (self.requiresRefresh || self.expectedItems != nil);
            if (self.queryUnsupported) {
                self.message = self.expectedItems ? NSLocalizedString(@"realtime_danmu.state.unverifiable", nil)
                                                  : NSLocalizedString(@"realtime_danmu.state.no_query", nil);
                self.expectedItems = nil;
            } else {
                self.message = self.expectedItems ? NSLocalizedString(@"realtime_danmu.state.pending", nil)
                                                  : NSLocalizedString(@"realtime_danmu.state.read_failed", nil);
            }
        } else {
            self.snapshot = [[NSArray alloc] initWithArray:items copyItems:YES];
            self.requiresRefresh = !self.owner && self.expectedItems != nil;
            self.message = [self readbackMessage];
            // 离页期间取得的快照不能直接解锁单删，返回后用新快照继续核对同一批次。
            if (self.owner) {
                self.expectedItems = nil;
            }
        }
        [self notifyOwner];
    }];
}

/** 对照每个原始位置的六个字段，缺少整条记录时标明缺失的一侧。 */
- (NSArray<NSString *> *)differencesAtIndex:(NSUInteger)index expected:(nullable TSDanMuItem *)expected {
    TSDanMuItem *actual = index < self.snapshot.count ? self.snapshot[index] : nil;
    NSMutableArray<NSString *> *changes = [NSMutableArray array];
    void (^compare)(NSString *, id, id) = ^(NSString *field, id requested, id received) {
        if (![requested isEqual:received]) {
            [changes addObject:[NSString stringWithFormat:@"#%lu %@  %@ → %@",
                                (unsigned long)index + 1, field, requested, received]];
        }
    };
    NSString *expectedText = expected ? [NSString stringWithFormat:@"“%@”", expected.text] : @"—";
    NSString *actualText = actual ? [NSString stringWithFormat:@"“%@”", actual.text] : @"—";
    compare(NSLocalizedString(@"realtime_danmu.section.content", nil), expectedText, actualText);
    if (expected && actual) {
        compare(NSLocalizedString(@"realtime_danmu.section.owner", nil), @(expected.type), @(actual.type));
        compare(NSLocalizedString(@"realtime_danmu.appearance.font_size", nil), @(expected.fontSize), @(actual.fontSize));
        compare(NSLocalizedString(@"realtime_danmu.appearance.speed", nil), @(expected.speed), @(actual.speed));
        compare(NSLocalizedString(@"realtime_danmu.section.animation", nil), @(expected.animation), @(actual.animation));
        compare(NSLocalizedString(@"realtime_danmu.position.y", nil), @(expected.yCoordinate), @(actual.yCoordinate));
    }
    return changes;
}

/** 优先提示数量变化，同时保留每个位置的字段差异供页面展开。 */
- (NSString *)readbackMessage {
    if (self.expectedItems) {
        NSMutableArray<NSString *> *changes = [NSMutableArray array];
        NSString *summary = nil;
        // 无历史快照时无法推断其余条目，核对清除范围或追加批次即可。
        if (self.scopeToVerify) {
            for (NSNumber *index in [self indicesForScope:self.scopeToVerify.integerValue]) {
                [changes addObjectsFromArray:[self differencesAtIndex:index.unsignedIntegerValue expected:nil]];
            }
            self.differences = changes;
            self.mismatch = changes.count > 0;
            return self.mismatch ? NSLocalizedString(@"realtime_danmu.state.scope_not_empty", nil)
                                 : NSLocalizedString(@"realtime_danmu.state.scope_empty", nil);
        }
        NSUInteger offset = 0;
        if (self.verifyAppendedBatch && self.snapshot.count > self.expectedItems.count) {
            offset = self.snapshot.count - self.expectedItems.count;
        }
        NSUInteger actualCount = self.snapshot.count - offset;
        if (actualCount != self.expectedItems.count) {
            summary = [NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.state.different_count", nil),
                       (long)self.expectedItems.count, (long)actualCount];
            [changes addObject:summary];
        }
        NSUInteger count = MAX(actualCount, self.expectedItems.count);
        for (NSUInteger index = 0; index < count; index++) {
            TSDanMuItem *expected = index < self.expectedItems.count ? self.expectedItems[index] : nil;
            NSArray<NSString *> *fields = [self differencesAtIndex:offset + index expected:expected];
            if (fields.count && !summary) {
                summary = [NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.state.different_item", nil),
                           (long)(offset + index) + 1];
            }
            [changes addObjectsFromArray:fields];
        }
        self.differences = changes;
        self.mismatch = changes.count > 0;
        if (!self.mismatch && self.verifyAppendedBatch) {
            return NSLocalizedString(@"realtime_danmu.state.batch_matches", nil);
        }
        return summary ?: NSLocalizedString(@"realtime_danmu.state.verified", nil);
    }
    if (self.deleteUnsupported) {
        return NSLocalizedString(@"realtime_danmu.state.no_delete", nil);
    }
    return [NSString stringWithFormat:NSLocalizedString(@"realtime_danmu.state.loaded", nil),
            (long)self.snapshot.count];
}

#pragma mark - 属性访问

/** 未取得快照时不提供可选记录，空态文案由查询结果决定。 */
- (NSArray<TSDanMuItem *> *)items {
    return self.snapshot ?: @[];
}

/** 按原设备、连接代次和实例核对有效性。 */
- (BOOL)isCurrent {
    return self.checkConnection();
}

/** 区分设备明确返回空列表和没有可用列表。 */
- (BOOL)hasSnapshot {
    return self.snapshot != nil;
}

/** 只有尚未结束的写入和待确认结果占用写权限，普通读取不阻塞新的操作。 */
- (BOOL)canWrite {
    return self.owner && !self.writing && !self.requiresRefresh && self.isCurrent;
}

/** 追加不依赖历史列表，单独检查发送入口。 */
- (BOOL)canSend {
    return self.canWrite && [self.interface respondsToSelector:@selector(addDanMuItems:completion:)];
}

/** 范围清除使用设备归属规则，不依赖本地索引。 */
- (BOOL)canClear {
    return self.canWrite && [self.interface respondsToSelector:@selector(clearDanMuWithScope:completion:)];
}

/** 普通查询允许被更新的请求取代，写后核对不允许被打断。 */
- (BOOL)canRefresh {
    return self.owner && !self.writing && !self.queryUnsupported && self.isCurrent;
}

/** 汇总页面正在等待的设备操作。 */
- (BOOL)isBusy {
    return self.reading || self.writing;
}

/** 首次回读与写入共用互斥状态，日志单独记录两个结果。 */
- (BOOL)isVerifying {
    return self.writing && self.reading;
}

@end
