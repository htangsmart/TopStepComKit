//
//  TSUgreenConfigSessionTests.m
//  TopStepComKit-Git_Tests
//
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import <XCTest/XCTest.h>

#import <TopStepToolKit/TopStepToolKit.h>

#import "../TopStepComKit-Git/Source/Device/Ugreen/Common/TSUgreenConfigSession.h"

// 可控制读写响应及其顺序的设备替身。
@interface TSUgreenConfigDeviceStub : NSObject <TSUgreenInterface>
// 设备当前的真实配置。
@property (nonatomic, strong) TSUgreenConfigModel *config;
// 模拟能力位变化。
@property (nonatomic, assign) BOOL supported;
// 模拟设备只确认命令但未改变实际配置。
@property (nonatomic, assign) BOOL ignoreChanges;
// 记录完整的设备操作顺序。
@property (nonatomic, strong) NSMutableArray<NSString *> *operations;
// 记录各轮实际接收的写入快照。
@property (nonatomic, strong) NSMutableArray<TSUgreenConfigModel *> *writes;
// 下一次读取的替代行为，消费后恢复正常。
@property (nonatomic, copy) void (^nextRead)(TSUgreenConfigResultBlock completion);
// 下一次写入的替代行为，消费后恢复正常。
@property (nonatomic, copy) void (^nextWrite)(TSCompletionBlock completion);
@end

@implementation TSUgreenConfigDeviceStub

#pragma mark - 生命周期

// 默认模拟支持绿联配置的设备。
- (instancetype)init {
    self = [super init];
    if (self) {
        _supported = YES;
        _operations = [NSMutableArray array];
        _writes = [NSMutableArray array];
    }
    return self;
}

#pragma mark - 设备接口

// 模块能力与配置能力一致。
- (BOOL)isSupport {
    return self.supported;
}

// 允许请求发出前撤销能力。
- (BOOL)isSupportConfig {
    return self.supported;
}

// 每次只返回设备当时的快照。
- (void)fetchConfig:(TSUgreenConfigResultBlock)completion {
    [self.operations addObject:@"read"];
    if (self.nextRead) {
        void (^reply)(TSUgreenConfigResultBlock) = self.nextRead;
        self.nextRead = nil;
        reply(completion);
    } else {
        completion([self.config copy], nil);
    }
}

// 成功时整包替换设备配置，也允许测试注入失败或迟到的响应。
- (void)setConfig:(TSUgreenConfigModel *)config completion:(TSCompletionBlock)completion {
    [self.operations addObject:@"write"];
    [self.writes addObject:[config copy]];
    if (self.nextWrite) {
        void (^reply)(TSCompletionBlock) = self.nextWrite;
        self.nextWrite = nil;
        reply(completion);
    } else {
        if (!self.ignoreChanges) {
            self.config = [config copy];
        }
        completion(YES, nil);
    }
}

@end

// 独立验证配置编辑页的会话约束、保存队列和回读结果。
@interface TSUgreenConfigSessionTests : XCTestCase
// 每个用例使用独立设备。
@property (nonatomic, strong) TSUgreenConfigDeviceStub *device;
// 当前页面的原始配置。
@property (nonatomic, strong) TSUgreenConfigModel *base;
// 模拟业务连接代次。
@property (nonatomic, assign) NSUInteger generation;
// 模拟页面、入口和设备属于原连接。
@property (nonatomic, assign) BOOL current;
// 保存测试收到的最后一个错误。
@property (nonatomic, strong) NSError *lastError;
@end

@implementation TSUgreenConfigSessionTests

#pragma mark - 生命周期

// 使用开发文档固定数据 G，各项都区别于默认值。
- (void)setUp {
    [super setUp];
    static NSUInteger nextGeneration;
    self.generation = ++nextGeneration;
    self.current = YES;
    self.base = [[TSUgreenConfigModel alloc] init];
    self.base.desktopModeEnabled = YES;
    self.base.triplePressFunction = TSUgreenTriplePressFunctionVoiceAssistant;
    self.base.alwaysOnPages = TSUgreenAlwaysOnPageAll;
    self.base.playerTheme = TSUgreenPlayerThemeAurora;
    self.base.danMuColorIndex = 1;
    self.device = [[TSUgreenConfigDeviceStub alloc] init];
    self.device.config = [self.base copy];
}

