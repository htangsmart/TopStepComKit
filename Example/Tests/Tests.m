//  TopStepComKit-GitTests.m
//  TopStepComKit-GitTests
//
//  Created by rd@hetangsmart.com on 05/08/2025.
//  Copyright (c) 2025 rd@hetangsmart.com. All rights reserved.
//

@import XCTest;

#import <TopStepAIKit/TopStepAIKit.h>

#import "../TopStepComKit-Git/Source/Device/AIKit/Assistant/Session/TSAIChatDeviceSessionState.h"
#import "../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../TopStepComKit-Git/Source/Ble/TSDeviceBindingStore.h"
#import "../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialTimePositionView.h"
#import "../TopStepComKit-Git/Source/Device/AIWatchFace/TSAIWatchFaceDemoCoordinator.h"
#import "../TopStepComKit-Git/Source/Device/AIWatchFace/TSAIWatchFaceVC.h"
#import "../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialImageCropVC.h"
#import "../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialPreviewView.h"

@interface TSAIChatDeviceSessionStateTests : XCTestCase

@end

@interface TSDeviceConnectionSnapshotTests : XCTestCase

@end

@implementation TSDeviceConnectionSnapshotTests

/** 验证业务就绪必须同时满足 SDK、BLE、设备和会话准备条件 */
- (void)testReadyRequiresAllConnectionLayers {
    TSDeviceConnectionSnapshot *snapshot =
        [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                            activeSDKType:eTSSDKTypeFIT
                                          connectionState:eTSBleStateConnected
                                               peripheral:[[TSPeripheral alloc] init]
                                                    error:nil
                                               hasBinding:YES
                                             sessionReady:YES
                                     connectionGeneration:1];

    XCTAssertTrue(snapshot.isReady);
    TSDeviceConnectionSnapshot *unpreparedSnapshot =
        [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                            activeSDKType:eTSSDKTypeFIT
                                          connectionState:eTSBleStateConnected
                                               peripheral:snapshot.peripheral
                                                    error:nil
                                               hasBinding:YES
                                             sessionReady:NO
                                     connectionGeneration:1];
    XCTAssertFalse(unpreparedSnapshot.isReady);
}

/** 验证 SDK 初始化和 BLE 认证阶段都属于页面过渡态 */
- (void)testTransitioningIncludesSDKAndConnectionStates {
    TSDeviceConnectionSnapshot *snapshot =
        [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateInitializing
                                            activeSDKType:eTSSDKTypeFIT
                                          connectionState:eTSBleStateDisconnected
                                               peripheral:nil
                                                    error:nil
                                               hasBinding:NO
                                             sessionReady:NO
                                     connectionGeneration:0];
    XCTAssertTrue(snapshot.isTransitioning);

    TSDeviceConnectionSnapshot *authenticatingSnapshot =
        [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                            activeSDKType:eTSSDKTypeFIT
                                          connectionState:eTSBleStateAuthenticating
                                               peripheral:nil
                                                    error:nil
                                               hasBinding:NO
                                             sessionReady:NO
                                     connectionGeneration:0];
    XCTAssertTrue(authenticatingSnapshot.isTransitioning);
}

@end

@implementation TSAIChatDeviceSessionStateTests

/** 验证活动代次内只接受一次设备启动请求 */
- (void)testDeviceStartAcceptsOnlyOneRequestPerActiveGeneration {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;

    XCTAssertTrue([state beginDeviceStartWithGeneration:&generation]);
    XCTAssertEqual(generation, 1u);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseStartRequested);
    XCTAssertFalse([state beginDeviceStartWithGeneration:NULL]);
    XCTAssertEqual(state.generation, 1u);
}

/** 验证仅当前代次可转换为活动会话 */
- (void)testSessionStartedTransitionsOnlyMatchingGenerationToActive {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;
    [state beginDeviceStartWithGeneration:&generation];

    XCTAssertFalse([state markAIStartedForGeneration:generation + 1]);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseStartRequested);
    XCTAssertTrue([state markAIStartedForGeneration:generation]);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseActive);
}

/** 验证启动失败不重复建单且最多重试一次 */
- (void)testStartFailureReportIsExactlyOnceAndRetriesOnlyOnce {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;
    [state beginDeviceStartWithGeneration:&generation];

    TSAIChatDeviceSessionReportRequest *firstRequest =
        [state prepareStartFailureWithOrigin:TSAIChatDeviceSessionEndOriginRuntimeError
                                  generation:generation];
    XCTAssertNotNil(firstRequest);
    XCTAssertEqual(firstRequest.attempt, 1u);
    XCTAssertNil([state prepareStartFailureWithOrigin:TSAIChatDeviceSessionEndOriginRuntimeError
                                           generation:generation]);

    TSAIChatDeviceSessionReportRequest *retryRequest =
        [state completeReport:firstRequest success:NO];
    XCTAssertEqual(retryRequest.attempt, 2u);
    XCTAssertNil([state completeReport:retryRequest success:YES]);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseTerminated);
}

/** 验证第二次回报失败后停止重试 */
- (void)testFailedSecondReportStopsRetrying {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;
    [state beginDeviceStartWithGeneration:&generation];
    TSAIChatDeviceSessionReportRequest *firstRequest =
        [state prepareStartFailureWithOrigin:TSAIChatDeviceSessionEndOriginRuntimeError
                                  generation:generation];

    TSAIChatDeviceSessionReportRequest *retryRequest =
        [state completeReport:firstRequest success:NO];
    XCTAssertNil([state completeReport:retryRequest success:NO]);
    XCTAssertEqual(state.reportAttempts, 2u);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseReportFailed);
}

/** 验证 App 仅能终止已启动的云端会话 */
- (void)testAppTerminationIsPreparedOnlyAfterCloudSessionStarted {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;
    [state beginDeviceStartWithGeneration:&generation];

    XCTAssertNil([state prepareTerminationWithOrigin:TSAIChatDeviceSessionEndOriginApp
                                          generation:generation]);
    [state markAIStartedForGeneration:generation];
    TSAIChatDeviceSessionReportRequest *request =
        [state prepareTerminationWithOrigin:TSAIChatDeviceSessionEndOriginApp
                                 generation:generation];
    XCTAssertEqual(request.kind, TSAIChatDeviceSessionReportKindTermination);
    XCTAssertEqual(request.origin, TSAIChatDeviceSessionEndOriginApp);
}

/** 验证设备主动关闭后不再回报 App 终止 */
- (void)testDeviceCloseSuppressesAppTerminationReport {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger generation = 0;
    [state beginDeviceStartWithGeneration:&generation];
    [state markAIStartedForGeneration:generation];

    [state markClosedByDeviceWithOrigin:TSAIChatDeviceSessionEndOriginDevice];

    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseClosedByDevice);
    XCTAssertNil([state prepareTerminationWithOrigin:TSAIChatDeviceSessionEndOriginApp
                                          generation:generation]);
}

/** 验证无活动会话时的解绑不改变空闲状态 */
- (void)testCloseWithoutOpenSessionKeepsIdleState {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];

    [state markClosedByDeviceWithOrigin:TSAIChatDeviceSessionEndOriginBleDisconnected];

    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseIdle);
    XCTAssertEqual(state.origin, TSAIChatDeviceSessionEndOriginNone);
}

/** 验证已完成的代次不阻塞下一次设备请求 */
- (void)testCompletedGenerationAllowsNextDeviceRequest {
    TSAIChatDeviceSessionState *state = [[TSAIChatDeviceSessionState alloc] init];
    NSUInteger firstGeneration = 0;
    [state beginDeviceStartWithGeneration:&firstGeneration];
    TSAIChatDeviceSessionReportRequest *request =
        [state prepareStartFailureWithOrigin:TSAIChatDeviceSessionEndOriginRuntimeError
                                  generation:firstGeneration];
    [state completeReport:request success:YES];

    NSUInteger nextGeneration = 0;
    XCTAssertTrue([state beginDeviceStartWithGeneration:&nextGeneration]);
    XCTAssertEqual(nextGeneration, firstGeneration + 1);
    XCTAssertEqual(state.phase, TSAIChatDeviceSessionPhaseStartRequested);
}

@end

// 测试只触达本地协调器的预览决策，不注册蓝牙或调用实际 SDK。
@interface TSAIWatchFaceDemoCoordinator (PreviewTests)
// 向协调器传入实时或恢复的表盘快照。
- (void)accept:(TSAIWatchFaceSnapshot *)snapshot live:(BOOL)live;
// 模拟同一绑定重连后首次读取当前表盘。
- (void)refreshRestoringConnection:(BOOL)restoring;
// 尝试展示待处理的预览或失败提示。
- (void)presentPendingPreview;
// 模拟弹窗展示动画结束后再次检查手表状态。
- (void)dismissFinishedPreview;
// 指定自动打开的预览控制器。
- (void)setAutomaticPreview:(UIViewController *)previewController;
// 设置自动预览对应的图片标识。
- (void)setAutomaticImageID:(NSString *)imageID;
// 设置自动预览所属的会话标识。
- (void)setAutomaticSessionID:(NSString *)sessionID;
// 设置待提示的失败会话标识。
- (void)setPendingFailureSessionID:(NSString *)sessionID;
@end

