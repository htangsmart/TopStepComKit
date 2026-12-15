//
//  TSRealtimeDanMuPageTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>

#import "TSRealtimeDanMuDraft.h"
#import "TSRealtimeDanMuSession.h"
#import "TSRealtimeDanMuVC.h"

// 调用真实页面的订阅交接逻辑，不初始化 SDK 或修改全局连接状态。
@interface TSRealtimeDanMuVC (SubscriptionTesting)
// 当前页面订阅的会话。
@property (nonatomic, strong) TSRealtimeDanMuSession *session;
// 页面本地编辑的批次。
@property (nonatomic, strong) NSMutableArray<TSRealtimeDanMuDraft *> *drafts;
// 草稿页的发送或刷新按钮。
@property (nonatomic, strong) UIButton *primaryButton;
// 按实际会话更新按钮。
- (void)refreshFooter;
// 提交前核对页面与会话。
- (BOOL)acceptsSession:(TSRealtimeDanMuSession *)session version:(NSUInteger)version;
// 离开弹幕页面时交还监听。
- (void)releaseSubscription;
// 接收连接变化，清理不再有效的会话。
- (void)connectionChanged:(NSNotification *)notification;
@end

// 独立测试页面用注入的会话校验身份，无需占用应用的前台页面。
@interface TSDanMuFooterPage : TSRealtimeDanMuVC
@end

@implementation TSDanMuFooterPage

// 保留真实的会话和版本检查，测试不依赖全局导航栈。
- (BOOL)acceptsSession:(TSRealtimeDanMuSession *)session version:(NSUInteger)version {
    return self.session == session && session.isCurrent && session.version == version;
}

@end

// 首次回读超时，随后手动刷新返回空列表。
@interface TSDanMuPageDevice : NSObject
// 记录实际写入次数，确保返回页面后不会自动重试。
@property (nonatomic, assign) NSUInteger writes;
// 按顺序区分首次加载、核对和手动刷新。
@property (nonatomic, assign) NSUInteger reads;
// 模拟用户进入全局颜色页后才收到的写入结果。
@property (nonatomic, copy) TSCompletionBlock reply;
// 当前设备入页监听。
@property (nonatomic, copy) dispatch_block_t listener;
@end

@implementation TSDanMuPageDevice

#pragma mark - 模拟设备接口

// 记录页面是否已释放监听。
- (void)registerDeviceDidEnterDanMuPage:(dispatch_block_t)listener {
    self.listener = listener;
}

// 进入页面和手动刷新成功，写后回读超时。
- (void)fetchDanMuItems:(TSDanMuListResultBlock)completion {
    self.reads++;
    if (self.reads == 2) {
        completion(nil, [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut
                                        userInfo:@{NSLocalizedDescriptionKey: @"回读超时"}]);
    } else {
        completion(@[], nil);
    }
}

// 暂缓写入结果，等待页面离开。
- (void)addDanMuItems:(NSArray<TSDanMuItem *> *)items completion:(TSCompletionBlock)completion {
    self.writes++;
    self.reply = completion;
}

@end

// 验证页面持有会话的实际生命周期，避免测试自身的强引用掩盖丢失核对状态的问题。
@interface TSRealtimeDanMuPageTests : XCTestCase
@end

@implementation TSRealtimeDanMuPageTests

#pragma mark - 草稿页底栏

// 由真实会话驱动底栏，不使用蓝牙或定时等待。
- (TSDanMuFooterPage *)draftPageForDevice:(TSDanMuPageDevice *)device {
    TSDanMuFooterPage *page = [[TSDanMuFooterPage alloc] init];
    TSRealtimeDanMuDraft *draft = [TSRealtimeDanMuDraft defaultDraft];
    draft.text = @"今天也要元气满满";
    page.drafts = [NSMutableArray arrayWithObject:draft];
    page.session = [[TSRealtimeDanMuSession alloc] initWithInterface:(id)device isCurrent:^BOOL{
        return YES;
    }];
    __weak TSDanMuFooterPage *weakPage = page;
    [page.session attachOwner:page onChange:^{
        [weakPage refreshFooter];
    }];
    return page;
}