#pragma mark - 配置读改写

// TC-ST-012：先改色再改主题和反向提交必须保留彼此的改动。
- (void)testConcurrentEditorsSerializeBothOrders {
    for (NSNumber *colorFirst in @[@YES, @NO]) {
        self.device.config = [self.base copy];
        TSUgreenConfigSession *color = [self loadedSession];
        TSUgreenConfigSession *theme = [self loadedSession];
        [self.device.operations removeAllObjects];
        [self.device.writes removeAllObjects];
        TSUgreenConfigModel *colorDraft = [self colorDraft];
        TSUgreenConfigModel *themeDraft = [self.base copy];
        themeDraft.playerTheme = TSUgreenPlayerThemeDeepSea;
        if (colorFirst.boolValue) {
            [self queue:color draft:colorDraft expecting:TSUgreenSaveStepVerified];
            [self queue:theme draft:themeDraft expecting:TSUgreenSaveStepVerified];
        } else {
            [self queue:theme draft:themeDraft expecting:TSUgreenSaveStepVerified];
            [self queue:color draft:colorDraft expecting:TSUgreenSaveStepVerified];
        }
        XCTAssertEqualObjects(self.device.operations, (@[@"read"]));
        colorDraft.danMuColorIndex = 231;
        themeDraft.playerTheme = TSUgreenPlayerThemeCustom;
        [self waitForExpectationsWithTimeout:2 handler:nil];
        XCTAssertEqualObjects(self.device.operations, (@[@"read", @"write", @"read", @"read", @"write", @"read"]));
        XCTAssertEqual(self.device.writes.count, 2u);
        TSUgreenConfigModel *expected = [self colorDraft];
        expected.playerTheme = TSUgreenPlayerThemeDeepSea;
        XCTAssertEqual([TSUgreenConfigSession changedFieldsFrom:expected to:self.device.config].count, 0u);
    }
}

// TC-ST-014：设备未应用写入时，传递实际配置和差异，不自动补写。
- (void)testMismatchKeepsActualDeviceColor {
    TSUgreenConfigSession *session = [self loadedSession];
    self.device.ignoreChanges = YES;
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepMismatch];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(session.sent.danMuColorIndex, 2);
    XCTAssertEqual(session.actual.danMuColorIndex, 1);
    XCTAssertEqualObjects([TSUgreenConfigSession changedFieldsFrom:session.sent to:session.actual],
                          (@[@(TSUgreenFieldDanMuColorIndex)]));
    XCTAssertEqual(self.device.writes.count, 1u);
    XCTAssertFalse(session.requiresReload);
}

// TC-ST-014：修改主题后也必须核对未改动的颜色。
- (void)testThemeWriteDetectsUnrelatedColorChange {
    TSUgreenConfigSession *session = [self loadedSession];
    TSUgreenConfigModel *draft = [self.base copy];
    draft.playerTheme = TSUgreenPlayerThemeDeepSea;
    TSUgreenConfigModel *actual = [draft copy];
    actual.danMuColorIndex = 231;
    __weak TSUgreenConfigDeviceStub *device = self.device;
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        device.config = actual;
        completion(YES, nil);
    };
    [self queue:session draft:draft expecting:TSUgreenSaveStepMismatch];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(session.sent.danMuColorIndex, 1);
    XCTAssertEqual(session.actual.danMuColorIndex, 231);
    XCTAssertEqual(self.device.writes.count, 1u);
}

