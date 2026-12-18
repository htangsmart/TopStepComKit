//
//  TSUgreenConfigSession.m
//  TopStepComKit_Example
//
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSUgreenConfigSession.h"

#import <TopStepToolKit/TopStepToolKit.h>

// 同一次连接的所有编辑页共用保存顺序和重新读取的检查点。
@interface TSUgreenSaveQueue : NSObject
// 每次需要用户重新核对时递增，使所有旧草稿失效。
@property (nonatomic, assign) NSUInteger revision;
// 仅队首可以读改写，结束后再唤醒下一页。
@property (nonatomic, strong) NSMutableArray<TSUgreenConfigSession *> *pending;
@end

@implementation TSUgreenSaveQueue
@end

// 编辑页只保存本次连接的入口和用户提交的快照。
@interface TSUgreenConfigSession ()
// 本页的设备接口。
@property (nonatomic, strong) id<TSUgreenInterface> interface;
// 每一步发包前和回调后检查原页面、入口和连接。
@property (nonatomic, copy) BOOL (^isCurrent)(void);
// 当前连接持有队列，切换连接后队列不再接受请求。
@property (nonatomic, weak) TSUgreenSaveQueue *queue;
// 最近一次主动读取所对应的检查点。
@property (nonatomic, assign) NSUInteger readRevision;
// 只有完整读取过有效配置的页面才允许保存。
@property (nonatomic, assign) BOOL hasValidRead;
// 单个编辑页不并发提交。
@property (nonatomic, assign) BOOL busy;
// 每个 SDK 回调只能推进一次。
@property (nonatomic, assign) NSUInteger request;
// 加入保存队列时的字段改动。
@property (nonatomic, copy) NSArray<NSNumber *> *changes;
// 等待写入的草稿快照。
@property (nonatomic, strong) TSUgreenConfigModel *draft;
// 预读所得的原始配置。
@property (nonatomic, strong, readwrite) TSUgreenConfigModel *latest;
// 合并后下发的配置。
@property (nonatomic, strong, readwrite) TSUgreenConfigModel *sent;
// 设备回读实值。
@property (nonatomic, strong, readwrite) TSUgreenConfigModel *actual;
// 当前保存的阶段与结果回调。
@property (nonatomic, copy) TSUgreenSaveProgressBlock progress;
@end

@implementation TSUgreenConfigSession

#pragma mark - 生命周期

// Demo 同时只有一条有效连接，换代后旧队列不能继续使用新连接。
- (instancetype)initWithInterface:(id<TSUgreenInterface>)interface
                       generation:(NSUInteger)generation
                        isCurrent:(BOOL (^)(void))isCurrent {
    self = [super init];
    if (self) {
        static NSUInteger activeGeneration;
        static TSUgreenSaveQueue *activeQueue;
        if (!activeQueue || activeGeneration != generation) {
            NSArray<TSUgreenConfigSession *> *obsolete = [activeQueue.pending copy];
            [activeQueue.pending removeAllObjects];
            activeGeneration = generation;
            activeQueue = [[TSUgreenSaveQueue alloc] init];
            activeQueue.pending = [NSMutableArray array];
            for (TSUgreenConfigSession *session in obsolete) {
                [session cancelPendingSave];
            }
        }
        _queue = activeQueue;
        _interface = interface;
        _isCurrent = [isCurrent copy];
    }
    return self;
}

#pragma mark - 公开方法

// 首次读取、未知字段、同一连接其他页面写入结果不确定时均需重新读取。
- (BOOL)requiresReload {
    return !self.hasValidRead || !self.queue || self.readRevision != self.queue.revision;
}

// 页面只在连接就绪后发包，准备阶段不应显示已断开。
+ (BOOL)isPreparingForTransition:(BOOL)transitioning connected:(BOOL)connected ready:(BOOL)ready {
    return !ready && (transitioning || connected);
}

// 读取结果必须属于发起时的会话和检查点，旧读请求不能解除后续超时造成的限制。
- (void)fetchConfig:(TSUgreenConfigResultBlock)completion {
    if (self.busy) {
        completion(nil, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorIsBusy, kEMsgIsBusyName));
        return;
    }
    if (![self isAvailable]) {
        completion(nil, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorUnConnected, kEMsgUnConnectedName));
        return;
    }

    self.busy = YES;
    NSUInteger revision = self.queue.revision;
    __weak typeof(self) weakSelf = self;
    [self readDevice:^(TSUgreenConfigModel *config, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        strongSelf.busy = NO;
        if (![strongSelf isAvailable]) {
            completion(nil, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorUnConnected, kEMsgUnConnectedName));
            return;
        }
        if (strongSelf.queue.revision != revision) {
            completion(nil, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorIsBusy, kEMsgIsBusyName));
            return;
        }
        if (config) {
            strongSelf.readRevision = revision;
            strongSelf.hasValidRead = ![config doesModelHasError];
        }
        completion(config, error);
    }];
}