// 直接调用宿主页面的提交与快照处理，测试不依赖 SDK 的内部构造方法。
@interface TSAIWatchFaceVC (LocalDraftTests)
// 根据页面当前连接状态刷新表盘。
- (void)render;
// 使用测试指定的连接快照刷新页面。
- (void)renderWithConnection:(TSDeviceConnectionSnapshot *)connection;
// 模拟收到协调器的表盘状态变更通知。
- (void)snapshotChanged:(NSNotification *)notification;
// 触发当前手机草稿的安装操作。
- (void)installLocalImage:(id)sender;
// 根据安装快照更新已提交的草稿。
- (void)updateSubmittedDraft:(TSAIWatchFaceSnapshot *)snapshot;
// 将测试图片载入手机草稿并显示。
- (void)showLocalImage:(UIImage *)image;
// 应用测试用的时间布局和透明时间图。
- (void)applyLayout:(TSCustomDialStyleConstraint *)constraint timeImage:(UIImage *)timeImage;
// 按槽位索引切换当前背景素材。
- (void)selectMaterialAtIndex:(NSUInteger)index;
// 创建等待就绪的录音面板，不调用实际麦克风。
- (void)showRecording;
// 模拟语音引擎的状态变化。
- (void)updateRecordingState:(TSAIASRMicrophoneState)state;
// 模拟异步返回的系统授权结果。
- (void)handleRecordingPermission:(TSAIMicrophonePermissionStatus)status request:(NSUUID *)request;
@end

// 提供页面使用的只读快照字段，不依赖 SDK 私有构造方法。
@interface TSPreviewSnapshotStub : NSObject
// 手表预览图标识。
@property (nonatomic, copy) NSString *imageID;
// 表盘任务的会话标识。
@property (nonatomic, copy) NSString *sessionID;
// 用于区分快照先后顺序的序号。
@property (nonatomic, assign) uint64_t sequence;
// 模拟的表盘任务状态。
@property (nonatomic, assign) TSAIWatchFaceState state;
// 本次安装的确认来源。
@property (nonatomic, assign) TSAIWatchFaceSource source;
// 手表生成的预览图。
@property (nonatomic, strong) UIImage *previewImage;
// 模拟的安装进度百分比。
@property (nonatomic, strong) NSNumber *progress;
// 当前预览是否允许在手机上确认。
@property (nonatomic, assign) BOOL canConfirm;
// 设备端的表盘安装结果。
@property (nonatomic, assign) TSAIWatchFaceInstallOutcome outcome;
// 表盘任务失败时所处的阶段。
@property (nonatomic, assign) TSAIWatchFaceStage failedStage;
// 当前失败快照携带的错误。
@property (nonatomic, strong) NSError *error;
@end
@implementation TSPreviewSnapshotStub
@end

// 截获本实例的关闭请求，不展示真实控制器。
@interface TSPreviewControllerSpy : UIViewController
// 模拟自动弹窗尚未完成展示动画。
@property (nonatomic, assign) BOOL presenting;
// 预览页收到关闭请求的次数。
@property (nonatomic, assign) NSUInteger dismissCount;
@end
@implementation TSPreviewControllerSpy
// 展示动画结束前不能调用关闭。
- (BOOL)isBeingPresented {
    return self.presenting;
}
// 记录关闭次数并立即执行转场完成回调。
- (void)dismissViewControllerAnimated:(BOOL)animated completion:(void (^)(void))completion {
    self.dismissCount++;
    if (completion) completion();
}
@end

// 模拟页面转场。不会接触 AppDelegate 的共享协调器或真实设备。
@interface TSPreviewCoordinatorStub : TSAIWatchFaceDemoCoordinator
// 模拟转场中暂时无法展示预览或提示。
@property (nonatomic, assign) BOOL blocked;
// 模拟手表断开后表盘接口不可用。
@property (nonatomic, assign) BOOL disconnected;
// 主动查询可先于异步的订阅回调读到这份快照。
@property (nonatomic, strong) TSPreviewSnapshotStub *queriedSnapshot;
// 模拟预览页成功展示的次数。
@property (nonatomic, assign) NSUInteger presentations;
// 模拟失败提示成功展示的次数。
@property (nonatomic, assign) NSUInteger failures;
// 手机安装请求的提交次数。
@property (nonatomic, assign) NSUInteger submissions;
// 模拟提供安装方法但不支持自定义表盘的设备。
@property (nonatomic, assign) BOOL customDialDisabled;
// 记录实际交给安装入口的背景，不调用蓝牙。
@property (nonatomic, strong) UIImage *submittedImage;
// 提交手机背景图时选择的时间位置。
@property (nonatomic, assign) TSDialTimePosition submittedPositionForTest;
// 用于记录预览页关闭次数的控制器。
@property (nonatomic, strong) TSPreviewControllerSpy *previewController;
@end
@implementation TSPreviewCoordinatorStub
// 连接时用本实例模拟表盘接口，断开时返回空值。
- (id<TSPeripheralDialInterface>)dial {
    return self.disconnected ? nil : (id)self;
}

// 默认模拟已清除的会话，也可在测试中指定尚未异步交付的快照。
- (TSAIWatchFaceSnapshot *)currentAIWatchFaceSnapshot {
    return (id)self.queriedSnapshot;
}

// 界面可用时模拟自动展示并记录对应的图片和会话。
- (BOOL)presentPreviewIfPossible {
    if (self.blocked) return NO;
    self.presentations++;
    [self accept:self.snapshot live:NO];
    [self setAutomaticPreview:self.previewController];
    [self setAutomaticImageID:self.snapshot.imageID];
    [self setAutomaticSessionID:self.snapshot.sessionID];
    return YES;
}

// 只记录本次提示，不打断屏幕上的真实界面。
- (BOOL)presentFailureIfPossible {
    if (self.blocked) return NO;
    self.failures++;
    [self setPendingFailureSessionID:nil];
    return YES;
}

// 用替身提供手机安装依赖的自定义能力。
- (TSDialCapability *)dialCapability {
    return (id)self;
}

// 默认允许自定义表盘，测试可在提交前切换能力。
- (BOOL)supportsCustom {
    return !self.customDialDisabled;
}

// 模拟受理后再由测试驱动真实页面的业务终态。
- (void)installLocalImage:(UIImage *)image position:(TSDialTimePosition)position
               completion:(void (^)(NSString *, NSError *))completion {
    self.submittedPositionForTest = position;
    [self installAIWatchFaceWithImage:image options:nil completion:completion];
}

// 记录提交的图片和次数并返回模拟的安装会话标识。
- (void)installAIWatchFaceWithImage:(UIImage *)image options:(TSDialInstallOptions *)options
                        completion:(void (^)(NSString *, NSError *))completion {
    self.submissions++;
    self.submittedImage = image;
    completion(self.submissions == 1 ? @"local" : NSUUID.UUID.UUIDString, nil);
}

// 按确认来源构造递增的预览或制表快照并交给协调器。
- (void)receive:(NSString *)imageID source:(TSAIWatchFaceSource)source live:(BOOL)live {
    TSPreviewSnapshotStub *snapshot = TSPreviewSnapshotStub.new;
    snapshot.imageID = imageID;
    snapshot.sessionID = @"test-session";
    snapshot.sequence = self.snapshot.sequence + 1;
    snapshot.source = source;
    snapshot.state = source == TSAIWatchFaceSourceNone
        ? TSAIWatchFaceStateWaitingForConfirmation : TSAIWatchFaceStatePreparingDial;
    if (source == TSAIWatchFaceSourceNone) snapshot.previewImage = UIImage.new;
    [self accept:(id)snapshot live:live];
}
@end

// 验证自动预览、失败提示和手机草稿随会话状态变化的行为。
@interface TSAIWatchFaceDemoCoordinatorTests : XCTestCase
@end

@implementation TSAIWatchFaceDemoCoordinatorTests

// 创建一份可由主动查询和订阅先后交付的快照。
- (TSPreviewSnapshotStub *)watchPreview {
    TSPreviewSnapshotStub *preview = TSPreviewSnapshotStub.new;
    preview.sessionID = @"watch-session";
    preview.imageID = @"watch-image";
    preview.state = TSAIWatchFaceStateWaitingForConfirmation;
    preview.previewImage = UIImage.new;
    preview.sequence = 1;
    return preview;
}

// 先查询再收到同一快照时，实时预览仍需展示一次，转场中的重复刷新不能将其丢弃。
- (void)testRefreshBeforeLivePreviewPreservesOnePresentation {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    [coordinator accept:(id)TSPreviewSnapshotStub.new live:NO];
    coordinator.queriedSnapshot = [self watchPreview];
    [coordinator refresh];
    [coordinator refresh];
    XCTAssertEqualObjects(coordinator.snapshot.imageID, coordinator.queriedSnapshot.imageID);
    XCTAssertEqual(coordinator.presentations, 0u);
    coordinator.blocked = YES;
    [coordinator accept:(id)coordinator.queriedSnapshot live:YES];
    [coordinator refresh];
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    XCTAssertEqual(coordinator.presentations, 1u);
    [coordinator accept:(id)coordinator.queriedSnapshot live:YES];
    [coordinator refresh];
    XCTAssertEqual(coordinator.presentations, 1u);
}

// 失败已被页面查询到时仍应提示一次，同一次失败的回调和后续刷新不重弹。
- (void)testRefreshBeforeLiveFailurePreservesOneAlert {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    [coordinator accept:(id)TSPreviewSnapshotStub.new live:NO];
    TSPreviewSnapshotStub *failure = TSPreviewSnapshotStub.new;
    failure.sessionID = @"failed-install";
    failure.state = TSAIWatchFaceStateFailed;
    failure.sequence = 1;
    coordinator.queriedSnapshot = failure;
    [coordinator refresh];
    XCTAssertEqual(coordinator.failures, 0u);
    [coordinator accept:(id)failure live:YES];
    XCTAssertEqual(coordinator.failures, 1u);
    [coordinator refresh];
    [coordinator accept:(id)failure live:YES];
    XCTAssertEqual(coordinator.failures, 1u);
}

