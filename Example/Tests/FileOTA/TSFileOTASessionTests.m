//
//  TSFileOTASessionTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>

#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../../TopStepComKit-Git/Source/Device/FileOTA/TSFileOTASession.h"
#import "../../TopStepComKit-Git/Source/Device/FileOTA/TSFileOTAArtworkView.h"
#import "../../TopStepComKit-Git/Source/Device/FileOTA/TSFileOTAVC.h"
#import "../../TopStepComKit-Git/Source/Device/FileOTA/TSFileOTASheetVC.h"

@interface TSFileOTASheetVC (GuideTesting)
// 复用实际须知行的布局。
- (UIStackView *)guideList;
@end

// 只替换外部依赖，调用生产会话的检查、进度、终态和连接处理。
@interface TSFileOTASession (Testing)
- (instancetype)initPrivate;
- (TSDeviceConnectionSnapshot *)currentSnapshot;
- (id<TSFirmwareUpgradeInterface>)firmwareProvider;
- (void)connectionChanged:(NSNotification *)notification;
@end

@interface TSFileOTATestProvider : NSObject <TSFirmwareUpgradeInterface>
// 检查、下发及取消命令的实际次数。
@property (nonatomic, assign) NSUInteger checkCount;
@property (nonatomic, assign) NSUInteger transferCount;
@property (nonatomic, assign) NSUInteger cancelCount;
// 用例控制回调顺序，模拟异步事件交错。
@property (nonatomic, copy) TSCompletionBlock checkCompletion;
@property (nonatomic, copy) TSFileTransferProgressBlock progressBlock;
@property (nonatomic, copy) TSFileTransferSuccessBlock successBlock;
@property (nonatomic, copy) TSFileTransferFailureBlock failureBlock;
@property (nonatomic, copy) TSCompletionBlock cancelCompletion;
@end

@implementation TSFileOTATestProvider

#pragma mark - 协议实现

// 测试设备支持主固件升级。
- (BOOL)isSupport {
    return YES;
}

// 暂存检查回调。
- (void)checkFirmwareUpgradeConditions:(TSFileTransferModel *)model completion:(TSCompletionBlock)completion {
    self.checkCount++;
    self.checkCompletion = completion;
}

// 接受任务但不访问设备。
- (void)startFirmwareUpgrade:(TSFileTransferModel *)model
                    progress:(TSFileTransferProgressBlock)progress
                     success:(TSFileTransferSuccessBlock)success
                     failure:(TSFileTransferFailureBlock)failure {
    self.transferCount++;
    self.progressBlock = progress;
    self.successBlock = success;
    self.failureBlock = failure;
}

// 取消响应和原任务终态可独立返回。
- (void)cancelFirmwareUpgrade:(TSCompletionBlock)completion {
    self.cancelCount++;
    self.cancelCompletion = completion;
}

@end

@interface TSFileOTATestSession : TSFileOTASession
// 可替换的连接快照和固件协议实现。
@property (nonatomic, strong) TSDeviceConnectionSnapshot *testSnapshot;
@property (nonatomic, strong) TSFileOTATestProvider *testProvider;
@end

@implementation TSFileOTATestSession

#pragma mark - 依赖注入

// 测试只读取当前用例的设备。
- (TSDeviceConnectionSnapshot *)currentSnapshot {
    return self.testSnapshot;
}

// 隔离真实 SDK。
- (id<TSFirmwareUpgradeInterface>)firmwareProvider {
    return self.testProvider;
}

@end

@interface TSFileOTAVC (Testing)
// 被测页面的任务与进度控件。
@property (nonatomic, strong) TSFileOTASession *session;
@property (nonatomic, strong) TSFileOTAArtworkView *artwork;
@end

@interface TSFileOTATestPage : TSFileOTAVC
@end

@implementation TSFileOTATestPage

// 仅替换会话来源，仍由真实页面建立订阅、布局与进度显示。
- (void)initData {}

@end