// TC-ERR-009：预读失败或缺少配置均不可发起写入。
- (void)testPrefetchFailureAndMissingPayloadStopBeforeWrite {
    TSUgreenConfigSession *session = [self loadedSession];
    NSError *failure = TSERROR_DATA_GET_FAILED(kTSErrorDomainUgreenName);
    self.device.nextRead = ^(TSUgreenConfigResultBlock completion) {
        completion(nil, failure);
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepPrefetchFailed];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.lastError, failure);
    self.device.nextRead = ^(TSUgreenConfigResultBlock completion) {
        completion(nil, nil);
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepPrefetchFailed];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.lastError.code, eTSErrorDataFormatError);
    XCTAssertEqual(self.device.writes.count, 0u);
}

// TC-ERR-009：写入已完成但回读失败时不能将请求值作为实值或继续写。
- (void)testFailedVerificationRequiresFreshRead {
    TSUgreenConfigSession *session = [self loadedSession];
    __weak TSUgreenConfigDeviceStub *device = self.device;
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        device.nextRead = ^(TSUgreenConfigResultBlock reply) {
            reply(nil, TSERROR_DATA_GET_FAILED(kTSErrorDomainUgreenName));
        };
        completion(YES, nil);
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepVerificationFailed];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertTrue(session.requiresReload);
    XCTAssertNil(session.actual);
    XCTAssertEqual(session.latest.danMuColorIndex, 1);
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepUncertain];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.device.writes.count, 1u);
    [self reload:session];
    XCTAssertFalse(session.requiresReload);
}

// TC-ERR-011：未知的设备主题和常亮位必须原样保留并阻断整包写入。
- (void)testUnknownFieldsSuppressSave {
    for (NSNumber *theme in @[@YES, @NO]) {
        self.device.config = [self.base copy];
        TSUgreenConfigSession *session = [self loadedSession];
        if (theme.boolValue) {
            self.device.config.playerTheme = (TSUgreenPlayerTheme)3;
        } else {
            self.device.config.alwaysOnPages = (TSUgreenAlwaysOnPage)4;
        }
        [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepUnknownFields];
        [self waitForExpectationsWithTimeout:2 handler:nil];
        XCTAssertTrue(session.requiresReload);
        XCTAssertEqual(session.latest.playerTheme, self.device.config.playerTheme);
        XCTAssertEqual(session.latest.alwaysOnPages, self.device.config.alwaysOnPages);
        XCTAssertEqual(self.device.writes.count, 0u);
    }
}

#pragma mark - 连接与超时

// TC-ST-011：预读回调已经到达但页面或设备变化时，必须拦截旧配置。
- (void)testSessionEndsAfterPrefetchBeforeWrite {
    TSUgreenConfigSession *session = [self loadedSession];
    __weak typeof(self) weakSelf = self;
    self.device.nextRead = ^(TSUgreenConfigResultBlock completion) {
        completion(weakSelf.base, nil);
        weakSelf.current = NO;
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.device.writes.count, 0u);
    XCTAssertNil(session.actual);
}

