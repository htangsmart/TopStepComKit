//
//  TSPeripheralDialCancelTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSPeripheralDialVC.h"
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialEditorSheet.h"

@interface TSPeripheralDialVC (CancelTesting)
- (void)installImportedDialWithOptions:(nullable TSDialInstallOptions *)options
                            interface:(id<TSPeripheralDialInterface>)dial
                              sdkType:(TSSDKType)sdkType;
- (void)importTapped;
@end

// 使用真实弹层和任务代次，屏蔽设备查询和页面布局。
@interface TSCloudDialTestPage : TSPeripheralDialVC
@property (nonatomic, assign) NSUInteger refreshCount;
@property (nonatomic, assign) BOOL installed;
@property (nonatomic, assign) BOOL readyToImport;
@end

@implementation TSCloudDialTestPage
- (void)viewDidLoad { [self initData]; }
- (void)renderPage {}
- (void)refreshDevice { self.refreshCount++; }
- (void)showImportSuccess { self.installed = YES; }
- (void)showImportReady { self.readyToImport = YES; }
- (BOOL)acceptsOperation:(NSUInteger)generation {
    return generation == [[self valueForKey:@"operationGeneration"] unsignedIntegerValue];
}
@end

// 按测试指定的顺序返回安装结果和取消结果。
@interface TSCloudDialTestKit : NSObject
@property (nonatomic, copy) TSDialInstallCompletionBlock installation;
@property (nonatomic, copy) TSDialInstallProgressBlock progress;
@property (nonatomic, copy) TSCompletionBlock cancellation;
@property (nonatomic, assign) NSUInteger cancelCount;
@end

@implementation TSCloudDialTestKit
- (void)installDial:(TSDialArtifact *)artifact options:(TSDialInstallOptions *)options
      progressBlock:(TSDialInstallProgressBlock)progress completion:(TSDialInstallCompletionBlock)completion {
    self.progress = progress;
    self.installation = completion;
}
- (void)cancelDialInstall:(TSCompletionBlock)completion {
    self.cancelCount++;
    self.cancellation = completion;
}
@end

@interface TSPeripheralDialCancelTests : XCTestCase
@property (nonatomic, strong) TSCloudDialTestPage *page;
@property (nonatomic, strong) TSCloudDialTestKit *kit;
@property (nonatomic, assign) TSSDKType sdkType;
@property (nonatomic, strong) NSURL *fileURL;
@end

@implementation TSPeripheralDialCancelTests

#pragma mark - 生命周期

// 每个测试独立使用一个本地导入文件。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.kit = [[TSCloudDialTestKit alloc] init];
    self.sdkType = eTSSDKTypeTPB;
    self.page = [[TSCloudDialTestPage alloc] init];
    [self.page loadViewIfNeeded];
    self.fileURL = [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]];
    XCTAssertTrue([@"dial" writeToURL:self.fileURL atomically:YES encoding:NSUTF8StringEncoding error:nil]);
    [self.page setValue:self.fileURL forKey:@"importURL"];
    [self.page setValue:@"test.bin" forKey:@"importName"];
}

// 清理本次测试文件。
- (void)tearDown {
    [NSFileManager.defaultManager removeItemAtURL:self.fileURL error:nil];
    [super tearDown];
}

#pragma mark - 测试辅助