@interface TSFileOTASessionTests : XCTestCase
// 每条用例使用独立会话与设备。
@property (nonatomic, strong) TSFileOTATestSession *session;
@property (nonatomic, strong) TSFileOTATestProvider *provider;
@property (nonatomic, strong) TSPeripheral *device;
// 仅清理用例自己写入的文件。
@property (nonatomic, copy) NSURL *fileURL;
@end

@implementation TSFileOTASessionTests

#pragma mark - 生命周期

// 在主线程创建有内容的固件文件，选包本身不会触发升级。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    XCTAssertTrue(NSThread.isMainThread);
    self.device = [[TSPeripheral alloc] init];
    self.device.systemInfo.mac = @"00:11:22:33:44:55";
    self.device.projectInfo.firmVersion = @"2.3.1";
    self.provider = [[TSFileOTATestProvider alloc] init];
    self.session = [[TSFileOTATestSession alloc] initPrivate];
    self.session.testProvider = self.provider;
    self.session.testSnapshot = [self snapshotForDevice:self.device generation:7];
    NSString *name = [NSUUID.UUID.UUIDString stringByAppendingPathExtension:@"bin"];
    self.fileURL = [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:name]];
    XCTAssertTrue([[@"firmware" dataUsingEncoding:NSUTF8StringEncoding] writeToURL:self.fileURL atomically:YES]);
    [self.session selectFileURL:self.fileURL];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseReady);
    XCTAssertFalse(self.session.hasMenuStatus);
    XCTAssertEqual(self.provider.checkCount, 0u);
}

// 排空回调并断开替身保存的强引用。
- (void)tearDown {
    [self drainMainQueue];
    self.provider.checkCompletion = nil;
    self.provider.cancelCompletion = nil;
    self.provider.progressBlock = nil;
    self.provider.successBlock = nil;
    self.provider.failureBlock = nil;
    self.session = nil;
    self.provider = nil;
    if (self.fileURL && [NSFileManager.defaultManager fileExistsAtPath:self.fileURL.path]) {
        XCTAssertTrue([NSFileManager.defaultManager removeItemAtURL:self.fileURL error:nil]);
    }
    [super tearDown];
}

#pragma mark - 测试输入

// 通过真实连接快照控制就绪状态和会话代次。
- (TSDeviceConnectionSnapshot *)snapshotForDevice:(TSPeripheral *)device generation:(NSUInteger)generation {
    return [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:device ? eTSBleStateConnected : eTSBleStateDisconnected
        peripheral:device error:nil hasBinding:YES sessionReady:device != nil connectionGeneration:generation];
}

// 仅触发被测会话，避免向应用其他监听者广播测试连接。
- (void)deliverConnection:(TSDeviceConnectionSnapshot *)snapshot {
    self.session.testSnapshot = snapshot;
    [self.session connectionChanged:[NSNotification notificationWithName:TSDeviceConnectionSnapshotDidChangeNotification
        object:nil userInfo:@{TSDeviceConnectionSnapshotUserInfoKey: snapshot}]];
}

// 等待已入队的生产回调执行完毕。
- (void)drainMainQueue {
    XCTestExpectation *delivery = [self expectationWithDescription:@"OTA 主队列回调"];
    dispatch_async(dispatch_get_main_queue(), ^{ [delivery fulfill]; });
    [self waitForExpectations:@[delivery] timeout:1];
}

// 发起一次完整的条件检查，正常进入传输。
- (void)beginTransfer {
    [self.session start];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseChecking);
    XCTAssertNotNil(self.provider.checkCompletion);
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseTransferring);
    XCTAssertNotNil(self.provider.progressBlock);
    XCTAssertNotNil(self.provider.successBlock);
    XCTAssertNotNil(self.provider.failureBlock);
}

// 模拟协议公开错误。
- (NSError *)errorWithCode:(NSInteger)code {
    return [NSError errorWithDomain:kTSErrorDomainFileOTAName code:code
                           userInfo:@{NSLocalizedDescriptionKey: @"测试错误"}];
}

#pragma mark - 文件与提交