// 订阅首帧和同一订阅重连后的恢复摘要，后续即使再次交付也不重放。
- (void)testFirstAndReconnectedSnapshotsDoNotReplayAfterRefresh {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    coordinator.queriedSnapshot = [self watchPreview];
    [coordinator refresh];
    [coordinator accept:(id)coordinator.queriedSnapshot live:NO];
    [coordinator accept:(id)coordinator.queriedSnapshot live:YES];
    XCTAssertEqual(coordinator.presentations, 0u);
    TSPreviewSnapshotStub *summary = TSPreviewSnapshotStub.new;
    summary.sessionID = @"previous-session";
    summary.state = TSAIWatchFaceStateFailed;
    summary.sequence = 2;
    coordinator.queriedSnapshot = summary;
    [coordinator refreshRestoringConnection:YES];
    [coordinator accept:(id)summary live:YES];
    XCTAssertEqual(coordinator.failures, 0u);
}

// 主动查询后用户已隐藏、手动重看，或手表已确认时，迟到的原图回调都不能再弹。
- (void)testLatePreviewAfterLocalHideOrWatchConfirmationDoesNotReopen {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    TSPreviewSnapshotStub *preview = [self watchPreview];
    coordinator.queriedSnapshot = preview;
    [coordinator refresh];
    coordinator.hiddenImageID = preview.imageID;
    coordinator.hiddenImageID = nil;
    [coordinator accept:(id)preview live:YES];
    XCTAssertEqual(coordinator.presentations, 0u);
    TSPreviewSnapshotStub *replacement = [self watchPreview];
    replacement.imageID = @"replacement";
    replacement.sequence = 2;
    coordinator.queriedSnapshot = replacement;
    [coordinator refresh];
    TSPreviewSnapshotStub *confirmed = TSPreviewSnapshotStub.new;
    confirmed.sessionID = replacement.sessionID;
    confirmed.imageID = replacement.imageID;
    confirmed.sequence = 3;
    confirmed.state = TSAIWatchFaceStatePreparingDial;
    confirmed.source = TSAIWatchFaceSourceWatch;
    coordinator.queriedSnapshot = confirmed;
    [coordinator refresh];
    [coordinator accept:(id)replacement live:YES];
    XCTAssertEqual(coordinator.presentations, 0u);
    XCTAssertEqual(coordinator.snapshot.state, TSAIWatchFaceStatePreparingDial);
}

// 退出、拒绝及失败不能依赖确认来源。旧会话及旧图片不得关闭当前预览。
- (void)testUnconfirmedTerminalsDismissOnlyMatchingAutomaticPage {
    for (NSNumber *terminal in @[@(TSAIWatchFaceStateCancelled), @(TSAIWatchFaceStateRejected),
                                @(TSAIWatchFaceStateFailed)]) {
        TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
        coordinator.previewController = TSPreviewControllerSpy.new;
        [coordinator receive:@"current" source:TSAIWatchFaceSourceNone live:YES];
        TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
        event.state = terminal.integerValue;
        event.sequence = 2;
        event.sessionID = @"old-session";
        [coordinator accept:(id)event live:NO];
        XCTAssertEqual(coordinator.previewController.dismissCount, 0u);
        XCTAssertEqualObjects(coordinator.snapshot.imageID, @"current");
        event.sessionID = @"test-session";
        event.imageID = @"old-image";
        event.sequence++;
        [coordinator accept:(id)event live:NO];
        XCTAssertEqual(coordinator.previewController.dismissCount, 0u);
        XCTAssertEqualObjects(coordinator.snapshot.imageID, @"current");
        event.imageID = nil;
        event.sequence++;
        [coordinator accept:(id)event live:YES];
        [coordinator accept:(id)event live:YES];
        XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
    }
}

// 手表重新收音、新一轮生图、撤图或回到空闲时，原页面都应重新可操作。
- (void)testWatchLeavingPreviewClosesOverlayUntilNextImage {
    for (NSNumber *stage in @[@(TSAIWatchFaceStateReceivingAudio), @(TSAIWatchFaceStateGenerating),
                              @(TSAIWatchFaceStateWaitingForConfirmation), @(TSAIWatchFaceStateIdle)]) {
        TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
        coordinator.previewController = TSPreviewControllerSpy.new;
        [coordinator receive:@"original" source:TSAIWatchFaceSourceNone live:YES];
        TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
        event.sequence = 2;
        event.state = stage.integerValue;
        event.sessionID = event.state == TSAIWatchFaceStateReceivingAudio ? @"replacement" : @"test-session";
        [coordinator accept:(id)event live:YES];
        XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
        [coordinator receive:@"new-image" source:TSAIWatchFaceSourceNone live:YES];
        XCTAssertEqual(coordinator.presentations, 2u);
        XCTAssertEqualObjects(coordinator.snapshot.imageID, @"new-image");
    }
}

// 弹窗展示过程中失去会话，动画完成后必须移除透明控制器，且只关闭一次。
- (void)testMissingSnapshotDuringPresentationDoesNotBlockOriginalScreen {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    coordinator.previewController = TSPreviewControllerSpy.new;
    coordinator.previewController.presenting = YES;
    [coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator refresh];
    XCTAssertNil(coordinator.snapshot);
    XCTAssertEqual(coordinator.previewController.dismissCount, 0u);
    coordinator.previewController.presenting = NO;
    [coordinator dismissFinishedPreview];
    [coordinator dismissFinishedPreview];
    XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
}

// 断开时即便失败先于连接通知且尚未确认，也必须关掉自动页。
- (void)testDisconnectionAndUnbindingCloseAutomaticPage {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    coordinator.previewController = TSPreviewControllerSpy.new;
    [coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:YES];
    coordinator.disconnected = YES;
    TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
    event.sessionID = @"test-session";
    event.state = TSAIWatchFaceStateFailed;
    event.sequence = 2;
    [coordinator accept:(id)event live:YES];
    XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
    coordinator.disconnected = NO;
    [coordinator receive:@"another" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator endBinding];
    XCTAssertEqual(coordinator.previewController.dismissCount, 2u);
}

// 预览已关也提示一次。历史失败、重复回调和跨绑定的挂起提示不得重放。
- (void)testLiveFailureShownOnceAfterConfirmationWithoutReplayingHistory {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    coordinator.previewController = TSPreviewControllerSpy.new;
    TSPreviewSnapshotStub *failure = TSPreviewSnapshotStub.new;
    failure.sessionID = @"history";
    failure.state = TSAIWatchFaceStateFailed;
    [coordinator accept:(id)failure live:NO];
    failure.sequence++;
    [coordinator accept:(id)failure live:YES];
    XCTAssertEqual(coordinator.failures, 0u);
    [coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator receive:@"watch" source:TSAIWatchFaceSourceApp live:YES];
    XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
    failure.sessionID = @"test-session";
    failure.sequence = 4;
    coordinator.blocked = YES;
    [coordinator accept:(id)failure live:YES];
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    failure.sequence++;
    [coordinator accept:(id)failure live:YES];
    [coordinator accept:(id)failure live:NO];
    XCTAssertEqual(coordinator.failures, 1u);
    coordinator.blocked = YES;
    failure.sessionID = @"ended";
    failure.sequence++;
    [coordinator accept:(id)failure live:YES];
    [coordinator endBinding];
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    XCTAssertEqual(coordinator.failures, 1u);
}

// 受理不等于成功，确切失败可保图手动重试，成功才清图，不重装也不误删下一张。
- (void)testAcceptedLocalImageRemainsOnStorageFailureUntilConfirmedSuccess {
    TSAIWatchFaceVC *page = TSAIWatchFaceVC.new;
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    UIImage *first = UIImage.new;
    UILabel *status = UILabel.new;
    [page setValue:coordinator forKey:@"coordinator"];
    [page setValue:@{@"image": first, @"source": first} forKey:@"localDraft"];
    [page setValue:status forKey:@"editorStatus"];
    [page setValue:UIButton.new forKey:@"installButton"];
    [page installLocalImage:nil];
    XCTAssertNotNil([page valueForKey:@"submission"]);
    [[page valueForKey:@"installButton"] setEnabled:YES];
    [page installLocalImage:nil];
    XCTAssertEqual(coordinator.submissions, 1u);
    XCTAssertEqual([page valueForKeyPath:@"localDraft.image"], first);
    XCTAssertEqual(coordinator.submittedImage, first);
    TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
    event.state = TSAIWatchFaceStateFailed;
    event.sessionID = @"local";
    event.failedStage = TSAIWatchFaceStageInstall;
    event.error = [NSError errorWithDomain:TSAIWatchFaceErrorDomain code:TSAIWatchFaceErrorInsufficientStorage
        userInfo:@{NSLocalizedDescriptionKey: @"unformatted error"}];
    [page updateSubmittedDraft:(id)event];
    XCTAssertNil([page valueForKey:@"submission"]);
    XCTAssertEqual([page valueForKeyPath:@"localDraft.image"], first);
    XCTAssertEqualObjects(status.text, @"手表空间不足，请清理后重试");
    event.outcome = TSAIWatchFaceInstallOutcomeUnknown;
    [page updateSubmittedDraft:(id)event];
    XCTAssertTrue([status.text containsString:@"待核对"]);
    XCTAssertEqual(coordinator.submissions, 1u);
    event.sessionID = @"different";
    event.outcome = TSAIWatchFaceInstallOutcomeSucceeded;
    [page updateSubmittedDraft:(id)event];
    XCTAssertEqual([page valueForKeyPath:@"localDraft.image"], first);
    event.sessionID = @"local";
    [page updateSubmittedDraft:(id)event];
    XCTAssertNil([page valueForKey:@"localDraft"]);
    UIImage *replacement = UIImage.new;
    [page showLocalImage:replacement];
    [page updateSubmittedDraft:(id)event];
    XCTAssertEqual([page valueForKeyPath:@"localDraft.image"], replacement);
}