// 入队时只固定用户修改的字段，轮到本次保存才读取设备值。
- (void)saveFrom:(TSUgreenConfigModel *)base
              to:(TSUgreenConfigModel *)draft
        progress:(TSUgreenSaveProgressBlock)progress {
    if (self.busy) {
        progress(TSUgreenSaveStepRejected, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorIsBusy, kEMsgIsBusyName));
        return;
    }
    if (![self isAvailable]) {
        progress(TSUgreenSaveStepInvalidated, nil);
        return;
    }
    if (self.requiresReload) {
        progress(TSUgreenSaveStepUncertain, nil);
        return;
    }
    TSUgreenConfigModel *snapshot = [draft copy];
    if (!base || !snapshot || [base doesModelHasError] || [snapshot doesModelHasError]) {
        progress(TSUgreenSaveStepRejected, TSERROR_INVALID_PARAM(kTSErrorDomainUgreenName));
        return;
    }
    self.busy = YES;
    self.draft = snapshot;
    self.changes = [TSUgreenConfigSession changedFieldsFrom:base to:snapshot];
    self.latest = nil;
    self.sent = nil;
    self.actual = nil;
    self.progress = progress;
    [self.queue.pending addObject:self];
    if (self.queue.pending.count == 1) {
        [self startSave];
    }
}

#pragma mark - 字段

/** 整包保存和回读核对的五个字段。 */
+ (NSArray<NSNumber *> *)allFields {
    return @[@(TSUgreenFieldDesktopMode), @(TSUgreenFieldTriplePress), @(TSUgreenFieldAlwaysOnPages),
             @(TSUgreenFieldPlayerTheme), @(TSUgreenFieldDanMuColorIndex)];
}

// 在转成 UInt8 之前按十进制逐位检查，禁止符号、非数字及截断溢出。
+ (nullable NSNumber *)colorIndexFromText:(NSString *)text {
    if (!text.length) {
        return nil;
    }
    NSUInteger value = 0;
    for (NSUInteger index = 0; index < text.length; index++) {
        unichar digit = [text characterAtIndex:index];
        if (digit < '0' || digit > '9') {
            return nil;
        }
        value = value * 10 + (digit - '0');
        if (value > UINT8_MAX) {
            return nil;
        }
    }
    return @(value);
}

/** 比较用取值 */
+ (NSString *)compareValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model {
    switch (field) {
        case TSUgreenFieldDesktopMode:   return model.isDesktopModeEnabled ? @"1" : @"0";
        case TSUgreenFieldTriplePress:   return [NSString stringWithFormat:@"%ld", (long)model.triplePressFunction];
        case TSUgreenFieldAlwaysOnPages: return [NSString stringWithFormat:@"%lu", (unsigned long)model.alwaysOnPages];
        case TSUgreenFieldPlayerTheme:   return [NSString stringWithFormat:@"%ld", (long)model.playerTheme];
        case TSUgreenFieldDanMuColorIndex: return @(model.danMuColorIndex).stringValue;
    }
    return @"";
}

/** 变化了的字段 */
+ (NSArray<NSNumber *> *)changedFieldsFrom:(TSUgreenConfigModel *)from to:(TSUgreenConfigModel *)to {
    NSMutableArray<NSNumber *> *fields = [NSMutableArray array];
    for (NSNumber *field in [self allFields]) {
        TSUgreenField identifier = field.integerValue;
        if (![[self compareValueOfField:identifier model:from] isEqualToString:[self compareValueOfField:identifier model:to]]) {
            [fields addObject:field];
        }
    }
    return fields;
}

/** 拷贝一个字段 */
+ (void)copyField:(TSUgreenField)field from:(TSUgreenConfigModel *)source to:(TSUgreenConfigModel *)target {
    switch (field) {
        case TSUgreenFieldDesktopMode:   target.desktopModeEnabled = source.isDesktopModeEnabled; break;
        case TSUgreenFieldTriplePress:   target.triplePressFunction = source.triplePressFunction; break;
        case TSUgreenFieldAlwaysOnPages: target.alwaysOnPages = source.alwaysOnPages; break;
        case TSUgreenFieldPlayerTheme:   target.playerTheme = source.playerTheme; break;
        case TSUgreenFieldDanMuColorIndex: target.danMuColorIndex = source.danMuColorIndex; break;
    }
}

#pragma mark - 私有方法

// 入口变化、能力消失、换设备和页面关闭时都不能继续发命令。
- (BOOL)isAvailable {
    return self.queue && self.isCurrent() && [self.interface isSupportConfig];
}

// 更换连接时主动结束旧队列，不让旧设备的超时或迟到回调影响新请求。
- (void)cancelPendingSave {
    self.queue = nil;
    self.request++;
    if (self.progress) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
    }
}