// 导入后文件失效时重新选择，空文件和不支持的扩展名均不得送到 SDK。
- (void)testInvalidFileDoesNotReachProvider {
    XCTAssertTrue([NSData.data writeToURL:self.fileURL atomically:YES]);
    [self.session start];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseInvalidFile);
    XCTAssertNil(self.session.fileURL);
    [self.session selectFileURL:[self.fileURL URLByAppendingPathExtension:@"txt"]];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseInvalidFile);
    XCTAssertFalse(self.session.hasMenuStatus);
    XCTAssertEqual(self.provider.checkCount, 0u);
}

// 连点、选包、确认结果及重复检查回调均不能绕开同一任务。
- (void)testCheckingAndTransferRejectDuplicateSubmissions {
    [self.session start];
    XCTAssertTrue(self.session.hasMenuStatus);
    [self.session selectFileURL:[self.fileURL URLByAppendingPathExtension:@"txt"]];
    [self.session start];
    [self.session acknowledge];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseChecking);
    XCTAssertEqualObjects(self.session.fileURL, self.fileURL);
    XCTAssertNotNil(self.provider.checkCompletion);
    self.provider.checkCompletion(YES, nil);
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    [self.session start];
    XCTAssertEqual(self.provider.checkCount, 1u);
    XCTAssertEqual(self.provider.transferCount, 1u);
    XCTAssertTrue(self.session.isActive);
}

// 同一手表重新连接后，即使连接通知晚于检查回调，也禁止自动下发。
- (void)testGenerationChangeInvalidatesPendingCheck {
    [self.session start];
    self.session.testSnapshot = [self snapshotForDevice:self.device generation:8];
    XCTAssertNotNil(self.provider.checkCompletion);
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.provider.transferCount, 0u);
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseFailed);
}

// 切换设备即清除旧包，同代次不能替代身份校验。
- (void)testDifferentDeviceCannotInheritPendingFile {
    [self.session start];
    TSPeripheral *otherDevice = [[TSPeripheral alloc] init];
    otherDevice.systemInfo.mac = @"00:11:22:33:44:66";
    [self deliverConnection:[self snapshotForDevice:otherDevice generation:7]];
    XCTAssertNotNil(self.provider.checkCompletion);
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.provider.transferCount, 0u);
    XCTAssertFalse(self.session.hasMenuStatus);
    XCTAssertNil(self.session.fileURL);
}

#pragma mark - 状态保留

// 返回后原页面应能释放，新页面直接读取继续推进的任务。
- (void)testPageRecreationRestoresLatestProgressWithoutResubmission {
    [self beginTransfer];
    self.provider.progressBlock(eTSFileTransferStatusProgress, 46);
    [self drainMainQueue];
    __weak TSFileOTATestPage *releasedPage;
    @autoreleasepool {
        TSFileOTATestPage *page = [[TSFileOTATestPage alloc] init];
        page.session = self.session;
        [page loadViewIfNeeded];
        releasedPage = page;
        XCTAssertEqual(page.artwork.progress, 46);
    }
    XCTAssertNil(releasedPage);
    self.provider.progressBlock(eTSFileTransferStatusProgress, 76);
    [self drainMainQueue];
    TSFileOTATestPage *restored = [[TSFileOTATestPage alloc] init];
    restored.session = self.session;
    [restored loadViewIfNeeded];
    XCTAssertEqual(restored.artwork.phase, TSFileOTAPhaseTransferring);
    XCTAssertEqual(restored.artwork.progress, 76);
    self.provider.progressBlock(eTSFileTransferStatusProgress, 86);
    [self drainMainQueue];
    XCTAssertEqual(restored.artwork.progress, 86);
    XCTAssertEqual(self.provider.transferCount, 1u);
}