// 两端确认只关闭对应图的自动弹窗一次，手动打开的页面不在关闭范围。
- (void)testBothConfirmationSourcesCloseOnlyMatchingAutomaticPreview {
    for (NSNumber *source in @[@(TSAIWatchFaceSourceApp), @(TSAIWatchFaceSourceWatch)]) {
        TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
        coordinator.previewController = TSPreviewControllerSpy.new;
        [coordinator receive:@"first" source:TSAIWatchFaceSourceNone live:YES];
        [coordinator receive:@"first" source:source.integerValue live:YES];
        [coordinator receive:@"first" source:source.integerValue live:YES];
        XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
    }
    TSPreviewCoordinatorStub *manual = TSPreviewCoordinatorStub.new;
    [manual receive:@"first" source:TSAIWatchFaceSourceNone live:YES];
    manual.previewController = TSPreviewControllerSpy.new;
    [manual receive:@"first" source:TSAIWatchFaceSourceWatch live:YES];
    XCTAssertEqual(manual.previewController.dismissCount, 0u);
}

// 手机本地隐藏不影响下一张。转场中收到多张时，只补显示最新且仍待确认的图片。
- (void)testHiddenImageAndInterruptedPresentationDoNotBlockReplacement {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    coordinator.previewController = TSPreviewControllerSpy.new;
    [coordinator receive:@"first" source:TSAIWatchFaceSourceNone live:YES];
    coordinator.hiddenImageID = @"first";
    [coordinator receive:@"first" source:TSAIWatchFaceSourceNone live:NO];
    coordinator.blocked = YES;
    [coordinator receive:@"second" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator receive:@"latest" source:TSAIWatchFaceSourceNone live:YES];
    XCTAssertEqual(coordinator.presentations, 1u);
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    [coordinator presentPendingPreview];
    XCTAssertEqual(coordinator.presentations, 2u);
    [coordinator receive:@"latest" source:TSAIWatchFaceSourceWatch live:YES];
    XCTAssertEqual(coordinator.previewController.dismissCount, 1u);
}

// 历史快照和被断连、换绑或双端确认打断的待展示任务均不可补弹。
- (void)testRestoredDisconnectedUnboundAndConfirmedImagesNeverReopen {
    TSPreviewCoordinatorStub *coordinator = TSPreviewCoordinatorStub.new;
    [coordinator receive:@"history" source:TSAIWatchFaceSourceNone live:NO];
    [coordinator receive:@"history" source:TSAIWatchFaceSourceNone live:YES];
    coordinator.blocked = YES;
    [coordinator receive:@"disconnected" source:TSAIWatchFaceSourceNone live:YES];
    coordinator.disconnected = YES;
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    coordinator.disconnected = NO;
    [coordinator presentPendingPreview];
    coordinator.blocked = YES;
    [coordinator receive:@"confirmed" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator receive:@"confirmed" source:TSAIWatchFaceSourceApp live:YES];
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    coordinator.blocked = YES;
    [coordinator receive:@"unbound" source:TSAIWatchFaceSourceNone live:YES];
    [coordinator endBinding];
    coordinator.blocked = NO;
    [coordinator presentPendingPreview];
    XCTAssertEqual(coordinator.presentations, 0u);
}

@end

// 测试替身只提供固定连接和截获转场，真实页面、预览和裁切器照常运行。
@interface TSLocalDraftTestPage : TSAIWatchFaceVC
// 渲染测试页面时使用的固定连接快照。
@property (nonatomic, strong) TSDeviceConnectionSnapshot *connection;
// 截获的裁切页导航控制器。
@property (nonatomic, strong) UINavigationController *editor;
@end

@implementation TSLocalDraftTestPage
// 跳过宿主初始化，避免订阅真实设备状态。
- (void)initData {}
// 使用测试注入的连接快照刷新页面。
- (void)render {
    [self renderWithConnection:self.connection];
}
// 保存待展示的裁切页并直接执行完成回调。
- (void)presentViewController:(UIViewController *)controller animated:(BOOL)animated completion:(void (^)(void))completion {
    self.editor = (UINavigationController *)controller;
    if (completion) completion();
}
@end

// 验证手机草稿的裁切、预览、安装和释放行为。
@interface TSAIWatchFaceCropTests : XCTestCase
// 用于操作真实编辑控件的测试页面。
@property (nonatomic, strong) TSLocalDraftTestPage *page;
// 记录图片提交和预览请求的协调器替身。
@property (nonatomic, strong) TSPreviewCoordinatorStub *coordinator;
// 用于计算裁切区域的设备屏幕参数。
@property (nonatomic, strong) TSPeripheralScreen *screen;
// 用不同颜色区分裁切区域的原始图片。
@property (nonatomic, strong) UIImage *sourceImage;
@end

@implementation TSAIWatchFaceCropTests

// 左红右蓝的宽图可区分默认居中、左移、右移及重复裁切。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.screen = TSPeripheralScreen.new;
    self.screen.screenSize = CGSizeMake(402, 256);
    self.screen.shape = eTSPeriphShapeTransverseRectangle;
    self.screen.screenBorderRadius = 12;
    self.screen.dialPreviewSize = CGSizeMake(268, 170);
    self.screen.dialPreviewBorderRadius = 40;
    TSPeripheral *peripheral = TSPeripheral.new;
    peripheral.screenInfo = self.screen;
    self.page = TSLocalDraftTestPage.new;
    self.page.connection = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
        activeSDKType:eTSSDKTypeTPB connectionState:eTSBleStateConnected peripheral:peripheral
        error:nil hasBinding:YES sessionReady:YES connectionGeneration:1];
    self.coordinator = TSPreviewCoordinatorStub.new;
    [self.coordinator accept:(id)TSPreviewSnapshotStub.new live:NO];
    [self.page loadViewIfNeeded];
    [self.page setValue:self.coordinator forKey:@"coordinator"];
    [self.page setValue:@YES forKey:@"pageVisible"];
    [self.page setValue:@YES forKey:@"appActive"];
    UIGraphicsImageRendererFormat *format = UIGraphicsImageRendererFormat.defaultFormat;
    format.scale = 1;
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(804, 256) format:format];
    self.sourceImage = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [UIColor.redColor setFill];
        [context fillRect:CGRectMake(0, 0, 402, 256)];
        [UIColor.blueColor setFill];
        [context fillRect:CGRectMake(402, 0, 402, 256)];
    }];
    [self.page showLocalImage:self.sourceImage];
}

// 验证真实按钮接线并让裁切器按手机尺寸布局。
- (TSDialImageCropVC *)openEditor {
    UIButton *button = [self.page valueForKey:@"cropButton"];
    XCTAssertTrue(button.enabled);
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(self.page.editor.modalPresentationStyle, UIModalPresentationFullScreen);
    TSDialImageCropVC *editor = (id)self.page.editor.topViewController;
    XCTAssertTrue([editor isKindOfClass:TSDialImageCropVC.class]);
    editor.view.frame = CGRectMake(0, 0, 390, 844);
    [editor.view setNeedsLayout];
    [editor.view layoutIfNeeded];
    return editor;
}