// 每次回调只能推进一次，空结果不得被默认模型替代。
- (void)readDevice:(TSUgreenConfigResultBlock)completion {
    NSUInteger request = ++self.request;
    __weak typeof(self) weakSelf = self;
    [self.interface fetchConfig:^(TSUgreenConfigModel *config, NSError *error) {
        TSUgreenConfigModel *response = [config copy];
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || request != strongSelf.request) {
                return;
            }
            strongSelf.request++;
            if (!response || error) {
                completion(nil, error ?: TSERROR_DATA_ERROR(kTSErrorDomainUgreenName));
            } else {
                completion(response, nil);
            }
        });
    }];
}

// 队首再次检查会话和写入结果，不能让已排队的保存越过重新读取的要求。
- (void)startSave {
    if (![self isAvailable]) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
        return;
    }
    if (self.requiresReload) {
        [self finish:TSUgreenSaveStepUncertain error:nil];
        return;
    }
    self.progress(TSUgreenSaveStepPrefetching, nil);
    if (![self isAvailable]) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self readDevice:^(TSUgreenConfigModel *config, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (![strongSelf isAvailable]) {
            [strongSelf finish:TSUgreenSaveStepInvalidated error:nil];
        } else if (error) {
            [strongSelf finish:TSUgreenSaveStepPrefetchFailed error:error];
        } else {
            strongSelf.latest = config;
            [strongSelf mergeAndWrite];
        }
    }];
}

// 拒绝会破坏未知字段的整包写入，仅按已编辑字段合并。
- (void)mergeAndWrite {
    if ([self.latest doesModelHasError]) {
        self.hasValidRead = NO;
        [self finish:TSUgreenSaveStepUnknownFields error:nil];
        return;
    }
    TSUgreenConfigModel *merged = [self.latest copy];
    for (NSNumber *field in self.changes) {
        [TSUgreenConfigSession copyField:field.integerValue from:self.draft to:merged];
    }
    self.sent = merged;
    self.progress(TSUgreenSaveStepWriting, nil);
    if (![self isAvailable]) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
        return;
    }
    NSUInteger request = ++self.request;
    __weak typeof(self) weakSelf = self;
    [self.interface setConfig:[merged copy] completion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (!strongSelf || request != strongSelf.request) {
                return;
            }
            strongSelf.request++;
            [strongSelf handleWrite:success error:error];
        });
    }];
}

// 仅本地明确拒绝的指令可保留草稿。厂商超时及其他未知错误都要先恢复读取。
- (void)handleWrite:(BOOL)success error:(NSError *)error {
    if (!success || error) {
        BOOL rejected = [error.domain isEqualToString:kTSErrorDomainUgreenName] &&
            (error.code == eTSErrorInvalidParam || error.code == eTSErrorNotReady ||
             error.code == eTSErrorNotSupport || error.code == eTSErrorIsBusy);
        if (!rejected) {
            self.queue.revision++;
        }
        [self finish:rejected ? TSUgreenSaveStepRejected : TSUgreenSaveStepUncertain
               error:error ?: TSERROR_DATA_SET_FAILED(kTSErrorDomainUgreenName)];
        return;
    }
    if (![self isAvailable]) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
        return;
    }
    self.progress(TSUgreenSaveStepVerifying, nil);
    if (![self isAvailable]) {
        [self finish:TSUgreenSaveStepInvalidated error:nil];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [self readDevice:^(TSUgreenConfigModel *config, NSError *readError) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (readError) {
            strongSelf.queue.revision++;
            [strongSelf finish:TSUgreenSaveStepVerificationFailed error:readError];
        } else if (![strongSelf isAvailable]) {
            [strongSelf finish:TSUgreenSaveStepInvalidated error:nil];
        } else {
            strongSelf.actual = config;
            strongSelf.hasValidRead = ![config doesModelHasError];
            BOOL differs = [TSUgreenConfigSession changedFieldsFrom:strongSelf.sent to:config].count > 0;
            [strongSelf finish:differs ? TSUgreenSaveStepMismatch : TSUgreenSaveStepVerified error:nil];
        }
    }];
}

// 先清除本轮回调，再交给下一位。回调内再次提交的保存也遵守队列顺序。
- (void)finish:(TSUgreenSaveStep)step error:(nullable NSError *)error {
    TSUgreenSaveProgressBlock progress = self.progress;
    if (!progress) {
        return;
    }
    self.progress = nil;
    self.busy = NO;
    self.changes = nil;
    self.draft = nil;
    TSUgreenSaveQueue *queue = self.queue;
    progress([self isAvailable] ? step : TSUgreenSaveStepInvalidated, error);
    if (queue.pending.firstObject == self) {
        [queue.pending removeObjectAtIndex:0];
        if (queue.pending.count) {
            dispatch_async(dispatch_get_main_queue(), ^{
                [queue.pending.firstObject startSave];
            });
        }
    }
}

@end