// 点击真实弹层的取消按钮，再模拟一次重复触发。
- (void)startAndCancel {
    XCTAssertTrue(NSThread.isMainThread);
    [self.page installImportedDialWithOptions:nil interface:(id<TSPeripheralDialInterface>)self.kit sdkType:self.sdkType];
    TSDialEditorSheet *sheet = [self.page valueForKey:@"sheet"];
    [sheet.secondaryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertFalse(sheet.secondaryButton.enabled);
    XCTAssertNotNil(sheet.onSecondary);
    sheet.onSecondary();
    XCTAssertNotNil(self.kit.cancellation);
    XCTAssertNotNil(self.kit.installation);
}

// 等待页面在主线程处理已投递的回调。
- (void)verifyBusy:(BOOL)busy {
    XCTestExpectation *drained = [self expectationWithDescription:@"导入状态更新"];
    dispatch_async(dispatch_get_main_queue(), ^{ [drained fulfill]; });
    [self waitForExpectations:@[drained] timeout:1];
    XCTAssertEqual([[self.page valueForKey:@"operationInProgress"] boolValue], busy);
    XCTAssertEqual([[self.page valueForKey:@"importing"] boolValue], busy);
}

#pragma mark - 取消与安装回调

// 取消成功没有第二个回调，原文件仍可再次安装，旧结果不能结束新任务。
- (void)testAcceptedCancellationUnlocksAndPreservesFileForRetry {
    [self startAndCancel];
    XCTAssertEqual(self.kit.cancelCount, 1u);
    TSDialInstallCompletionBlock oldInstall = self.kit.installation;
    TSCompletionBlock oldCancel = self.kit.cancellation;
    oldCancel(YES, nil);
    [self verifyBusy:NO];
    XCTAssertNil([self.page valueForKey:@"sheet"]);
    XCTAssertFalse([[self.page valueForKey:@"cancellationRequested"] boolValue]);
    XCTAssertEqual(self.page.refreshCount, 1u);
    XCTAssertEqualObjects([self.page valueForKey:@"importURL"], self.fileURL);
    [self.page importTapped];
    XCTAssertTrue(self.page.readyToImport);
    [self startAndCancel];
    XCTAssertEqual(self.kit.cancelCount, 2u);
    oldInstall(eTSDialInstallResultSuccess, nil);
    oldCancel(YES, nil);
    [self verifyBusy:YES];
    XCTAssertFalse(self.page.installed);
    self.kit.cancellation(YES, nil);
    [self verifyBusy:NO];
}

// 本地任务已结束但取消应答失败时显示错误，不能继续等待。
- (void)testCancellationFailureWithNoInstallCallbackAllowsRetry {
    [self startAndCancel];
    self.kit.cancellation(NO, [NSError errorWithDomain:kTSErrorDomainDialName code:eTSErrorTimeoutError
        userInfo:@{NSLocalizedDescriptionKey: @"取消超时"}]);
    [self verifyBusy:NO];
    TSDialEditorSheet *sheet = [self.page valueForKey:@"sheet"];
    XCTAssertTrue(sheet.allowsDismissal);
    XCTAssertNotNil(sheet.onPrimary);
    XCTAssertFalse(self.page.installed);
}

// 提交后拒绝取消或任务正在结束时，原安装回调仍有效。
- (void)testRejectedCancellationKeepsProgressAndOriginalResult {
    for (NSNumber *code in @[@(eTSErrorIsBusy), @(eTSErrorNotReady)]) {
        [self startAndCancel];
        self.kit.cancellation(NO, [NSError errorWithDomain:kTSErrorDomainDialName code:code.integerValue
            userInfo:@{NSLocalizedDescriptionKey: @"取消未生效"}]);
        self.kit.progress(eTSDialInstallResultProgress, 82);
        [self verifyBusy:YES];
        TSDialEditorSheet *sheet = [self.page valueForKey:@"sheet"];
        XCTAssertTrue(sheet.secondaryButton.enabled);
        UIProgressView *progress = [self.page valueForKey:@"progressView"];
        XCTAssertEqualWithAccuracy(progress.progress, 0.82, 0.001);
        self.kit.installation(eTSDialInstallResultSuccess, nil);
        [self verifyBusy:NO];
        XCTAssertTrue(self.page.installed);
        self.page.installed = NO;
    }
}

// 取消请求还在等待时安装先失败，保留实际错误与重试入口。
- (void)testInstallFailureWinsOverLateCancellation {
    [self startAndCancel];
    self.kit.installation(eTSDialInstallResultFailed, [NSError errorWithDomain:kTSErrorDomainDialName
        code:eTSErrorProtocolMismatch userInfo:@{NSLocalizedDescriptionKey: @"设备应答不匹配"}]);
    self.kit.cancellation(NO, nil);
    [self verifyBusy:NO];
    TSDialEditorSheet *sheet = [self.page valueForKey:@"sheet"];
    XCTAssertNotNil(sheet.onPrimary);
    XCTAssertFalse([[self.page valueForKey:@"cancellationRequested"] boolValue]);
}

// 安装成功先到时，迟到的取消不能覆盖成功。
- (void)testInstallSuccessWinsOverLateCancellation {
    [self startAndCancel];
    self.kit.installation(eTSDialInstallResultSuccess, nil);
    self.kit.cancellation(YES, nil);
    [self verifyBusy:NO];
    XCTAssertTrue(self.page.installed);
    XCTAssertEqual(self.page.refreshCount, 0u);
    XCTAssertFalse([[self.page valueForKey:@"cancellationRequested"] boolValue]);
}

// 仍提供原安装回调的平台需等到安装结束。
- (void)testLegacyCancellationWaitsForOriginalResult {
    self.sdkType = eTSSDKTypeFIT;
    [self startAndCancel];
    self.kit.cancellation(YES, nil);
    [self verifyBusy:YES];
    self.kit.installation(eTSDialInstallResultFailed, nil);
    [self verifyBusy:NO];
    XCTAssertNil([self.page valueForKey:@"sheet"]);
    XCTAssertEqual(self.page.refreshCount, 1u);
}

// 旧弹层的取消动作不能作用于后来启动的任务。
- (void)testPreviousSheetCannotCancelNewInstallation {
    [self startAndCancel];
    TSDialEditorSheet *sheet = [self.page valueForKey:@"sheet"];
    dispatch_block_t previousAction = sheet.onSecondary;
    self.kit.cancellation(YES, nil);
    [self verifyBusy:NO];
    TSCloudDialTestKit *next = [[TSCloudDialTestKit alloc] init];
    [self.page installImportedDialWithOptions:nil interface:(id<TSPeripheralDialInterface>)next sdkType:self.sdkType];
    previousAction();
    XCTAssertEqual(self.kit.cancelCount, 1u);
    XCTAssertEqual(next.cancelCount, 0u);
    XCTAssertFalse([[self.page valueForKey:@"cancellationRequested"] boolValue]);
    next.installation(eTSDialInstallResultSuccess, nil);
    [self verifyBusy:NO];
}

@end