// 读取纯背景左侧角点，误将圆角、表壳或遮罩画入成品会改变此处像素。
- (void)assertCornerOfImage:(UIImage *)image red:(BOOL)red {
    XCTAssertNotNil(image);
    unsigned char pixel[4] = {0};
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(pixel, 1, 1, 8, 4, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    XCTAssertTrue(context != NULL);
    CGContextDrawImage(context, (CGRect){CGPointZero, image.size}, image.CGImage);
    CGContextRelease(context);
    CGColorSpaceRelease(space);
    XCTAssertGreaterThan(pixel[red ? 0 : 2], 230);
    XCTAssertLessThan(pixel[red ? 2 : 0], 25);
}

// 真实屏幕与列表缩略图参数不同，默认构图直接提交原图。
- (void)testDefaultPreviewUsesScreenGeometryAndSubmitsOriginal {
    TSDialPreviewView *preview = [self.page valueForKey:@"localPreview"];
    preview.frame = CGRectMake(0, 0, 340, 240);
    [preview layoutIfNeeded];
    UIView *screen = [preview valueForKey:@"screenView"];
    UIImageView *background = [preview valueForKey:@"backgroundView"];
    XCTAssertFalse(preview.hidden);
    XCTAssertEqual(background.image, self.sourceImage);
    XCTAssertEqual(background.contentMode, UIViewContentModeScaleAspectFill);
    XCTAssertEqualWithAccuracy(screen.bounds.size.width / screen.bounds.size.height, 402.0 / 256, 0.001);
    XCTAssertEqualWithAccuracy(screen.layer.cornerRadius, 12 * screen.bounds.size.width / 402, 0.001);
    [[self.page valueForKey:@"installButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(self.coordinator.submittedImage, self.sourceImage);
}

// 手调后还原上次选区，取消保留已确认结果，重裁可取到原图另一半。
- (void)testRecropUsesOriginalAndInstallsOnlyConfirmedBackground {
    TSDialImageCropVC *editor = [self openEditor];
    UIScrollView *scroll = [editor valueForKey:@"imageScroll"];
    XCTAssertEqualWithAccuracy(scroll.contentOffset.x, scroll.bounds.size.width / 2, 1);
    scroll.contentOffset = CGPointZero;
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    NSDictionary *first = [self.page valueForKey:@"localDraft"];
    XCTAssertEqual(first[@"source"], self.sourceImage);
    [self assertCornerOfImage:first[@"image"] red:YES];
    editor = [self openEditor];
    scroll = [editor valueForKey:@"imageScroll"];
    XCTAssertEqualWithAccuracy(scroll.contentOffset.x, 0, 1);
    scroll.zoomScale = scroll.minimumZoomScale * 2;
    [[editor valueForKey:@"cancelButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual([self.page valueForKey:@"localDraft"], first);
    editor = [self openEditor];
    scroll = [editor valueForKey:@"imageScroll"];
    scroll.contentOffset = CGPointMake(scroll.contentSize.width - scroll.bounds.size.width, 0);
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(self.coordinator.submissions, 0u);
    [self.page installLocalImage:nil];
    UIImage *result = self.coordinator.submittedImage;
    XCTAssertEqual(result, [self.page valueForKeyPath:@"localPreview.backgroundView.image"]);
    XCTAssertEqual(CGImageGetWidth(result.CGImage), 402u);
    XCTAssertEqual(CGImageGetHeight(result.CGImage), 256u);
    [self assertCornerOfImage:result red:NO];
}

// 失败保留构图，旧回调不能覆盖新图，同一会话成功则释放原图和展示图。
- (void)testCroppedDraftSurvivesFailureAndOnlyCurrentSuccessClearsIt {
    TSDialImageCropVC *editor = [self openEditor];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    NSDictionary *confirmed = [self.page valueForKey:@"localDraft"];
    [self.page installLocalImage:nil];
    TSPreviewSnapshotStub *failure = TSPreviewSnapshotStub.new;
    failure.sessionID = @"local";
    failure.sequence = 1;
    failure.state = TSAIWatchFaceStateFailed;
    failure.failedStage = TSAIWatchFaceStageInstall;
    [self.coordinator accept:(id)failure live:NO];
    [self.page snapshotChanged:nil];
    XCTAssertEqual([self.page valueForKey:@"localDraft"], confirmed);
    XCTAssertEqual([self.page valueForKeyPath:@"localPreview.backgroundView.image"], confirmed[@"image"]);
    TSDialImageCropVC *stale = [self openEditor];
    [self.page showLocalImage:self.sourceImage];
    [[stale valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertNil([self.page valueForKeyPath:@"localDraft.crop"]);
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.image"], self.sourceImage);
    TSPreviewSnapshotStub *success = TSPreviewSnapshotStub.new;
    success.sessionID = @"local";
    success.state = TSAIWatchFaceStateSucceeded;
    success.outcome = TSAIWatchFaceInstallOutcomeSucceeded;
    [self.page updateSubmittedDraft:(id)success];
    XCTAssertNotNil([self.page valueForKey:@"localDraft"]);
    [self.page installLocalImage:nil];
    XCTAssertEqual(self.coordinator.submissions, 2u);
    success.sessionID = [self.page valueForKey:@"localSessionID"];
    [self.page updateSubmittedDraft:(id)success];
    XCTAssertNil([self.page valueForKey:@"localDraft"]);
    XCTAssertNil([self.page valueForKeyPath:@"localPreview.backgroundView.image"]);
}

// 同绑短断只废弃未提交编辑，旧的完成回调跨重连或换绑都不能写回。
- (void)testDisconnectInvalidatesCropAndUnbindReleasesImages {
    TSDialImageCropVC *editor = [self openEditor];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    NSDictionary *confirmed = [self.page valueForKey:@"localDraft"];
    editor = [self openEditor];
    self.coordinator.disconnected = YES;
    [self.page snapshotChanged:nil];
    self.coordinator.disconnected = NO;
    [self.page snapshotChanged:nil];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual([self.page valueForKey:@"localDraft"], confirmed);
    editor = [self openEditor];
    [self.coordinator endBinding];
    [self.page snapshotChanged:nil];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertNil([self.page valueForKey:@"localDraft"]);
    XCTAssertNil([self.page valueForKeyPath:@"localPreview.backgroundView.image"]);
    XCTAssertTrue([[self.page valueForKey:@"footer"] isHidden]);
    XCTAssertTrue([[self.page valueForKey:@"cropButton"] isHidden]);
    XCTAssertFalse([[self.page valueForKey:@"installButton"] isEnabled]);
    XCTAssertTrue([[self.page valueForKeyPath:@"scrollView.positions"] isHidden]);
    XCTAssertEqual(self.coordinator.submissions, 0u);
}

// 能力变化后再次校验提交，并保持手表预览可用。
- (void)testUnsupportedCustomDialBlocksPhoneCreationAndStillShowsWatchPreview {
    UIButton *install = [self.page valueForKey:@"installButton"];
    XCTAssertTrue(install.enabled);
    self.coordinator.customDialDisabled = YES;
    [self.page installLocalImage:nil];
    XCTAssertEqual(self.coordinator.submissions, 0u);
    XCTAssertFalse(install.enabled);
    XCTAssertFalse([[self.page valueForKey:@"generateButton"] isEnabled]);
    XCTAssertFalse([[self.page valueForKey:@"photoButton"] isEnabled]);
    XCTAssertFalse([[self.page valueForKey:@"recordButton"] isEnabled]);
    XCTAssertFalse([[self.page valueForKey:@"banner"] isHidden]);
    XCTAssertTrue([[self.page valueForKeyPath:@"deviceStatus.text"] containsString:@"自定义表盘"]);
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.image"], self.sourceImage);

    [self.coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:NO];
    [self.page snapshotChanged:nil];
    XCTAssertEqual([self.page valueForKey:@"overlay"], [self.page valueForKey:@"watchPanel"]);
    XCTAssertFalse(install.enabled);
}

// 退出时撤销等待前台恢复的授权，迟到的结果不能干扰后续任务。
- (void)testLeavingDuringPermissionRequestInvalidatesLateRecordingCallback {
    NSUUID *request = NSUUID.UUID;
    [self.page setValue:request forKey:@"creationRequest"];
    [self.page setValue:request forKey:@"speechRequest"];
    [self.page setValue:@NO forKey:@"appActive"];
    [self.page handleRecordingPermission:TSAIMicrophonePermissionStatusGranted request:request];
    XCTAssertTrue([[self.page valueForKey:@"awaitingRecordingActivation"] boolValue]);
    XCTAssertNil([self.page valueForKey:@"recordingLabel"]);
    [self.page viewWillDisappear:NO];
    XCTAssertNil([self.page valueForKey:@"speechRequest"]);
    XCTAssertNil([self.page valueForKey:@"creationRequest"]);
    XCTAssertFalse([[self.page valueForKey:@"awaitingRecordingActivation"] boolValue]);

    NSUUID *nextRequest = NSUUID.UUID;
    [self.page setValue:nextRequest forKey:@"creationRequest"];
    [self.page setValue:@YES forKey:@"appActive"];
    [self.page handleRecordingPermission:TSAIMicrophonePermissionStatusGranted request:request];
    XCTAssertEqual([self.page valueForKey:@"creationRequest"], nextRequest);
    XCTAssertNil([self.page valueForKey:@"recordingLabel"]);
}

// 只有就绪时才能说话和结束录音，自动识别后不再接受迟到的就绪事件。
- (void)testRecordingTimerAndControlsFollowMicrophoneReadiness {
    [self.page showRecording];
    UILabel *hint = [self.page valueForKey:@"recordingHint"];
    UIButton *finish = [self.page valueForKey:@"finishButton"];
    XCTAssertTrue(hint.hidden);
    XCTAssertFalse(finish.enabled);
    XCTAssertNil([self.page valueForKey:@"recordingTimer"]);
    [self.page updateRecordingState:TSAIASRMicrophoneStateReady];
    NSTimer *timer = [self.page valueForKey:@"recordingTimer"];
    XCTAssertTrue(timer.valid);
    XCTAssertFalse(hint.hidden);
    XCTAssertTrue(finish.enabled);
    [self.page updateRecordingState:TSAIASRMicrophoneStateRecovering];
    XCTAssertFalse(timer.valid);
    XCTAssertTrue(hint.hidden);
    XCTAssertFalse(finish.enabled);
    [self.page updateRecordingState:TSAIASRMicrophoneStateReady];
    XCTAssertTrue([[self.page valueForKey:@"recordingTimer"] isValid]);
    [self.page updateRecordingState:TSAIASRMicrophoneStateRecognizing];
    [self.page updateRecordingState:TSAIASRMicrophoneStateReady];
    XCTAssertNil([self.page valueForKey:@"recordingTimer"]);
    XCTAssertTrue(hint.hidden);
    XCTAssertFalse(finish.enabled);
    XCTAssertTrue([[self.page valueForKeyPath:@"recordingLabel.text"] containsString:@"识别"]);
}

// 手表有任务时仅允许保存本地编辑，原预览不被替换或隐式安装。
- (void)testIncomingWatchPreviewBlocksLocalInstallUntilWatchExits {
    TSDialImageCropVC *editor = [self openEditor];
    [self.coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:NO];
    [self.page snapshotChanged:nil];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual([self.page valueForKeyPath:@"watchPreview.backgroundView.image"], self.coordinator.snapshot.previewImage);
    XCTAssertNotNil([self.page valueForKeyPath:@"localDraft.crop"]);
    XCTAssertFalse([[self.page valueForKey:@"cropButton"] isEnabled]);
    [self.page installLocalImage:nil];
    XCTAssertEqual(self.coordinator.submissions, 0u);
    TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
    event.sequence = self.coordinator.snapshot.sequence + 1;
    event.state = TSAIWatchFaceStateCancelled;
    [self.coordinator accept:(id)event live:YES];
    [self.page snapshotChanged:nil];
    XCTAssertTrue([[self.page valueForKey:@"installButton"] isEnabled]);
    XCTAssertEqual(self.coordinator.submissions, 0u);
}

// 自动来图只需一个透明弹窗，完全不初始化编辑器、示例表壳、草稿或导航栏。
- (void)testWatchOverlayAppearsWithoutEditorAndClosesLocally {
    [self.coordinator receive:@"overlay" source:TSAIWatchFaceSourceNone live:NO];
    ((TSPreviewSnapshotStub *)self.coordinator.snapshot).previewImage = self.sourceImage;
    TSLocalDraftTestPage *page = [TSLocalDraftTestPage watchPreviewController];
    page.connection = self.page.connection;
    [page loadViewIfNeeded];
    page.view.frame = CGRectMake(0, 0, 428, 926);
    [page setValue:self.coordinator forKey:@"coordinator"];
    [page setValue:@YES forKey:@"pageVisible"];
    [page setValue:@YES forKey:@"appActive"];
    [page render];
    [self applyTestLayoutToPage:page];
    [page render];
    [page.view layoutIfNeeded];
    XCTAssertEqual(page.modalPresentationStyle, UIModalPresentationOverFullScreen);
    XCTAssertEqualObjects(page.view.backgroundColor, UIColor.clearColor);
    XCTAssertFalse(page.view.opaque);
    XCTAssertNil(page.navigationController);
    XCTAssertNil([page valueForKey:@"scrollView"]);
    XCTAssertNil([page valueForKey:@"installPanel"]);
    XCTAssertNil([page valueForKey:@"editorState"]);
    UIStackView *panel = [page valueForKey:@"watchPanel"];
    UIView *cover = [page valueForKey:@"backdrop"];
    TSDialPreviewView *image = [page valueForKey:@"watchPreview"];
    TSDialTimePositionView *positions = [page valueForKey:@"watchPositions"];
    UIScrollView *sheet = (UIScrollView *)panel.superview;
    XCTAssertTrue([sheet isKindOfClass:UIScrollView.class]);
    XCTAssertEqual(sheet.superview, cover);
    XCTAssertEqual(cover.superview, page.view);
    XCTAssertEqual([page valueForKey:@"overlay"], panel);
    XCTAssertFalse(positions.hidden);
    XCTAssertEqualWithAccuracy(CGRectGetMaxY(sheet.frame), CGRectGetHeight(page.view.bounds), 1);
    XCTAssertEqualWithAccuracy(CGRectGetHeight(sheet.bounds), CGRectGetHeight(panel.bounds), 1);
    XCTAssertEqualWithAccuracy(CGRectGetWidth(image.bounds), 428 - 44, 1);
    XCTAssertEqualWithAccuracy(CGRectGetHeight(image.bounds), (428 - 44) * 256.0 / 402, 1);
    XCTAssertGreaterThan(CGRectGetMinY(positions.frame), CGRectGetMaxY(image.frame));
    positions.onPositionSelected(eTSDialTimePositionRight);
    // 横屏高度不足时允许滚动查看操作区，不能将图片挤成细条。
    page.view.frame = CGRectMake(0, 0, 844, 390);
    [page.view layoutIfNeeded];
    XCTAssertGreaterThanOrEqual(CGRectGetHeight(image.bounds), 150);
    XCTAssertGreaterThan(sheet.contentSize.height, CGRectGetHeight(sheet.bounds));
    XCTAssertLessThanOrEqual(CGRectGetHeight(sheet.bounds), 390);
    page.view.frame = CGRectMake(0, 0, 320, 568);
    [page.view layoutIfNeeded];
    XCTAssertGreaterThanOrEqual(CGRectGetHeight(image.bounds), 150);
    XCTAssertEqualWithAccuracy(CGRectGetHeight(sheet.bounds), CGRectGetHeight(panel.bounds), 1);
    XCTAssertEqualObjects([image valueForKeyPath:@"state.timePosition"], @(eTSDialTimePositionRight));
    [[page valueForKey:@"hideButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertNil([page valueForKey:@"overlay"]);
    XCTAssertNil([page valueForKey:@"backdrop"]);
    XCTAssertEqualObjects(self.coordinator.hiddenImageID, @"overlay");
    XCTAssertEqual(self.coordinator.snapshot.state, TSAIWatchFaceStateWaitingForConfirmation);
    XCTAssertEqual(self.coordinator.submissions, 0u);
}

// 手动进入创作页时也可以直接显示手表来图，无须已存在的手机草稿。
- (void)testIncomingFirstFrameUsesScreenEvenWithoutPhoneConfirmation {
    [self.coordinator receive:@"cold-start" source:TSAIWatchFaceSourceNone live:NO];
    TSPreviewSnapshotStub *incoming = (id)self.coordinator.snapshot;
    incoming.previewImage = self.sourceImage;
    TSLocalDraftTestPage *page = TSLocalDraftTestPage.new;
    page.connection = self.page.connection;
    [page loadViewIfNeeded];
    [page setValue:self.coordinator forKey:@"coordinator"];
    [page setValue:@YES forKey:@"pageVisible"];
    [page setValue:@YES forKey:@"appActive"];
    [page render];
    TSDialPreviewView *hero = [page valueForKeyPath:@"scrollView.example"];
    hero.frame = CGRectMake(0, 0, 390, 280);
    [hero layoutIfNeeded];
    UIView *display = [hero valueForKey:@"screenView"];
    XCTAssertNotNil([hero valueForKeyPath:@"backgroundView.image"]);
    XCTAssertEqualWithAccuracy(display.bounds.size.width / display.bounds.size.height, 402.0 / 256, .001);
    XCTAssertEqual([page valueForKeyPath:@"watchPreview.backgroundView.image"], self.sourceImage);
    XCTAssertNil([page valueForKey:@"localDraft"]);
    XCTAssertTrue([[page valueForKey:@"watchPositions"] isHidden]);
    XCTAssertFalse([[page valueForKey:@"nextButton"] isHidden]);
    XCTAssertFalse([[page valueForKey:@"nextButton"] isEnabled]);
    XCTAssertTrue([[page valueForKeyPath:@"watchHint.text"] containsString:@"在手表上安装"]);
    // 弹窗先到、模板后到，即使手机不能确认，仍能直接在弹窗预览位置。
    [self applyTestLayoutToPage:page];
    [page render];
    TSDialTimePositionView *positions = [page valueForKey:@"watchPositions"];
    XCTAssertFalse(positions.hidden);
    XCTAssertTrue(positions.userInteractionEnabled);
    XCTAssertTrue([positions isDescendantOfView:[page valueForKey:@"watchPanel"]]);
    XCTAssertEqual([page valueForKey:@"overlay"], [page valueForKey:@"watchPanel"]);
    void (^firstSelection)(NSInteger) = positions.onPositionSelected;
    firstSelection(eTSDialTimePositionRight);
    XCTAssertEqualObjects([page valueForKeyPath:@"watchPreview.state.timePosition"], @(eTSDialTimePositionRight));
    XCTAssertFalse([[page valueForKey:@"nextButton"] isEnabled]);
    XCTAssertNil([page valueForKey:@"localDraft"]);
    [self.coordinator receive:@"regenerated" source:TSAIWatchFaceSourceNone live:NO];
    ((TSPreviewSnapshotStub *)self.coordinator.snapshot).previewImage = self.sourceImage;
    [page render];
    firstSelection(eTSDialTimePositionRight);
    XCTAssertEqualObjects([page valueForKeyPath:@"watchPreview.state.timePosition"], @(eTSDialTimePositionTop));
    XCTAssertEqual(self.coordinator.submissions, 0u);
}

// 弹窗位置只用于当次预览，手表确认使用顶部，手机原有草稿不变。
- (void)testWatchInstallAfterPreviewOnlySelectionUsesTopAndPreservesPhoneDraft {
    [self applyTestLayout];
    [self.coordinator receive:@"watch" source:TSAIWatchFaceSourceNone live:NO];
    ((TSPreviewSnapshotStub *)self.coordinator.snapshot).previewImage = self.sourceImage;
    [self.page render];
    TSDialTimePositionView *positions = [self.page valueForKey:@"watchPositions"];
    positions.onPositionSelected(eTSDialTimePositionRight);
    XCTAssertEqualObjects([self.page valueForKeyPath:@"watchPreview.state.timePosition"], @(eTSDialTimePositionRight));
    XCTAssertEqualObjects([self.page valueForKeyPath:@"editorState.timePosition"], @(eTSDialTimePositionTop));
    [self.coordinator receive:@"watch" source:TSAIWatchFaceSourceWatch live:NO];
    [self.page render];
    XCTAssertTrue([[self.page valueForKey:@"watchPanel"] isHidden]);
    XCTAssertEqualObjects([self.page valueForKeyPath:@"installPreview.state.timePosition"], @(eTSDialTimePositionTop));
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.source"], self.sourceImage);
    XCTAssertEqual(self.coordinator.submissions, 0u);
}

// 手机安装成功后清掉已安装的草稿，不再提示用户继续编辑。
- (void)testLocalSuccessUsesFinishedCopyAndClearsOnlySubmittedDraft {
    [self.page installLocalImage:nil];
    TSPreviewSnapshotStub *progress = TSPreviewSnapshotStub.new;
    progress.sessionID = [self.page valueForKey:@"localSessionID"];
    progress.sequence = 1;
    progress.state = TSAIWatchFaceStateInstalling;
    progress.progress = @100;
    [self.coordinator accept:(id)progress live:NO];
    [self.page snapshotChanged:nil];
    XCTAssertTrue([[self.page valueForKey:@"doneButton"] isHidden]);
    XCTAssertNotNil([self.page valueForKey:@"localDraft"]);
    XCTAssertEqualObjects([self.page valueForKeyPath:@"installPercent.text"], @"100%");
    TSPreviewSnapshotStub *success = TSPreviewSnapshotStub.new;
    success.sessionID = progress.sessionID;
    success.sequence = 2;
    success.state = TSAIWatchFaceStateSucceeded;
    success.outcome = TSAIWatchFaceInstallOutcomeSucceeded;
    [self.coordinator accept:(id)success live:NO];
    [self.page snapshotChanged:nil];
    XCTAssertNil([self.page valueForKey:@"localDraft"]);
    XCTAssertFalse([[self.page valueForKey:@"doneButton"] isHidden]);
    XCTAssertEqualObjects([self.page valueForKeyPath:@"installDetail.text"], @"手表已切换到新表盘。");
    [[self.page valueForKey:@"doneButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertTrue([[self.page valueForKey:@"installPanel"] isHidden]);
}

// 独立手表任务安装成功，手机草稿和选定位置均不应改变。
- (void)testWatchSuccessOffersReturnToPhoneDraft {
    [self applyTestLayout];
    TSDialTimePositionView *positions = [self.page valueForKeyPath:@"scrollView.positions"];
    positions.onPositionSelected(eTSDialTimePositionRight);
    TSPreviewSnapshotStub *progress = TSPreviewSnapshotStub.new;
    progress.sessionID = @"watch";
    progress.source = TSAIWatchFaceSourceWatch;
    progress.sequence = 1;
    progress.state = TSAIWatchFaceStatePreparingDial;
    [self.coordinator accept:(id)progress live:NO];
    [self.page snapshotChanged:nil];
    TSPreviewSnapshotStub *success = TSPreviewSnapshotStub.new;
    success.sessionID = progress.sessionID;
    success.sequence = 2;
    success.state = TSAIWatchFaceStateSucceeded;
    success.source = TSAIWatchFaceSourceWatch;
    success.outcome = TSAIWatchFaceInstallOutcomeSucceeded;
    [self.coordinator accept:(id)success live:NO];
    [self.page snapshotChanged:nil];
    XCTAssertEqualObjects([self.page valueForKeyPath:@"installDetail.text"], @"手机草稿已保留，可以继续编辑。");
    [[self.page valueForKey:@"doneButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.source"], self.sourceImage);
    XCTAssertEqualObjects([self.page valueForKeyPath:@"editorState.timePosition"], @(eTSDialTimePositionRight));
    XCTAssertTrue([[self.page valueForKey:@"installButton"] isEnabled]);
}

// 为已有手机草稿应用测试模板。
- (void)applyTestLayout {
    [self applyTestLayoutToPage:self.page];
}

// 只提供两个合法位置，验证选择器受模板约束。
- (void)applyTestLayoutToPage:(TSLocalDraftTestPage *)page {
    TSCustomDialPositionOption *top = [[TSCustomDialPositionOption alloc]
        initWithPosition:eTSDialTimePositionTop frame:CGRectMake(145, 12, 112, 50)];
    TSCustomDialPositionOption *right = [[TSCustomDialPositionOption alloc]
        initWithPosition:eTSDialTimePositionRight frame:CGRectMake(270, 102, 112, 50)];
    TSCustomDialStyleConstraint *constraint = [[TSCustomDialStyleConstraint alloc]
        initWithScreenSize:self.screen.screenSize screenShape:self.screen.shape
        styles:@[] positions:@[top, right] allowColorTint:NO];
    [page applyLayout:constraint timeImage:self.sourceImage];
}

// 选择位置、换图再返回、裁切和安装应共用位置，时间图只叠加在预览上。
- (void)testConfirmedCropKeepsPreviewPositionAndInstallsBackgroundOnly {
    [self applyTestLayout];
    TSDialTimePositionView *positions = [self.page valueForKeyPath:@"scrollView.positions"];
    XCTAssertFalse(positions.hidden);
    positions.onPositionSelected(eTSDialTimePositionRight);
    positions.onPositionSelected(eTSDialTimePositionLeft);
    [self.page selectMaterialAtIndex:1];
    [self.page selectMaterialAtIndex:0];
    TSDialImageCropVC *editor = [self openEditor];
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    TSDialPreviewView *preview = [self.page valueForKey:@"localPreview"];
    preview.frame = CGRectMake(0, 0, 340, 240);
    [preview layoutIfNeeded];
    UIImageView *time = [preview valueForKey:@"timeView"];
    XCTAssertFalse(time.hidden);
    XCTAssertGreaterThan(CGRectGetMinX(time.frame), CGRectGetMidX(time.superview.bounds));
    [self.page installLocalImage:nil];
    XCTAssertEqual(self.coordinator.submittedPositionForTest, eTSDialTimePositionRight);
    XCTAssertEqual(self.coordinator.submittedImage, [self.page valueForKeyPath:@"localDraft.image"]);
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.source"], self.sourceImage);
}

// 素材缺失时恢复顶部，不提交之前选中的位置。
- (void)testUnavailableLayoutClearsPositionButKeepsDraft {
    [self applyTestLayout];
    TSDialTimePositionView *positions = [self.page valueForKeyPath:@"scrollView.positions"];
    positions.onPositionSelected(eTSDialTimePositionRight);
    [self.page applyLayout:nil timeImage:nil];
    XCTAssertTrue(positions.hidden);
    XCTAssertTrue([[self.page valueForKeyPath:@"localPreview.timeView"] isHidden]);
    [self.page installLocalImage:nil];
    XCTAssertEqual(self.coordinator.submittedImage, self.sourceImage);
    XCTAssertEqual(self.coordinator.submittedPositionForTest, eTSDialTimePositionTop);
}

// 圆屏仅在展示时遮罩；屏幕无效时禁用操作，几何变化后基于原图重新构图。
- (void)testRoundPreviewAndCanvasChangeDoNotBakeMaskIntoImage {
    self.screen.screenSize = CGSizeZero;
    [self.page render];
    XCTAssertFalse([[self.page valueForKey:@"cropButton"] isEnabled]);
    XCTAssertFalse([[self.page valueForKey:@"installButton"] isEnabled]);
    self.screen.screenSize = CGSizeMake(256, 256);
    self.screen.shape = eTSPeriphShapeCircle;
    [self.page render];
    TSDialPreviewView *preview = [self.page valueForKey:@"localPreview"];
    preview.frame = CGRectMake(0, 0, 340, 240);
    [preview layoutIfNeeded];
    UIView *screen = [preview valueForKey:@"screenView"];
    XCTAssertEqualWithAccuracy(screen.layer.cornerRadius, screen.bounds.size.width / 2, 0.001);
    TSDialImageCropVC *editor = [self openEditor];
    UIScrollView *scroll = [editor valueForKey:@"imageScroll"];
    XCTAssertEqualWithAccuracy(scroll.layer.cornerRadius, scroll.bounds.size.width / 2, 0.001);
    scroll.contentOffset = CGPointZero;
    [[editor valueForKey:@"applyButton"] sendActionsForControlEvents:UIControlEventTouchUpInside];
    UIImage *background = [self.page valueForKeyPath:@"localDraft.image"];
    XCTAssertEqual(CGImageGetWidth(background.CGImage), 256u);
    [self assertCornerOfImage:background red:YES];
    self.screen.screenSize = CGSizeMake(240, 280);
    self.screen.shape = eTSPeriphShapeVerticalRectangle;
    [self.page render];
    XCTAssertEqual([self.page valueForKeyPath:@"localDraft.image"], self.sourceImage);
    XCTAssertNil([self.page valueForKeyPath:@"localDraft.crop"]);
}

@end

// 仅注册到本地替身，不替换真机 SDK 的模板回调。
@interface TSAIWatchFaceDemoCoordinator (TemplateTests)
// 在测试接口上注册当前协调器的模板回调。
- (void)registerAIWatchFaceTemplateWithDial:(id<TSPeripheralDialInterface>)dial;
@end

// 分开模拟表盘安装受理和模板查询的接口。
@interface TSLocalTemplateDialStub : NSObject
// 协调器注册的模板查询回调。
@property (nonatomic, copy) TSDialTemplateResource *(^provider)(TSPeripheral *);
// 由测试控制交付时机的安装受理回调。
@property (nonatomic, copy) void (^acceptance)(NSString *, NSError *);
// 供模板回调同步查询的 SDK 快照。
@property (nonatomic, strong) TSPreviewSnapshotStub *current;
@end

@implementation TSLocalTemplateDialStub
// 保存模板查询回调，供测试模拟设备请求。
- (void)registerAIWatchFaceTemplateProvider:(TSDialTemplateResource *(^)(TSPeripheral *))provider {
    self.provider = provider;
}

// 保存受理回调，供测试分别模拟接受或拒绝。
- (void)installAIWatchFaceWithImage:(UIImage *)image options:(TSDialInstallOptions *)options
                        completion:(void (^)(NSString *, NSError *))completion {
    self.acceptance = completion;
}

// 返回测试为当前会话设置的表盘快照。
- (TSAIWatchFaceSnapshot *)currentAIWatchFaceSnapshot {
    return (id)self.current;
}
@end

// 验证手机选定的时间位置仅在匹配的设备和会话中生效。
@interface TSAIWatchFacePositionTests : XCTestCase
// 负责提交图片和注册模板回调的待测协调器。
@property (nonatomic, strong) TSAIWatchFaceDemoCoordinator *owner;
// 控制受理结果和模板请求时机的表盘接口替身。
@property (nonatomic, strong) TSLocalTemplateDialStub *dial;
// 用于匹配模板和安装会话的测试手表。
@property (nonatomic, strong) TSPeripheral *peripheral;
@end

@implementation TSAIWatchFacePositionTests

// 用隔离的设备、连接和请求，不操作宿主绑定。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.owner = TSAIWatchFaceDemoCoordinator.new;
    self.dial = TSLocalTemplateDialStub.new;
    self.peripheral = TSPeripheral.new;
    self.peripheral.projectInfo.projectId = @"0000620c";
    self.peripheral.systemInfo.mac = @"00:00:00:00:01:02";
    TSDeviceBindingRecord *record = TSDeviceBindingRecord.new;
    record.macAddress = self.peripheral.systemInfo.mac;
    [self.owner setValue:record forKey:@"binding"];
    [self.owner setValue:self.dial forKey:@"dial"];
    [self.owner registerAIWatchFaceTemplateWithDial:(id)self.dial];
    XCTAssertNotNil(self.dial.provider);
    self.dial.current = TSPreviewSnapshotStub.new;
    self.dial.current.sessionID = @"independent";
    self.dial.current.source = TSAIWatchFaceSourceApp;
    self.dial.current.state = TSAIWatchFaceStatePreparingDial;
}

// 依照当前 SDK 的先受理、再后台请求模板顺序交付。
- (void)submitPosition:(TSDialTimePosition)position {
    [self.owner installLocalImage:UIImage.new position:position completion:^(NSString *sessionID, NSError *error) {
        XCTAssertNil(error);
        XCTAssertNotNil(sessionID);
    }];
    XCTAssertNotNil(self.dial.acceptance);
    self.dial.acceptance(self.dial.current.sessionID, nil);
    self.dial.acceptance = nil;
}

// 模板与手机原图分别处理。四个方向只对匹配设备及手机独立安装生效。
- (void)testPositionIsScopedToCurrentPhoneSessionAndDevice {
    for (NSNumber *value in @[@(eTSDialTimePositionTop), @(eTSDialTimePositionBottom),
                              @(eTSDialTimePositionLeft), @(eTSDialTimePositionRight)]) {
        self.dial.current.sessionID = NSUUID.UUID.UUIDString;
        [self submitPosition:(TSDialTimePosition)value.unsignedIntegerValue];
        TSDialTemplateResource *resource = self.dial.provider(self.peripheral);
        XCTAssertEqualObjects(resource.templateFilePath.lastPathComponent, @"dial_burn.zip");
        XCTAssertEqual(resource.position, value.unsignedIntegerValue);
    }
    self.dial.current.imageID = @"watch-preview";
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    self.dial.current.imageID = nil;
    self.dial.current.source = TSAIWatchFaceSourceWatch;
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    self.dial.current.source = TSAIWatchFaceSourceApp;
    self.peripheral.systemInfo.mac = @"00:00:00:00:01:03";
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    self.peripheral.systemInfo.mac = @"00:00:00:00:01:02";
    self.dial.current.sessionID = @"other";
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    self.peripheral.projectInfo.projectId = @"other-project";
    XCTAssertNil(self.dial.provider(self.peripheral));
}

// 手表图就绪，模板回调和页面从同一个 SDK 快照读取版本。
- (TSPreviewSnapshotStub *)watchPreview:(NSString *)identifier canConfirm:(BOOL)allowed {
    TSPreviewSnapshotStub *event = TSPreviewSnapshotStub.new;
    event.sessionID = @"watch-session";
    event.imageID = identifier;
    event.state = TSAIWatchFaceStateWaitingForConfirmation;
    event.source = TSAIWatchFaceSourceNone;
    event.previewImage = UIImage.new;
    event.canConfirm = allowed;
    event.sequence = self.dial.current.sequence + 1;
    self.dial.current = event;
    [self.owner accept:(id)event live:NO];
    return event;
}

// 模拟后台制表先于页面收到来源通知，不能根据最近点击猜测获胜端。
- (void)claimWatchImageFrom:(TSAIWatchFaceSource)source {
    TSPreviewSnapshotStub *build = TSPreviewSnapshotStub.new;
    build.sessionID = self.dial.current.sessionID;
    build.imageID = self.dial.current.imageID;
    build.sequence = self.dial.current.sequence + 1;
    build.source = source;
    build.state = TSAIWatchFaceStatePreparingDial;
    self.dial.current = build;
}

// 验证仅手机确认时采用所选时间位置，手表确认仍使用顶部。
- (void)testOnlyPhoneConfirmationAppliesWatchImageSelection {
    for (NSNumber *origin in @[@(TSAIWatchFaceSourceApp), @(TSAIWatchFaceSourceWatch)]) {
        TSPreviewSnapshotStub *image = [self watchPreview:NSUUID.UUID.UUIDString canConfirm:YES];
        XCTAssertTrue([self.owner selectWatchPosition:eTSDialTimePositionRight forSnapshot:(id)image]);
        XCTAssertEqual([self.owner watchPositionForSnapshot:(id)image], eTSDialTimePositionRight);
        [self claimWatchImageFrom:origin.integerValue];
        TSDialTimePosition expected = origin.integerValue == TSAIWatchFaceSourceApp ?
            eTSDialTimePositionRight : eTSDialTimePositionTop;
        XCTAssertEqual(self.dial.provider(self.peripheral).position, expected);
        XCTAssertFalse([self.owner selectWatchPosition:eTSDialTimePositionLeft forSnapshot:(id)image]);
        [self.owner accept:(id)self.dial.current live:NO];
        XCTAssertEqual([self.owner watchPositionForSnapshot:(id)self.dial.current], expected);
        XCTAssertEqual(self.dial.provider(self.peripheral).position, expected);
        self.dial.current.imageID = nil;
        XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    }
}

// 验证重新生成图片、切换设备或解绑后不会沿用原图的时间位置。
- (void)testWatchSelectionCannotLeakAcrossRegenerationOrDevice {
    TSPreviewSnapshotStub *first = [self watchPreview:@"first" canConfirm:YES];
    XCTAssertTrue([self.owner selectWatchPosition:eTSDialTimePositionBottom forSnapshot:(id)first]);
    self.owner.hiddenImageID = first.imageID;
    XCTAssertFalse([self.owner selectWatchPosition:eTSDialTimePositionRight forSnapshot:(id)first]);
    self.owner.hiddenImageID = nil;
    XCTAssertEqual([self.owner watchPositionForSnapshot:(id)first], eTSDialTimePositionBottom);
    TSPreviewSnapshotStub *second = [self watchPreview:@"second" canConfirm:YES];
    XCTAssertEqual([self.owner watchPositionForSnapshot:(id)second], eTSDialTimePositionTop);
    XCTAssertFalse([self.owner selectWatchPosition:eTSDialTimePositionRight forSnapshot:(id)first]);
    XCTAssertTrue([self.owner selectWatchPosition:eTSDialTimePositionLeft forSnapshot:(id)second]);
    [self claimWatchImageFrom:TSAIWatchFaceSourceApp];
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionLeft);
    self.peripheral.systemInfo.mac = @"00:00:00:00:01:03";
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    self.peripheral.systemInfo.mac = @"00:00:00:00:01:02";
    [self.owner endBinding];
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
}

// 验证失去确认权限或未选择位置时使用默认顶部布局。
- (void)testPermissionLossAndNoSelectionKeepDefaultPosition {
    TSPreviewSnapshotStub *image = [self watchPreview:@"image" canConfirm:YES];
    XCTAssertTrue([self.owner selectWatchPosition:eTSDialTimePositionLeft forSnapshot:(id)image]);
    TSPreviewSnapshotStub *locked = [self watchPreview:@"image" canConfirm:NO];
    XCTAssertFalse([self.owner selectWatchPosition:eTSDialTimePositionRight forSnapshot:(id)locked]);
    XCTAssertFalse([self.owner selectWatchPosition:eTSDialTimePositionRight forSnapshot:(id)image]);
    XCTAssertEqual([self.owner watchPositionForSnapshot:(id)locked], eTSDialTimePositionTop);
    [self watchPreview:@"image" canConfirm:YES];
    [self claimWatchImageFrom:TSAIWatchFaceSourceApp];
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
}

// 被拒绝的第二次提交不能覆盖先前配置。收到本次失败后恢复顶部。
- (void)testRejectionCannotOverwriteAcceptedPositionAndFailureClearsIt {
    [self submitPosition:eTSDialTimePositionRight];
    [self.owner installLocalImage:UIImage.new position:eTSDialTimePositionLeft
                      completion:^(NSString *sessionID, NSError *error) {
        XCTAssertNil(sessionID);
        XCTAssertEqual(error.code, TSAIWatchFaceErrorBusy);
    }];
    self.dial.acceptance(nil, [NSError errorWithDomain:TSAIWatchFaceErrorDomain code:TSAIWatchFaceErrorBusy
        userInfo:@{NSLocalizedDescriptionKey: @"设备忙"}]);
    self.dial.acceptance = nil;
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionRight);
    TSPreviewSnapshotStub *failure = TSPreviewSnapshotStub.new;
    failure.sessionID = self.dial.current.sessionID;
    failure.state = TSAIWatchFaceStateFailed;
    failure.sequence = 1;
    [self.owner accept:(id)failure live:NO];
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
}

// 在真实后台队列读取模板，断连清除；重新绑定后迟到的受理结果不能重新启用旧位置。
- (void)testBackgroundReadAndDisconnectInvalidatePhoneSelection {
    [self submitPosition:eTSDialTimePositionLeft];
    XCTestExpectation *read = [self expectationWithDescription:@"后台读取模板位置"];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionLeft);
        [read fulfill];
    });
    [self waitForExpectations:@[read] timeout:2.0];
    TSPreviewSnapshotStub *saved = self.dial.current;
    self.dial.current = nil;
    [self.owner refresh];
    self.dial.current = saved;
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
    [self.owner installLocalImage:UIImage.new position:eTSDialTimePositionBottom
                      completion:^(NSString *sessionID, NSError *error) {}];
    [self.owner endBinding];
    self.dial.acceptance(saved.sessionID, nil);
    self.dial.acceptance = nil;
    XCTAssertEqual(self.dial.provider(self.peripheral).position, eTSDialTimePositionTop);
}
@end