// TC-ST-011：断开再连接同一设备时，原队首与排队中草稿同时作废。
- (void)testReconnectionCancelsOldQueueAndIgnoresLateSuccess {
    TSUgreenConfigSession *active = [self loadedSession];
    TSUgreenConfigSession *queued = [self loadedSession];
    __block TSUgreenConfigResultBlock lateReply;
    self.device.nextRead = ^(TSUgreenConfigResultBlock completion) {
        lateReply = [completion copy];
    };
    [self queue:active draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    [self queue:queued draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    self.generation++;
    TSUgreenConfigSession *newSession = [self loadedSession];
    XCTAssertNotNil(lateReply);
    if (lateReply) {
        lateReply(self.base, nil);
    }
    [self queue:newSession draft:[self colorDraft] expecting:TSUgreenSaveStepVerified];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertTrue(active.requiresReload);
    XCTAssertTrue(queued.requiresReload);
    XCTAssertEqual(self.device.writes.count, 1u);
    XCTAssertEqual(newSession.actual.danMuColorIndex, 2);
}

// TC-ST-011：写后原设备已经离线时不得借用其他连接执行回读。
- (void)testEntryChangesAfterWriteBeforeVerification {
    TSUgreenConfigSession *session = [self loadedSession];
    [self.device.operations removeAllObjects];
    __weak typeof(self) weakSelf = self;
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        completion(YES, nil);
        weakSelf.current = NO;
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqualObjects(self.device.operations, (@[@"read", @"write"]));
    XCTAssertNil(session.actual);
}

// TC-ST-011：入口能力消失或当前页退出都不能导致排队中的旧草稿继续发包。
- (void)testQueuedEditorCannotWriteAfterCapabilityLoss {
    TSUgreenConfigSession *active = [self loadedSession];
    TSUgreenConfigSession *queued = [self loadedSession];
    [self.device.operations removeAllObjects];
    [self queue:active draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    [self queue:queued draft:[self colorDraft] expecting:TSUgreenSaveStepInvalidated];
    self.device.supported = NO;
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqualObjects(self.device.operations, (@[@"read"]));
}

// TC-ERR-013：认证中、资料准备和目标待确认应区别于断开状态。
- (void)testPreparingStateAndNotReadyError {
    XCTAssertTrue([TSUgreenConfigSession isPreparingForTransition:YES connected:NO ready:NO]);
    XCTAssertTrue([TSUgreenConfigSession isPreparingForTransition:NO connected:YES ready:NO]);
    XCTAssertFalse([TSUgreenConfigSession isPreparingForTransition:NO connected:YES ready:YES]);
    XCTAssertFalse([TSUgreenConfigSession isPreparingForTransition:NO connected:NO ready:NO]);
    TSUgreenConfigSession *session = [self loadedSession];
    self.device.nextRead = ^(TSUgreenConfigResultBlock completion) {
        completion(nil, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorNotReady, kEMsgNotReadyName));
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepPrefetchFailed];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.lastError.code, eTSErrorNotReady);
    [self reload:session];
    XCTAssertEqual(self.device.writes.count, 0u);
}

// TC-ERR-014：厂商先于 SDK 返回超时，不能继续排队写，也不能让迟到成功触发回读。
- (void)testVendorTimeoutInvalidatesAllEditorsUntilExplicitReload {
    TSUgreenConfigSession *active = [self loadedSession];
    TSUgreenConfigSession *queued = [self loadedSession];
    [self.device.operations removeAllObjects];
    NSError *timeout = [NSError errorWithDomain:@"Vendor" code:20004
                                      userInfo:@{NSLocalizedDescriptionKey: @"Command timeout"}];
    __block TSCompletionBlock lateCompletion;
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        lateCompletion = [completion copy];
        completion(NO, timeout);
    };
    __block NSError *original;
    XCTestExpectation *failed = [self expectationWithDescription:@"原样交付厂商超时"];
    [active saveFrom:self.base to:[self colorDraft] progress:^(TSUgreenSaveStep step, NSError *error) {
        if (step == TSUgreenSaveStepUncertain) {
            original = error;
            [failed fulfill];
        }
    }];
    [self queue:queued draft:[self colorDraft] expecting:TSUgreenSaveStepUncertain];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(original, timeout);
    XCTAssertTrue(active.requiresReload);
    XCTAssertTrue(queued.requiresReload);
    XCTAssertEqualObjects(self.device.operations, (@[@"read", @"write"]));
    if (lateCompletion) {
        lateCompletion(YES, nil);
    }
    [self reload:active];
    XCTAssertFalse(active.requiresReload);
    XCTAssertTrue(queued.requiresReload);
    XCTAssertEqualObjects(self.device.operations, (@[@"read", @"write", @"read"]));
    [self queue:active draft:[self colorDraft] expecting:TSUgreenSaveStepVerified];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.device.writes.count, 2u);
    XCTAssertEqual(active.actual.danMuColorIndex, 2);
}

// TC-ERR-014：后台超时与重复成功只产生一次终态，回读不能在错误后启动。
- (void)testBackgroundTimeoutAndDuplicateSuccessCompleteOnce {
    TSUgreenConfigSession *session = [self loadedSession];
    [self.device.operations removeAllObjects];
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
            completion(NO, TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorTimeoutError, kTSErrorTimeoutName));
            completion(YES, nil);
        });
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepUncertain];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqual(self.lastError.code, eTSErrorTimeoutError);
    XCTAssertTrue(session.requiresReload);
    XCTAssertNil(session.actual);
    XCTAssertEqualObjects(self.device.operations, (@[@"read", @"write"]));
}