// 普通刷新失败时，有效草稿继续允许发送，空草稿仍需禁用。
- (void)testOrdinaryReadFailureKeepsValidDraftSendable {
    TSDanMuPageDevice *device = [[TSDanMuPageDevice alloc] init];
    TSDanMuFooterPage *page = [self draftPageForDevice:device];
    [page.session refresh];
    XCTAssertNotNil(page.session.lastError);
    XCTAssertTrue(page.primaryButton.enabled);
    page.drafts.firstObject.text = @"";
    [page refreshFooter];
    XCTAssertFalse(page.primaryButton.enabled);
    page.drafts.firstObject.text = @"下一条";
    [page refreshFooter];
    XCTAssertTrue(page.primaryButton.enabled);
    [page.primaryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(device.writes, 1u);
    XCTAssertFalse(page.primaryButton.enabled);
    device.reply = nil;
    [page releaseSubscription];
}

// 回读超时后原按钮只刷新，核对完成才能再次主动发送。
- (void)testDraftButtonRetriesReadWithoutResending {
    TSDanMuPageDevice *device = [[TSDanMuPageDevice alloc] init];
    TSDanMuFooterPage *page = [self draftPageForDevice:device];
    UIButton *button = page.primaryButton;
    NSString *sendTitle = button.currentTitle;
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertFalse(button.enabled);
    XCTAssertNotNil(device.reply);
    if (device.reply) {
        device.reply(YES, nil);
        device.reply = nil;
    }
    XCTAssertTrue(page.session.requiresRefresh);
    XCTAssertTrue(button.enabled);
    XCTAssertEqualObjects(button.currentTitle, NSLocalizedString(@"realtime_danmu.action.verify", nil));
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(device.reads, 3u);
    XCTAssertEqual(device.writes, 1u);
    XCTAssertFalse(page.session.requiresRefresh);
    XCTAssertTrue(button.enabled);
    XCTAssertEqualObjects(button.currentTitle, sendTitle);
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(device.writes, 2u);
    device.reply = nil;
    [page releaseSubscription];
}

#pragma mark - 页面交接

// 从颜色页返回后保留原操作及差异，仅在用户明确刷新后恢复写入。
- (void)testPageRetainsVerificationAfterDeviceReleasesCompletion {
    TSRealtimeDanMuVC *page = [[TSRealtimeDanMuVC alloc] init];
    TSDanMuPageDevice *device = [[TSDanMuPageDevice alloc] init];
    __weak TSRealtimeDanMuSession *previous = nil;
    @autoreleasepool {
        page.session = [[TSRealtimeDanMuSession alloc] initWithInterface:(id)device isCurrent:^BOOL{
            return YES;
        }];
        previous = page.session;
        [page.session attachOwner:page onChange:^{}];
        [page.session addItems:@[[TSDanMuItem itemWithText:@"早上好"]]];
        [page releaseSubscription];
        XCTAssertNil(device.listener);
        XCTAssertNil(page.session);
        XCTAssertNotNil(device.reply);
        if (device.reply) {
            device.reply(YES, nil);
            device.reply = nil;
        }
    }
    XCTAssertNotNil(previous);
    [previous attachOwner:page onChange:^{}];
    XCTAssertEqual(previous.lastError.code, NSURLErrorTimedOut);
    XCTAssertFalse(previous.canWrite);
    XCTAssertEqual(device.reads, 2u);
    [previous refresh];
    XCTAssertTrue(previous.mismatch);
    XCTAssertGreaterThan(previous.differences.count, 0u);
    XCTAssertTrue(previous.canWrite);
    XCTAssertEqual(device.writes, 1u);
    [previous detachOwner:page];
}

// 离页期间连接换代时，页面必须释放旧列表和旧会话。
- (void)testSuspendedPageReleasesSessionOnConnectionChange {
    TSRealtimeDanMuVC *page = [[TSRealtimeDanMuVC alloc] init];
    TSDanMuPageDevice *device = [[TSDanMuPageDevice alloc] init];
    __block BOOL current = YES;
    __weak TSRealtimeDanMuSession *previous = nil;
    @autoreleasepool {
        page.session = [[TSRealtimeDanMuSession alloc] initWithInterface:(id)device isCurrent:^BOOL{
            return current;
        }];
        previous = page.session;
        [page.session attachOwner:page onChange:^{}];
        [page releaseSubscription];
    }
    @autoreleasepool {
        XCTAssertNotNil(previous);
        current = NO;
        [page connectionChanged:[NSNotification notificationWithName:@"ConnectionChanged" object:nil]];
    }
    XCTAssertNil(previous);
    XCTAssertNil(device.listener);
    XCTAssertEqual(device.reads, 1u);
    XCTAssertEqual(device.writes, 0u);
}

@end