// 100% 仅代表传输完成，成功后仍应保留结果直到明确确认。
- (void)testFullProgressWaitsForSuccessAndAcknowledgement {
    [self beginTransfer];
    self.provider.progressBlock(eTSFileTransferStatusProgress, 100);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseWaiting);
    XCTAssertTrue(self.session.isActive);
    XCTAssertFalse(self.session.canCancel);
    self.provider.successBlock(eTSFileTransferStatusSuccess);
    self.provider.failureBlock(eTSFileTransferStatusFailed, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseSuccess);
    XCTAssertTrue(self.session.hasMenuStatus);
    XCTAssertNil(self.session.confirmedVersion);
    self.device.projectInfo.firmVersion = @"2.4.0";
    [self deliverConnection:[self snapshotForDevice:self.device generation:8]];
    XCTAssertEqualObjects(self.session.confirmedVersion, @"2.4.0");
    [self.session acknowledge];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseIdle);
    XCTAssertFalse(self.session.hasMenuStatus);
    XCTAssertNil(self.session.fileURL);
}

// 暂时断连只改变展示阶段，回连后仍消费原回调。
- (void)testReconnectPreservesProgressWithoutAnotherStart {
    [self beginTransfer];
    self.provider.progressBlock(eTSFileTransferStatusProgress, 46);
    [self drainMainQueue];
    [self deliverConnection:[self snapshotForDevice:nil generation:7]];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseReconnecting);
    XCTAssertTrue(self.session.hasMenuStatus);
    XCTAssertFalse(self.session.canCancel);
    XCTAssertEqual(self.session.progress, 46);
    [self deliverConnection:[self snapshotForDevice:self.device generation:8]];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseTransferring);
    self.provider.progressBlock(eTSFileTransferStatusProgress, 65);
    self.provider.progressBlock(eTSFileTransferStatusProgress, 20);
    [self drainMainQueue];
    XCTAssertEqual(self.session.progress, 65);
    XCTAssertEqual(self.provider.transferCount, 1u);
}

#pragma mark - 取消及重试

// 拒绝取消不结束传输，设备仍可继续上报成功。
- (void)testRejectedCancellationKeepsOriginalTask {
    [self beginTransfer];
    [self.session cancel];
    [self.session cancel];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseCancelling);
    XCTAssertEqual(self.provider.cancelCount, 1u);
    XCTAssertNotNil(self.provider.cancelCompletion);
    self.provider.cancelCompletion(NO, [self errorWithCode:eTSErrorNotSupport]);
    self.provider.progressBlock(eTSFileTransferStatusProgress, 61);
    [self drainMainQueue];
    XCTAssertTrue(self.session.cancellationDeclined);
    XCTAssertFalse(self.session.canCancel);
    XCTAssertEqual(self.session.progress, 61);
    self.provider.successBlock(eTSFileTransferStatusSuccess);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseSuccess);
}

// 已取消任务的旧回调不能污染后来的升级。
- (void)testConfirmedCancellationIgnoresLateCallbacksAcrossRetry {
    [self beginTransfer];
    TSFileTransferSuccessBlock oldSuccess = self.provider.successBlock;
    TSFileTransferFailureBlock oldFailure = self.provider.failureBlock;
    TSFileTransferProgressBlock oldProgress = self.provider.progressBlock;
    [self.session cancel];
    XCTAssertNotNil(self.provider.cancelCompletion);
    self.provider.cancelCompletion(YES, nil);
    oldSuccess(eTSFileTransferStatusSuccess);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseCancelled);
    XCTAssertTrue(self.session.hasMenuStatus);
    [self beginTransfer];
    oldProgress(eTSFileTransferStatusProgress, 96);
    oldFailure(eTSFileTransferStatusCanceled, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseTransferring);
    XCTAssertEqual(self.session.progress, 0);
    XCTAssertEqual(self.provider.transferCount, 2u);
}

// 失败原因保留到重试，重试必须重新检查。
- (void)testFailureRetainsReasonAndRetryRepeatsCheck {
    [self beginTransfer];
    NSError *error = [self errorWithCode:eTSErrorTimeoutError];
    self.provider.failureBlock(eTSFileTransferStatusFailed, error);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseFailed);
    XCTAssertEqualObjects(self.session.failureReason, error.localizedDescription);
    XCTAssertTrue(self.session.hasMenuStatus);
    [self beginTransfer];
    XCTAssertEqual(self.provider.checkCount, 2u);
    XCTAssertEqual(self.provider.transferCount, 2u);
    XCTAssertNil(self.session.failureReason);
}