// TC-ERR-010：失败且无错误时保留未同步状态，并生成绿联域错误。
- (void)testWriteFailureWithoutDetailsUsesConfigurationError {
    TSUgreenConfigSession *session = [self loadedSession];
    self.device.nextWrite = ^(TSCompletionBlock completion) {
        completion(NO, nil);
    };
    [self queue:session draft:[self colorDraft] expecting:TSUgreenSaveStepUncertain];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertEqualObjects(self.lastError.domain, kTSErrorDomainUgreenName);
    XCTAssertEqual(self.lastError.code, eTSErrorDataSetFailed);
    XCTAssertTrue(session.requiresReload);
    XCTAssertNil(session.actual);
}

// TC-E-009：在 UInt8 转换前拒绝负数、溢出和非十进制输入。
- (void)testPaletteIndexInputUsesWholeByteRange {
    XCTAssertEqualObjects([TSUgreenConfigSession colorIndexFromText:@"0"], @0);
    XCTAssertEqualObjects([TSUgreenConfigSession colorIndexFromText:@"231"], @231);
    XCTAssertEqualObjects([TSUgreenConfigSession colorIndexFromText:@"255"], @255);
    for (NSString *invalid in @[@"", @"-1", @"+1", @"256", @"257", @"2.5", @"0xF", @"99999999999999999999"]) {
        XCTAssertNil([TSUgreenConfigSession colorIndexFromText:invalid]);
    }
}

#pragma mark - 私有方法

// 建立共享同一连接代次的独立页面，完成首次读取。
- (TSUgreenConfigSession *)loadedSession {
    NSUInteger generation = self.generation;
    __weak typeof(self) weakSelf = self;
    TSUgreenConfigSession *session = [[TSUgreenConfigSession alloc] initWithInterface:self.device
        generation:generation isCurrent:^BOOL{
            return weakSelf.current && weakSelf.generation == generation;
        }];
    XCTAssertTrue(session.requiresReload);
    [self reload:session];
    return session;
}

// 使用真实读取回调恢复保存资格，不使用固定延迟。
- (void)reload:(TSUgreenConfigSession *)session {
    XCTestExpectation *read = [self expectationWithDescription:@"完整读取设备配置"];
    read.assertForOverFulfill = YES;
    [session fetchConfig:^(TSUgreenConfigModel *config, NSError *error) {
        XCTAssertTrue(NSThread.isMainThread);
        XCTAssertNil(error);
        XCTAssertNotNil(config);
        [read fulfill];
    }];
    [self waitForExpectationsWithTimeout:2 handler:nil];
    XCTAssertFalse(session.requiresReload);
}

// 生成仅修改颜色的草稿。
- (TSUgreenConfigModel *)colorDraft {
    TSUgreenConfigModel *draft = [self.base copy];
    draft.danMuColorIndex = 2;
    return draft;
}

// 在真实保存队列上提交一次修改，只允许一次预期终态。
- (void)queue:(TSUgreenConfigSession *)session
        draft:(TSUgreenConfigModel *)draft
    expecting:(TSUgreenSaveStep)expected {
    XCTestExpectation *finished = [self expectationWithDescription:@"保存操作结束"];
    finished.assertForOverFulfill = YES;
    __weak typeof(self) weakSelf = self;
    [session saveFrom:self.base to:draft progress:^(TSUgreenSaveStep step, NSError *error) {
        XCTAssertTrue(NSThread.isMainThread);
        if (step == TSUgreenSaveStepPrefetching || step == TSUgreenSaveStepWriting ||
            step == TSUgreenSaveStepVerifying) {
            return;
        }
        weakSelf.lastError = error;
        XCTAssertEqual(step, expected);
        [finished fulfill];
    }];
}

@end