// 设备条件恢复后先回到待确认，只有下一次明确开始才能下发。
- (void)verifyManualRecheckForCode:(NSInteger)code phase:(TSFileOTAPhase)phase {
    [self.session start];
    XCTAssertNotNil(self.provider.checkCompletion);
    self.provider.checkCompletion(NO, [self errorWithCode:code]);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, phase);
    XCTAssertTrue(self.session.hasMenuStatus);
    [self.session start];
    XCTAssertEqual(self.provider.checkCount, 1u);
    [self.session recheck];
    XCTAssertEqual(self.provider.checkCount, 2u);
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseReady);
    XCTAssertTrue(self.session.hasMenuStatus);
    XCTAssertEqual(self.provider.transferCount, 0u);
    [self beginTransfer];
    XCTAssertEqual(self.provider.transferCount, 1u);
}

// 繁忙解除不会自动上传。
- (void)testBusyRequiresManualStartAfterRecheck {
    [self verifyManualRecheckForCode:eTSErrorIsBusy phase:TSFileOTAPhaseBusy];
}

// 离线点击及重查期间掉线均不得绕过后续的手动确认。
- (void)testReconnectDuringBusyRecheckDoesNotAuthorizeTransfer {
    [self.session start];
    self.provider.checkCompletion(NO, [self errorWithCode:eTSErrorIsBusy]);
    [self drainMainQueue];
    [self deliverConnection:[self snapshotForDevice:nil generation:7]];
    [self.session recheck];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseBusy);
    XCTAssertEqual(self.provider.checkCount, 1u);
    [self deliverConnection:[self snapshotForDevice:self.device generation:8]];
    [self.session recheck];
    [self deliverConnection:[self snapshotForDevice:nil generation:8]];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseFailed);
    [self deliverConnection:[self snapshotForDevice:self.device generation:9]];
    [self.session start];
    self.provider.checkCompletion(YES, nil);
    [self drainMainQueue];
    XCTAssertEqual(self.session.phase, TSFileOTAPhaseReady);
    XCTAssertEqual(self.provider.transferCount, 0u);
}

// 电量达标不会自动上传。
- (void)testLowBatteryRequiresManualStartAfterRecheck {
    [self verifyManualRecheckForCode:eTSErrorLowBattery phase:TSFileOTAPhaseLowBattery];
}

// 序号不得占据半行，四条正文应保持相同缩进并用满可用宽度。
- (void)testGuideListUsesCompactNumberColumn {
    TSFileOTASheetVC *sheet = [[TSFileOTASheetVC alloc] initWithKind:TSFileOTASheetKindGuide
                                                           session:self.session confirmation:nil];
    for (NSNumber *screenWidth in @[@320, @375, @390]) {
        UIStackView *list = [sheet guideList];
        CGFloat width = screenWidth.doubleValue - 44;
        CGSize size = [list systemLayoutSizeFittingSize:CGSizeMake(width, 0)
                         withHorizontalFittingPriority:UILayoutPriorityRequired
                               verticalFittingPriority:UILayoutPriorityFittingSizeLevel];
        list.frame = CGRectMake(0, 0, width, size.height);
        [list layoutIfNeeded];
        XCTAssertEqual(list.arrangedSubviews.count, 4u);
        CGFloat column = 18;
        for (UIStackView *row in list.arrangedSubviews) {
            UILabel *number = (UILabel *)row.arrangedSubviews.firstObject;
            column = MAX(column, ceil(number.intrinsicContentSize.width));
        }
        for (UIStackView *row in list.arrangedSubviews) {
            UIView *body = row.arrangedSubviews.lastObject;
            XCTAssertEqualWithAccuracy(CGRectGetMinX(body.frame), column + 4, 1);
            XCTAssertEqualWithAccuracy(CGRectGetMaxX(body.frame), width, 1);
        }
    }
}

@end
