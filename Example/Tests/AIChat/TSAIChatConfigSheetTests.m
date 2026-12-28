//
//  TSAIChatConfigSheetTests.m
//  TopStepComKit-Git_Tests
//
//  Created by Codex on 2026/10/28.
//

#import <XCTest/XCTest.h>
#import <objc/runtime.h>

#import <TopStepAIKit/TSAIChatAudioProcessingConfiguration.h>
#import <TopStepAIKit/TSAIChatConfig.h>

#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/Aurora/TSAIChatAudioPreference.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/Aurora/TSAIChatAudioSheet.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/Aurora/TSAIChatDockView.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/Chat/TSAIChatConfigSheet.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/Session/TSAIChatDeviceSessionCoordinator.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Assistant/TSAIChatVC.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Common/TSAIVadThresholdView.h"
#import "../../TopStepComKit-Git/Source/Device/AIKit/Speech/AIASRMic/TSAIASRDeviceMicVC.h"

// 只在测试中读取编辑快照，不增加正式公开接口。
@interface TSAIChatConfigSheet (AudioProcessingTests)

@property (nonatomic, strong, readonly) TSAIChatConfig *editingConfig;
@property (nonatomic, strong, readonly) UIButton *audioRouteButton;
@property (nonatomic, strong, readonly) TSAIVadThresholdView *vadThresholdView;
- (TSAIChatConfig *)snapshotFromForm;

@end

// 使用真实页面生成请求，仅替换设备识别服务。
@interface TSAIASRDeviceMicVC (ThresholdTests)
@property (nonatomic, strong, readonly) TSAIVadThresholdView *vadThresholdView;
@property (nonatomic, assign) TSAILanguage selectedLanguage;
- (void)onStartTap;
@end

@interface TSAIVadTestMicVC : TSAIASRDeviceMicVC
// 记录交给识别服务的配置。
@property (nonatomic, strong) TSAIASRDeviceMicConfig *receivedConfig;
// 由用例控制会话结束。
@property (nonatomic, copy) TSAIASRDeviceMicCompletionBlock finishRecognition;
@end

@implementation TSAIVadTestMicVC

// 测试不依赖蓝牙、鉴权或网络连接。
- (id<TSAISpeechInterface>)speech {
    return (id<TSAISpeechInterface>)self;
}

// 截获页面提交的配置和回调，不启动真实录音。
- (NSString *)recognizeSpeechWithDeviceMicConfig:(TSAIASRDeviceMicConfig *)config
                                onPartialResult:(TSAIASRPartialBlock)onPartialResult
                                     completion:(TSAIASRDeviceMicCompletionBlock)completion {
    self.receivedConfig = config;
    self.finishRecognition = completion;
    return @"mic-threshold-test";
}

@end

@interface TSAIChatConfigSheetTests : XCTestCase

@end

@implementation TSAIChatConfigSheetTests

#pragma mark - 公开方法

// 默认继承，拖动按百分之一取值，重新打开后回显，恢复全局不改原会话。
- (void)testChatThresholdSnapshotAndReset {
    TSAIChatConfigSheet *sheet = [[TSAIChatConfigSheet alloc] initWithConfig:nil];
    sheet.hidesAudioRouteSelection = YES;
    [sheet loadViewIfNeeded];
    if (![TSAIChatConfig instancesRespondToSelector:NSSelectorFromString(@"setVadThreshold:")]) {
        XCTAssertNil(sheet.vadThresholdView);
        return;
    }
    XCTAssertTrue([sheet.vadThresholdView isDescendantOfView:sheet.view]);
    XCTAssertNil([[sheet snapshotFromForm] valueForKey:@"vadThreshold"]);
    UISlider *slider = [sheet.vadThresholdView valueForKey:@"slider"];
    slider.value = 0.203f;
    [slider sendActionsForControlEvents:UIControlEventValueChanged];
    TSAIChatConfig *saved = [sheet snapshotFromForm];
    XCTAssertEqualObjects([saved valueForKey:@"vadThreshold"], @(0.2f));
    XCTAssertNil([sheet.editingConfig valueForKey:@"vadThreshold"]);
    XCTAssertEqualWithAccuracy(saved.silenceBeforeReplyInterval, 0.8, 0.001);

    TSAIChatConfigSheet *reopened = [[TSAIChatConfigSheet alloc] initWithConfig:saved];
    [reopened loadViewIfNeeded];
    UILabel *label = [reopened.vadThresholdView valueForKey:@"valueLabel"];
    XCTAssertEqualObjects(label.text, @"0.20");
    UIButton *reset = [reopened.vadThresholdView valueForKey:@"resetButton"];
    [reset sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertNil([[reopened snapshotFromForm] valueForKey:@"vadThreshold"]);
    XCTAssertEqualObjects([saved valueForKey:@"vadThreshold"], @(0.2f));
}

// 真实启动入口传递 0、1 和 nil，识别中锁定，完成后允许下一次修改。
- (void)testDeviceMicThresholdBoundariesAndSessionIsolation {
    TSAIVadTestMicVC *page = [[TSAIVadTestMicVC alloc] init];
    [page loadViewIfNeeded];
    if (![TSAIASRDeviceMicConfig instancesRespondToSelector:NSSelectorFromString(@"setVadThreshold:")]) {
        XCTAssertNil(page.vadThresholdView);
        return;
    }
    page.selectedLanguage = TSAILanguageChineseSimplified;
    XCTAssertTrue([page.vadThresholdView isDescendantOfView:page.view]);
    UISlider *slider = [page.vadThresholdView valueForKey:@"slider"];
    UIButton *reset = [page.vadThresholdView valueForKey:@"resetButton"];
    for (NSNumber *threshold in @[@0, @1, @0.9f]) {
        slider.value = threshold.floatValue;
        [slider sendActionsForControlEvents:UIControlEventValueChanged];
        [page onStartTap];
        XCTAssertEqualObjects([page.receivedConfig valueForKey:@"vadThreshold"], threshold);
        XCTAssertFalse(page.vadThresholdView.userInteractionEnabled);
        XCTAssertNotNil(page.finishRecognition);
        if (!page.finishRecognition) { return; }
        page.finishRecognition(nil, nil);
        XCTAssertTrue(page.vadThresholdView.userInteractionEnabled);
    }
    TSAIASRDeviceMicConfig *previous = page.receivedConfig;
    [reset sendActionsForControlEvents:UIControlEventTouchUpInside];
    [page onStartTap];
    XCTAssertNil([page.receivedConfig valueForKey:@"vadThreshold"]);
    XCTAssertEqualObjects([previous valueForKey:@"vadThreshold"], @(0.9f));
    page.finishRecognition(nil, nil);
}

// 打开配置表不能共享调用方的可变处理偏好，取消后外部配置仍保持原值。
- (void)testEditingSnapshotDoesNotMutateCallerProcessingPreferences {
    TSAIChatConfig *original = [TSAIChatConfig defaultConfig];
    original.audioProcessingConfiguration = [TSAIChatAudioProcessingConfiguration defaultConfiguration];
    original.audioProcessingConfiguration.echoControlPolicy = TSAIChatEchoControlPolicyRequireAEC;
    TSAIChatConfigSheet *sheet = [[TSAIChatConfigSheet alloc] initWithConfig:original];

    sheet.editingConfig.audioProcessingConfiguration.echoControlPolicy = TSAIChatEchoControlPolicyAutomatic;
    sheet.editingConfig.audioProcessingConfiguration.speechDetectionSensitivity = TSAIChatSpeechDetectionSensitivityLow;

    XCTAssertEqual(original.audioProcessingConfiguration.echoControlPolicy, TSAIChatEchoControlPolicyRequireAEC);
    XCTAssertEqual(original.audioProcessingConfiguration.speechDetectionSensitivity,
                   TSAIChatSpeechDetectionSensitivityNormal);
}

// 复制表单快照时不能丢失当前没有控件的会话边界和单轮参数。
- (void)testEditingSnapshotPreservesHiddenSessionBoundaries {
    TSAIChatConfig *original = [TSAIChatConfig defaultConfig];
    original.conversationMode = TSAIChatConversationModeSingleRound;
    original.endsInputOnSilence = NO;
    original.maximumInputDuration = 12.0;
    original.roundIdleTimeout = 0;
    original.expectedDeviceRequestIdentifier = @"expected-device-request";
    original.opensDeviceChatSession = YES;
    TSAIChatConfigSheet *sheet = [[TSAIChatConfigSheet alloc] initWithConfig:original];

    XCTAssertEqual(sheet.editingConfig.conversationMode, TSAIChatConversationModeSingleRound);
    XCTAssertFalse(sheet.editingConfig.endsInputOnSilence);
    XCTAssertEqual(sheet.editingConfig.maximumInputDuration, 12.0);
    XCTAssertEqual(sheet.editingConfig.roundIdleTimeout, 0);
    XCTAssertTrue(sheet.editingConfig.opensDeviceChatSession);
    XCTAssertEqualObjects(sheet.editingConfig.expectedDeviceRequestIdentifier, @"expected-device-request");
}

// 分阶段单轮的更多设置不能绕过播放面板指定设备麦，其余线路保留原入口。
- (void)testManualRouteSelectorIsOnlyRemovedWhenCaptureIsAutomatic {
    for (NSNumber *hidden in @[@YES, @NO]) {
        TSAIChatConfigSheet *sheet = [[TSAIChatConfigSheet alloc] initWithConfig:nil];
        sheet.hidesAudioRouteSelection = hidden.boolValue;
        [sheet loadViewIfNeeded];
        XCTAssertEqual([sheet.audioRouteButton isDescendantOfView:sheet.view], !hidden.boolValue);
    }
}

// nil 初始配置仍采用现有默认会话，处理偏好交由 SDK 启动时解析。
- (void)testNilInitialConfigurationKeepsDefaultProcessingRequest {
    TSAIChatConfigSheet *sheet = [[TSAIChatConfigSheet alloc] initWithConfig:nil];

    XCTAssertNotNil(sheet.editingConfig);
    XCTAssertNil(sheet.editingConfig.audioProcessingConfiguration);
    XCTAssertTrue(sheet.editingConfig.enableVoiceOutput);
}

@end

// 将偏好写入临时键，测试不改动真实用户设置，不调用系统蓝牙。
@interface TSAIChatAudioPreference (RouteTests)
@property (nonatomic, copy) NSString *inputKey;
@property (nonatomic, copy) NSString *outputKey;
@end

@interface TSAIChatDeviceSessionCoordinator (RouteTests)
- (instancetype)initPrivate;
@end

// 使用生产页面的检查、重试和失效逻辑，查询完成顺序由用例控制。
@interface TSAIChatVC (RouteTests)
- (void)reloadSingleRoundRoutes;
- (void)onSessionPhaseDidChange:(NSNotification *)notification;
- (void)invalidateSingleRoundRoutes;
- (void)applySingleRoundPreference:(TSAIChatAudioPreference *)preference;
@end

typedef void (^TSChatRouteResult)(TSAIChatAudioPreference *preference);

// 读取真实面板控件，点击测试仍通过 UIControl 事件执行。
@interface TSAIChatAudioSheet (RouteTests)
@property (nonatomic, strong, readonly) NSArray<UIControl *> *inputRows;
@property (nonatomic, strong, readonly) NSArray<UIControl *> *outputRows;
@end

@interface TSChatRouteCoordinator : TSAIChatDeviceSessionCoordinator
// BLE 连接状态与系统音频端口独立。
@property (nonatomic, assign) BOOL deviceConnected;
// 鉴权回调与路由查询按不同顺序到达。
@property (nonatomic, assign) TSAIAuthorizationState authorizationState;
// 鉴权成功后，服务仍可能暂时不可用。
@property (nonatomic, strong, nullable) NSError *serviceError;
@end

@implementation TSChatRouteCoordinator

// 跳过全局单例，保留生产路由构造逻辑。
+ (instancetype)allocWithZone:(struct _NSZone *)zone {
    return class_createInstance(self, 0);
}

// 模拟 BLE 连接和断开。
- (BOOL)isHeadsetConnected {
    return self.deviceConnected;
}

// 路由用例不连接真实 AI 服务。
- (TSAIAuthorizationState)currentAuthorizationState {
    return self.authorizationState;
}

// 模拟当前鉴权状态对应的会话资格。
- (NSError *)startAvailabilityError {
    if (self.authorizationState == TSAIAuthorizationStateAuthenticated) return self.serviceError;
    return [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeAuthorizationRequired
                           userInfo:@{NSLocalizedDescriptionKey: @"AI 未鉴权"}];
}

@end

@interface TSChatAudioRouteTests : XCTestCase
// 逐轮生成配置，检查偏好变更不能影响前一轮。
@property (nonatomic, strong) TSChatRouteCoordinator *coordinator;
// 保留各模式的独立偏好。
@property (nonatomic, strong) TSAIChatAudioPreference *single;
@property (nonatomic, strong) TSAIChatAudioPreference *continuous;
// 模拟厂商、耳机和设备完整路由的动态状态。
@property (nonatomic, assign) BOOL microphoneAvailable;
@property (nonatomic, assign) BOOL bluetoothAvailable;
@property (nonatomic, copy) NSArray<TSAIAudioRouteCapability *> *capabilities;
// 统计后台查询次数，不依赖真实音频设备。
@property (nonatomic, assign) NSUInteger routeQueryCount;
@end

@implementation TSChatAudioRouteTests

#pragma mark - 生命周期

// 仅替换外部能力查询，厂商选择、偏好切换和输入输出解析均走真实代码。
- (void)setUp {
    [super setUp];
    self.coordinator = [[TSChatRouteCoordinator alloc] initPrivate];
    self.coordinator.deviceConnected = YES;
    self.coordinator.authorizationState = TSAIAuthorizationStateAuthenticated;
    self.microphoneAvailable = YES;
    self.bluetoothAvailable = YES;
    __weak typeof(self) weakSelf = self;
    [self replacePreferenceMethod:@selector(isEarbudsMicrophoneSelectable)
                            block:^BOOL(id receiver) { return weakSelf.microphoneAvailable; }];
    [self replacePreferenceMethod:@selector(isSystemBluetoothAudioConnected)
                            block:^BOOL(id receiver) { return weakSelf.bluetoothAvailable; }];
    [self replacePreferenceMethod:@selector(chatCapabilities)
                            block:^NSArray *(id receiver) { return weakSelf.capabilities; }];
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:YES]];
    self.single = [self preferenceForMode:TSAIChatConversationModeSingleRound];
    self.continuous = [self preferenceForMode:TSAIChatConversationModeContinuous];
}

#pragma mark - 公开方法

// 读取能力和麦克风必须在后台。页面选项、会话配置和校验复用快照。
- (void)testSingleRoundLoadsOnceOffMainAndReusesSnapshot {
    self.single.output = TSAIChatAudioOutputOptionA2DP;
    self.capabilities = [self.capabilities arrayByAddingObject:[self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                              output:TSAIAudioOutputChannelA2DP available:YES]];
    XCTestExpectation *loaded = [self expectationWithDescription:@"已缓存音频路由"];
    [TSAIChatAudioPreference loadSingleRoundPreferenceWithRouting:(id)self completion:^(TSAIChatAudioPreference *snapshot) {
        XCTAssertTrue(NSThread.isMainThread);
        XCTAssertNotNil(snapshot);
        self.capabilities = @[];
        self.bluetoothAvailable = NO;
        XCTAssertTrue(snapshot.bluetoothConnected);
        XCTAssertNil(snapshot.microphoneStatus);
        XCTAssertEqual(snapshot.routeCapabilities.count, 2u);
        TSAIChatConfig *config = [self.coordinator sessionConfigForPreference:snapshot
                                                                  voiceInput:YES endsInputOnSilence:NO];
        XCTAssertEqual(config.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
        XCTAssertEqual(config.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelA2DP);
        XCTAssertNil([snapshot unavailableReasonForRoute:config.audioRouteConfiguration deviceConnected:YES]);
        snapshot.output = TSAIChatAudioOutputOptionNone;
        XCTAssertEqual(self.single.output, TSAIChatAudioOutputOptionNone);
        XCTAssertEqual(self.routeQueryCount, 1u);
        [loaded fulfill];
    }];
    [self waitForExpectationsWithTimeout:3 handler:nil];
}

// 快速命中缓存也要显示首帧，转场结束后不再额外延时。
- (void)testImmediateRouteKeepsPreparationVisibleThroughPageEntrance {
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    UIView *microphone = [dock valueForKey:@"micButton"];
    UILabel *hint = [dock valueForKey:@"hintLabel"];
    XCTAssertEqualObjects(hint.text, @"正在准备语音…");
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertEqual(requests.count, 1u);
    requests.firstObject(self.single);
    XCTAssertEqualObjects(hint.text, @"正在准备语音…");
    XCTAssertFalse(microphone.userInteractionEnabled);
    [controller endAppearanceTransition];
    XCTAssertTrue(microphone.userInteractionEnabled);
    XCTAssertEqualObjects(hint.text, @"按住说话");
}

// 路由先返回时等待最终鉴权。鉴权失效立即熄灭，恢复后复用已确认的路由。
- (void)testRouteFirstWaitsForAuthorizationAndRespondsToRevocation {
    self.coordinator.authorizationState = TSAIAuthorizationStateAuthenticating;
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    [controller endAppearanceTransition];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    UIView *microphone = [dock valueForKey:@"micButton"];
    UILabel *hint = [dock valueForKey:@"hintLabel"];
    UIButton *retry = [dock valueForKey:@"voiceRouteRetryButton"];
    requests.firstObject(self.single);
    XCTAssertEqualObjects(hint.text, @"正在准备语音…");
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertTrue(dock.textField.enabled);
    XCTAssertTrue(retry.hidden);
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    XCTAssertTrue(microphone.userInteractionEnabled);
    [self updateAuthorization:TSAIAuthorizationStateFailed controller:controller];
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertFalse(retry.hidden);
    [self updateAuthorization:TSAIAuthorizationStateAuthenticating controller:controller];
    XCTAssertEqualObjects(hint.text, @"正在准备语音…");
    XCTAssertFalse(microphone.userInteractionEnabled);
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    XCTAssertTrue(microphone.userInteractionEnabled);
    XCTAssertEqual(requests.count, 1u);
    XCTAssertFalse(self.coordinator.isSessionActive);
}

// 已鉴权时，服务故障应提示语音不可用，恢复后可直接重试。
- (void)testAuthenticatedServiceFailureDoesNotShowAuthorizationHint {
    self.coordinator.serviceError = [NSError errorWithDomain:TSAIErrorDomain code:TSAIErrorCodeProviderUnavailable
                                                   userInfo:@{NSLocalizedDescriptionKey: @"AI 服务暂不可用"}];
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    [controller endAppearanceTransition];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    requests.firstObject(self.single);
    XCTAssertEqualObjects([[dock valueForKey:@"hintLabel"] text], @"语音暂不可用");
    self.coordinator.serviceError = nil;
    dock.onVoiceRouteRetry();
    XCTAssertEqual(requests.count, 2u);
    requests.lastObject(self.single);
    XCTAssertEqual(dock.voicePreparationState, TSAIChatVoicePreparationStateReady);
}

// 鉴权先返回时不能提前点亮，重复通知也不重复加载。
- (void)testAuthorizationFirstWaitsForCurrentRoute {
    self.coordinator.authorizationState = TSAIAuthorizationStateAuthenticating;
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    [controller endAppearanceTransition];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    UIView *microphone = [dock valueForKey:@"micButton"];
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertEqualObjects([[dock valueForKey:@"hintLabel"] text], @"正在准备语音…");
    XCTAssertEqual(requests.count, 1u);
    requests.firstObject(self.single);
    XCTAssertTrue(microphone.userInteractionEnabled);
}

// 未鉴权时未拿到音频能力，成功后补查一次，不能误用失败的快照。
- (void)testAuthorizationRestoresUnavailableRouteWithOneFreshQuery {
    self.coordinator.authorizationState = TSAIAuthorizationStateAuthenticating;
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    [controller endAppearanceTransition];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    NSArray *available = self.capabilities;
    self.capabilities = @[];
    requests.firstObject([self preferenceForMode:TSAIChatConversationModeSingleRound]);
    self.capabilities = available;
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    XCTAssertEqual(requests.count, 2u);
    XCTAssertEqual(dock.voicePreparationState, TSAIChatVoicePreparationStateCheckingRoute);
    requests.lastObject(self.single);
    XCTAssertEqual(dock.voicePreparationState, TSAIChatVoicePreparationStateReady);
}

// 查询在鉴权前启动、鉴权后才返回空结果。只允许补查一次，避免失败后无限循环。
- (void)testLatePreauthorizationFailureRetriesOnlyOnce {
    self.coordinator.authorizationState = TSAIAuthorizationStateAuthenticating;
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    TSAIChatVC *controller = [self beginVoicePageWithRequests:requests];
    [controller endAppearanceTransition];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    self.capabilities = @[];
    TSAIChatAudioPreference *empty = [self preferenceForMode:TSAIChatConversationModeSingleRound];
    requests.firstObject(empty);
    XCTAssertEqual(requests.count, 2u);
    XCTAssertEqual(dock.voicePreparationState, TSAIChatVoicePreparationStateCheckingRoute);
    requests.lastObject(empty);
    [self updateAuthorization:TSAIAuthorizationStateAuthenticated controller:controller];
    XCTAssertEqual(requests.count, 2u);
    XCTAssertEqual(dock.voicePreparationState, TSAIChatVoicePreparationStateRouteFailed);
}

// 耳机变化合并为一次补查。只有当前结果能点亮按钮，退出后迟到的回调无效。
- (void)testSingleRoundDiscardsStaleResultsAndRetriesOnlyOnDemand {
    NSMutableArray<TSChatRouteResult> *requests = [NSMutableArray array];
    [self replacePreferenceMethod:@selector(loadSingleRoundPreferenceWithRouting:completion:)
                            block:^(id receiver, id routing, TSChatRouteResult completion) {
        [requests addObject:[completion copy]];
    }];
    self.single.output = TSAIChatAudioOutputOptionPhone;
    TSAIChatVC *controller = [[TSAIChatVC alloc] init];
    [controller setValue:self.coordinator forKey:@"coordinator"];
    [controller setValue:@YES forKey:@"routePageVisible"];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    UIView *microphone = [dock valueForKey:@"micButton"];
    UIButton *retry = [dock valueForKey:@"voiceRouteRetryButton"];
    [controller reloadSingleRoundRoutes];
    [controller reloadSingleRoundRoutes];
    [controller reloadSingleRoundRoutes];
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertEqual(requests.count, 1u);
    requests.firstObject(self.single);
    XCTAssertEqual(requests.count, 2u);
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertNil([controller valueForKey:@"singleRoundPreference"]);
    NSArray *connectedRoutes = self.capabilities;
    self.capabilities = @[];
    requests.lastObject([self preferenceForMode:TSAIChatConversationModeSingleRound]);
    XCTAssertFalse(retry.hidden);
    [retry sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(requests.count, 3u);
    XCTAssertTrue(retry.hidden);
    self.capabilities = connectedRoutes;
    requests.lastObject(self.single);
    XCTAssertTrue(microphone.userInteractionEnabled);
    [controller reloadSingleRoundRoutes];
    [controller setValue:@NO forKey:@"routePageVisible"];
    [controller invalidateSingleRoundRoutes];
    requests.lastObject(self.single);
    XCTAssertEqual(requests.count, 4u);
    XCTAssertNil([controller valueForKey:@"singleRoundPreference"]);
    XCTAssertFalse(microphone.userInteractionEnabled);
}

// 只能播放和不可用的输入均不应点亮麦克风。
- (void)testPlaybackOnlyCapabilitiesKeepTextAvailable {
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelNone
                                            output:TSAIAudioOutputChannelBuiltInSpeaker available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                            output:TSAIAudioOutputChannelBuiltInSpeaker available:NO]];
    TSAIChatVC *controller = [[TSAIChatVC alloc] init];
    [controller setValue:self.coordinator forKey:@"coordinator"];
    [controller applySingleRoundPreference:[self preferenceForMode:TSAIChatConversationModeSingleRound]];
    TSAIChatDockView *dock = [controller valueForKey:@"dockView"];
    UIView *microphone = [dock valueForKey:@"micButton"];
    XCTAssertFalse(microphone.userInteractionEnabled);
    XCTAssertTrue(dock.textField.enabled);
}

// 单轮没有手动拾音控件，输出端保留五个选项。
- (void)testSingleRoundOffersOnlyPlaybackChoices {
    XCTAssertTrue(self.single.usesAutomaticInput);
    XCTAssertEqualObjects([self.single orderedInputOptions], @[]);
    XCTAssertEqual(self.single.input, TSAIChatAudioInputOptionAuto);
    XCTAssertEqual([self.single inputChannelWithHeadset:YES], TSAIAudioInputChannelAutomatic);
    XCTAssertEqual([self.single inputChannelWithHeadset:NO], TSAIAudioInputChannelAutomatic);
    XCTAssertEqualObjects([self.single orderedOutputOptions],
        (@[@(TSAIChatAudioOutputOptionSystem), @(TSAIChatAudioOutputOptionA2DP),
           @(TSAIChatAudioOutputOptionDevice), @(TSAIChatAudioOutputOptionPhone),
           @(TSAIChatAudioOutputOptionNone)]));
}

// 面板打开期间 BLE 断开再连接只影响设备播放。切换提供方后旧控件不能改写新偏好。
- (void)testOpenSheetRestoresDevicePlaybackAndRejectsPendingTapAfterProviderSwitch {
    self.single.input = TSAIChatAudioInputOptionPhone;
    self.single.output = TSAIChatAudioOutputOptionSystem;
    self.capabilities = [self.capabilities arrayByAddingObjectsFromArray:@[
        [self capabilityForInput:TSAIAudioInputChannelBuiltInMic output:TSAIAudioOutputChannelOpus available:YES],
        [self capabilityForInput:TSAIAudioInputChannelNone output:TSAIAudioOutputChannelOpus available:YES]]];
    UIView *host = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 390, 844)];
    __block NSUInteger changes = 0;
    TSAIChatAudioSheet *sheet = [TSAIChatAudioSheet showInView:host headsetConnected:NO
        conversationMode:TSAIChatConversationModeSingleRound onChange:^{ changes++; }];
    XCTAssertEqual(sheet.inputRows.count, 0u);
    XCTAssertEqual(sheet.outputRows.count, 5u);
    UIControl *deviceOutput = [self rowForOption:TSAIChatAudioOutputOptionDevice inRows:sheet.outputRows];
    XCTAssertNotNil(deviceOutput);
    XCTAssertFalse(deviceOutput.enabled);
    [sheet updateHeadsetConnected:YES];
    XCTAssertTrue(deviceOutput.enabled);
    XCTAssertEqual(sheet.inputRows.count, 0u);
    [deviceOutput sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(changes, 1u);
    XCTAssertEqual(self.single.input, TSAIChatAudioInputOptionAuto);
    XCTAssertEqual(self.single.output, TSAIChatAudioOutputOptionDevice);
    self.capabilities = @[];
    TSAIChatAudioPreference *legacy = [self preferenceForMode:TSAIChatConversationModeSingleRound];
    legacy.input = TSAIChatAudioInputOptionPhone;
    [deviceOutput sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqual(changes, 1u);
    XCTAssertEqual(sheet.inputRows.count, 3u);
    XCTAssertEqual(legacy.input, TSAIChatAudioInputOptionPhone);
    XCTAssertNil([self rowForOption:TSAIChatAudioInputOptionDevice inRows:sheet.inputRows]);
    XCTAssertNil([self rowForOption:TSAIChatAudioOutputOptionDevice inRows:sheet.outputRows]);
    [sheet dismiss];
}

// 历史的三种手动输入一律发自动请求，三种旧设置和文字均逐一验证五种播放端。
- (void)testTwentyLegacyCombinationsUseAutomaticVoiceOrNoCaptureAndKeepPlayback {
    NSArray *inputs = @[@[@(TSAIChatAudioInputOptionPhone), @(TSAIAudioInputChannelBuiltInMic)],
                        @[@(TSAIChatAudioInputOptionDevice), @(TSAIAudioInputChannelOpus)],
                        @[@(TSAIChatAudioInputOptionSCO), @(TSAIAudioInputChannelSCO)],
                        @[@(TSAIChatAudioInputOptionDevice), @(TSAIAudioInputChannelNone)]];
    NSArray *outputs = @[@[@(TSAIChatAudioOutputOptionPhone), @(TSAIAudioOutputChannelBuiltInSpeaker)],
                         @[@(TSAIChatAudioOutputOptionDevice), @(TSAIAudioOutputChannelOpus)],
                         @[@(TSAIChatAudioOutputOptionA2DP), @(TSAIAudioOutputChannelA2DP)],
                         @[@(TSAIChatAudioOutputOptionSystem), @(TSAIAudioOutputChannelSystemDefault)],
                         @[@(TSAIChatAudioOutputOptionNone), @(TSAIAudioOutputChannelNone)]];
    NSUInteger requests = 0;
    for (NSArray<NSNumber *> *input in inputs) {
        self.single.input = input.firstObject.integerValue;
        XCTAssertEqual(self.single.input, TSAIChatAudioInputOptionAuto);
        XCTAssertNil([NSUserDefaults.standardUserDefaults objectForKey:self.single.inputKey]);
        TSAIAudioInputChannel legacyInput = input.lastObject.integerValue;
        BOOL voice = legacyInput != TSAIAudioInputChannelNone;
        for (NSArray<NSNumber *> *output in outputs) {
            self.single.output = output.firstObject.integerValue;
            TSAIAudioOutputChannel expectedOutput = output.lastObject.integerValue;
            TSAIAudioInputChannel hostInput = legacyInput == TSAIAudioInputChannelOpus
                ? TSAIAudioInputChannelBuiltInMic : legacyInput;
            BOOL duplex = hostInput == TSAIAudioInputChannelSCO && expectedOutput == TSAIAudioOutputChannelA2DP;
            self.capabilities = @[[self capabilityForInput:hostInput
                                                    output:duplex ? TSAIAudioOutputChannelSCO : expectedOutput available:YES],
                                  [self capabilityForInput:TSAIAudioInputChannelSCO
                                                   output:TSAIAudioOutputChannelBuiltInSpeaker available:duplex]];
            TSAIChatConfig *config = [self singleRoundWithVoice:voice];
            TSAIAudioRouteConfiguration *route = config.audioRouteConfiguration;
            XCTAssertEqual(config.conversationMode, TSAIChatConversationModeSingleRound);
            XCTAssertFalse(config.opensDeviceChatSession);
            XCTAssertFalse(config.endsInputOnSilence);
            XCTAssertEqual(config.enableVoiceOutput, expectedOutput != TSAIAudioOutputChannelNone);
            XCTAssertEqual(route.inputChannel, voice ? TSAIAudioInputChannelAutomatic : TSAIAudioInputChannelNone);
            XCTAssertEqual(route.outputChannel, expectedOutput, @"拾音 %@，播放 %@", input, output);
            XCTAssertEqual(route.routeUnavailablePolicy, TSAIAudioRouteUnavailablePolicyFail);
            XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
            requests++;
        }
    }
    XCTAssertEqual(requests, 20u);
}

// 全部相邻组合均走页面真实的文字与语音参数，且下一次选择不改写前一轮的冻结配置。
- (void)testEveryOrderedPairKeepsBothSessionConfigurations {
    NSDictionary<NSNumber *, NSNumber *> *inputs = @{
        @(TSAIAudioInputChannelBuiltInMic): @(TSAIChatAudioInputOptionPhone),
        @(TSAIAudioInputChannelOpus): @(TSAIChatAudioInputOptionDevice),
        @(TSAIAudioInputChannelSCO): @(TSAIChatAudioInputOptionSCO),
        @(TSAIAudioInputChannelNone): @(TSAIChatAudioInputOptionDevice)
    };
    NSDictionary<NSNumber *, NSNumber *> *outputs = @{
        @(TSAIAudioOutputChannelBuiltInSpeaker): @(TSAIChatAudioOutputOptionPhone),
        @(TSAIAudioOutputChannelOpus): @(TSAIChatAudioOutputOptionDevice),
        @(TSAIAudioOutputChannelA2DP): @(TSAIChatAudioOutputOptionA2DP),
        @(TSAIAudioOutputChannelSystemDefault): @(TSAIChatAudioOutputOptionSystem),
        @(TSAIAudioOutputChannelNone): @(TSAIChatAudioOutputOptionNone)
    };
    NSMutableArray<TSAIAudioRouteCapability *> *routes = [NSMutableArray array];
    for (NSNumber *input in inputs) {
        for (NSNumber *output in outputs) {
            BOOL duplex = input.integerValue == TSAIAudioInputChannelSCO && output.integerValue == TSAIAudioOutputChannelA2DP;
            [routes addObject:[self capabilityForInput:input.integerValue
                output:duplex ? TSAIAudioOutputChannelSCO : output.integerValue available:YES]];
        }
    }
    // 遍历历史二十组偏好，但当前提供方只声明手机、耳机和文字。
    NSMutableArray<TSAIAudioRouteCapability *> *current = [NSMutableArray array];
    for (TSAIAudioRouteCapability *route in routes) {
        if (route.inputChannel != TSAIAudioInputChannelOpus) {
            [current addObject:route];
        }
    }
    self.capabilities = current;
    NSUInteger transitions = 0;
    for (TSAIAudioRouteCapability *first in routes) {
        for (TSAIAudioRouteCapability *second in routes) {
            NSMutableArray<TSAIChatConfig *> *snapshots = [NSMutableArray array];
            for (TSAIAudioRouteCapability *route in @[first, second]) {
                self.single.input = inputs[@(route.inputChannel)].integerValue;
                self.single.output = route.outputChannel == TSAIAudioOutputChannelSCO
                    ? TSAIChatAudioOutputOptionA2DP : outputs[@(route.outputChannel)].integerValue;
                BOOL voice = route.inputChannel != TSAIAudioInputChannelNone;
                TSAIChatConfig *config = [self.coordinator sessionConfigForMode:TSAIChatConversationModeSingleRound
                    voiceInput:voice endsInputOnSilence:!voice];
                [snapshots addObject:config];
            }
            XCTAssertNotEqual(snapshots.firstObject, snapshots.lastObject);
            for (NSUInteger i = 0; i < snapshots.count; i++) {
                TSAIChatConfig *config = snapshots[i];
                TSAIAudioRouteCapability *expected = i == 0 ? first : second;
                TSAIAudioInputChannel input = expected.inputChannel == TSAIAudioInputChannelNone
                    ? TSAIAudioInputChannelNone : TSAIAudioInputChannelAutomatic;
                TSAIAudioOutputChannel output = expected.outputChannel == TSAIAudioOutputChannelSCO
                    ? TSAIAudioOutputChannelA2DP : expected.outputChannel;
                XCTAssertEqual(config.audioRouteConfiguration.inputChannel, input);
                XCTAssertEqual(config.audioRouteConfiguration.outputChannel, output);
                XCTAssertEqual(config.endsInputOnSilence, expected.inputChannel == TSAIAudioInputChannelNone);
                XCTAssertEqual(config.enableVoiceOutput, expected.outputChannel != TSAIAudioOutputChannelNone);
                XCTAssertEqual(config.audioRouteConfiguration.routeUnavailablePolicy, TSAIAudioRouteUnavailablePolicyFail);
                XCTAssertFalse(config.opensDeviceChatSession);
                XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:config.audioRouteConfiguration deviceConnected:YES]);
            }
            transitions += 1;
        }
    }
    XCTAssertEqual(transitions, 400u);
}

// 双耳入仓、重新取出均由 SDK 选择麦克风，旧手选不能阻塞手机录音，畅聊沿用原路由。
- (void)testAutomaticCaptureSurvivesDockAndReconnectWhileFlowKeepsFirmwareSCO {
    TSAIEarbudsMicrophoneStatus *status = [TSAIEarbudsMicrophoneStatus statusWithFeature:TSAIFeatureAIChat
        state:TSAIEarbudsMicrophoneStateVerified deviceName:@"测试耳机" portUID:@"verified" reason:nil];
    [self replacePreferenceMethod:@selector(earbudsMicrophoneStatus)
                            block:^TSAIEarbudsMicrophoneStatus *(id receiver) { return status; }];
    self.single.input = TSAIChatAudioInputOptionAuto;
    self.single.output = TSAIChatAudioOutputOptionPhone;
    self.continuous.input = TSAIChatAudioInputOptionAuto;
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:NO],
                          [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:YES]];
    TSAIChatConfig *docked = [self singleRoundWithVoice:YES];
    XCTAssertEqual(docked.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:docked.audioRouteConfiguration deviceConnected:YES]);
    XCTAssertEqual([self.continuous inputChannelWithHeadset:YES], TSAIAudioInputChannelSCO);
    self.single.input = TSAIChatAudioInputOptionSCO;
    TSAIAudioRouteConfiguration *selectedRoute = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(selectedRoute.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:selectedRoute deviceConnected:YES]);
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:YES]];
    TSAIAudioRouteConfiguration *reconnected = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(reconnected.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:reconnected deviceConnected:YES]);
    XCTAssertNotEqual(docked.audioRouteConfiguration, reconnected);
    XCTAssertEqual(docked.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
}

// 设备断开时拒绝改变指定播放通道，恢复后沿用同一份播放偏好。
- (void)testDisconnectedDeviceDoesNotChangeAutomaticInputOrExplicitPlayback {
    self.single.input = TSAIChatAudioInputOptionDevice;
    self.single.output = TSAIChatAudioOutputOptionDevice;
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                           output:TSAIAudioOutputChannelOpus available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:NO]];
    self.coordinator.deviceConnected = NO;
    TSAIAudioRouteConfiguration *disconnected = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(disconnected.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(disconnected.outputChannel, TSAIAudioOutputChannelOpus);
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:disconnected deviceConnected:NO]);
    self.coordinator.deviceConnected = YES;
    TSAIAudioRouteConfiguration *reconnected = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(reconnected.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(reconnected.outputChannel, TSAIAudioOutputChannelOpus);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:reconnected deviceConnected:YES]);
}

// 蓝牙通话麦与媒体输出分别失效：允许使用手机麦并保留耳机播放，绝不偷偷外放。
- (void)testBluetoothInputAndPlaybackCanFailAndRecoverIndependently {
    self.single.input = TSAIChatAudioInputOptionSCO;
    self.single.output = TSAIChatAudioOutputOptionA2DP;
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelSCO available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                           output:TSAIAudioOutputChannelA2DP available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelNone
                                           output:TSAIAudioOutputChannelA2DP available:YES]];
    NSArray *connected = self.capabilities;
    self.microphoneAvailable = NO;
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:NO],
                          connected[2], connected[3]];
    TSAIAudioRouteConfiguration *spoken = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(spoken.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(spoken.outputChannel, TSAIAudioOutputChannelA2DP);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:spoken deviceConnected:YES]);
    TSAIAudioRouteConfiguration *typed = [self singleRoundWithVoice:NO].audioRouteConfiguration;
    XCTAssertEqual(typed.inputChannel, TSAIAudioInputChannelNone);
    XCTAssertEqual(typed.outputChannel, TSAIAudioOutputChannelA2DP);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:typed deviceConnected:YES]);
    self.bluetoothAvailable = NO;
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:spoken deviceConnected:YES]);
    typed = [self singleRoundWithVoice:NO].audioRouteConfiguration;
    XCTAssertEqual(typed.outputChannel, TSAIAudioOutputChannelA2DP);
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:typed deviceConnected:YES]);
    self.bluetoothAvailable = YES;
    self.microphoneAvailable = YES;
    self.capabilities = connected;
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:spoken deviceConnected:YES]);
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:typed deviceConnected:YES]);
}

// 单独可用的输入和输出不能拼成 SDK 未声明、或已拒绝的组合。
- (void)testRequiresAnAvailableCompletePair {
    self.single.input = TSAIChatAudioInputOptionSCO;
    self.single.output = TSAIChatAudioOutputOptionPhone;
    TSAIAudioRouteConfiguration *route = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(route.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(route.outputChannel, TSAIAudioOutputChannelBuiltInSpeaker);
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:NO],
                          [self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelSCO available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelOpus
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:YES],
                          [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                           output:TSAIAudioOutputChannelNone available:YES]];
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelSCO
                                           output:TSAIAudioOutputChannelBuiltInSpeaker available:NO]];
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
}

// 上轮 HFP 尚未切回媒体播放时，只有基础采音和蓝牙均可用才交给 SDK 严格核验 A2DP。
- (void)testPhoneMicrophoneAfterHeadsetRoundDefersMediaPortCheckOnlyWhenUsable {
    self.single.input = TSAIChatAudioInputOptionPhone;
    self.single.output = TSAIChatAudioOutputOptionA2DP;
    TSAIAudioRouteCapability *pending = [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                                        output:TSAIAudioOutputChannelA2DP available:NO];
    NSArray *base = self.capabilities;
    self.capabilities = [base arrayByAddingObject:pending];
    TSAIAudioRouteConfiguration *route = [self singleRoundWithVoice:YES].audioRouteConfiguration;
    XCTAssertEqual(route.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(route.outputChannel, TSAIAudioOutputChannelA2DP);
    XCTAssertEqual(route.routeUnavailablePolicy, TSAIAudioRouteUnavailablePolicyFail);
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
    TSAIAudioRouteCapability *capture = [self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                                        output:TSAIAudioOutputChannelNone available:YES];
    self.capabilities = [base arrayByAddingObject:capture];
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
    self.capabilities = [self.capabilities arrayByAddingObject:pending];
    XCTAssertNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
    self.bluetoothAvailable = NO;
    XCTAssertNotNil([TSAIChatAudioPreference unavailableReasonForRoute:route deviceConnected:YES]);
}

// 单轮连续切换语音、文字和耳机，不得修改已发出的配置或畅聊的偏好。
- (void)testSwitchingBetweenVoiceTextAndContinuousKeepsIndependentConfigurations {
    self.continuous.input = TSAIChatAudioInputOptionDevice;
    self.continuous.output = TSAIChatAudioOutputOptionDevice;
    self.single.input = TSAIChatAudioInputOptionDevice;
    self.single.output = TSAIChatAudioOutputOptionPhone;
    TSAIChatConfig *voice = [self singleRoundWithVoice:YES];
    self.single.output = TSAIChatAudioOutputOptionNone;
    TSAIChatConfig *text = [self singleRoundWithVoice:NO];
    self.single.input = TSAIChatAudioInputOptionSCO;
    self.single.output = TSAIChatAudioOutputOptionA2DP;
    TSAIChatConfig *earbuds = [self singleRoundWithVoice:YES];
    TSAIChatConfig *flow = [self.coordinator sessionConfigForMode:TSAIChatConversationModeContinuous
                                                     voiceInput:YES endsInputOnSilence:YES];
    XCTAssertEqual(voice.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertFalse(voice.opensDeviceChatSession);
    XCTAssertEqual(voice.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelBuiltInSpeaker);
    XCTAssertEqual(text.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelNone);
    XCTAssertEqual(text.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelNone);
    XCTAssertFalse(text.enableVoiceOutput);
    XCTAssertEqual(earbuds.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(earbuds.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelA2DP);
    XCTAssertFalse(earbuds.opensDeviceChatSession);
    XCTAssertEqual(flow.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelOpus);
    XCTAssertEqual(flow.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelOpus);
    XCTAssertEqual(flow.audioRouteConfiguration.routeUnavailablePolicy, TSAIAudioRouteUnavailablePolicyUseAutomaticRoute);
    XCTAssertTrue(flow.opensDeviceChatSession);
    XCTAssertTrue(flow.endsInputOnSilence);
}

// 旧桥仍声明设备输入，即使设备暂时离线也不能交付自动拾音请求。切回新桥恢复原播放偏好。
- (void)testLegacyStagedBridgeKeepsExplicitInputsAcrossProviderChanges {
    NSArray *modern = self.capabilities;
    self.single.output = TSAIChatAudioOutputOptionDevice;
    self.capabilities = [modern arrayByAddingObject:
        [self capabilityForInput:TSAIAudioInputChannelOpus output:TSAIAudioOutputChannelOpus available:NO]];
    TSAIChatAudioPreference *legacy = [self preferenceForMode:TSAIChatConversationModeSingleRound];
    XCTAssertNotEqual(legacy, self.single);
    XCTAssertTrue(legacy.usesExplicitRoutes);
    XCTAssertFalse(legacy.usesAutomaticInput);
    XCTAssertEqualObjects([legacy orderedInputOptions],
        (@[@(TSAIChatAudioInputOptionAuto), @(TSAIChatAudioInputOptionSCO),
           @(TSAIChatAudioInputOptionDevice), @(TSAIChatAudioInputOptionPhone)]));
    legacy.input = TSAIChatAudioInputOptionPhone;
    legacy.output = TSAIChatAudioOutputOptionPhone;
    XCTAssertEqual([self singleRoundWithVoice:YES].audioRouteConfiguration.inputChannel, TSAIAudioInputChannelBuiltInMic);
    legacy.input = TSAIChatAudioInputOptionDevice;
    XCTAssertEqual([self singleRoundWithVoice:YES].audioRouteConfiguration.inputChannel, TSAIAudioInputChannelOpus);
    self.capabilities = modern;
    TSAIChatConfig *config = [self singleRoundWithVoice:YES];
    XCTAssertEqual(config.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertEqual(config.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelOpus);
    XCTAssertFalse(config.opensDeviceChatSession);
}

// 其他厂商仍使用原始面板与路由映射。
- (void)testLegacyProviderKeepsItsOwnChoicesAndAutomaticFallback {
    self.single.input = TSAIChatAudioInputOptionDevice;
    self.single.output = TSAIChatAudioOutputOptionDevice;
    NSArray *original = self.capabilities;
    self.capabilities = @[[self capabilityForInput:TSAIAudioInputChannelBuiltInMic
                                           output:TSAIAudioOutputChannelSystemDefault available:YES]];
    TSAIChatAudioPreference *legacy = [self preferenceForMode:TSAIChatConversationModeSingleRound];
    XCTAssertNotEqual(legacy, self.single);
    XCTAssertFalse([[legacy orderedInputOptions] containsObject:@(TSAIChatAudioInputOptionDevice)]);
    XCTAssertFalse([[legacy orderedOutputOptions] containsObject:@(TSAIChatAudioOutputOptionDevice)]);
    legacy.input = TSAIChatAudioInputOptionPhone;
    legacy.output = TSAIChatAudioOutputOptionA2DP;
    TSAIChatConfig *config = [self singleRoundWithVoice:YES];
    XCTAssertEqual(config.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelBuiltInMic);
    XCTAssertEqual(config.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelSystemDefault);
    XCTAssertEqual(config.audioRouteConfiguration.routeUnavailablePolicy, TSAIAudioRouteUnavailablePolicyUseAutomaticRoute);
    self.capabilities = original;
    TSAIChatConfig *restored = [self singleRoundWithVoice:YES];
    XCTAssertEqual(restored.audioRouteConfiguration.inputChannel, TSAIAudioInputChannelAutomatic);
    XCTAssertFalse(restored.opensDeviceChatSession);
    XCTAssertEqual(restored.audioRouteConfiguration.outputChannel, TSAIAudioOutputChannelOpus);
}

#pragma mark - 私有方法

// 用真实控制器的转场和 UI 刷新顺序，仅替换音频、鉴权和定位边界。
- (TSAIChatVC *)beginVoicePageWithRequests:(NSMutableArray<TSChatRouteResult> *)requests {
    [self replacePreferenceMethod:@selector(loadSingleRoundPreferenceWithRouting:completion:)
                            block:^(id receiver, id routing, TSChatRouteResult completion) {
        [requests addObject:[completion copy]];
    }];
    self.single.output = TSAIChatAudioOutputOptionPhone;
    TSAIChatVC *controller = [[TSAIChatVC alloc] init];
    [controller loadViewIfNeeded];
    [controller setValue:self.coordinator forKey:@"coordinator"];
    [controller setValue:nil forKey:@"intentCoordinator"];
    [controller beginAppearanceTransition:YES animated:YES];
    [self addTeardownBlock:^{
        [controller beginAppearanceTransition:NO animated:NO];
        [controller endAppearanceTransition];
    }];
    return controller;
}

// 复用页面现有的会话阶段通知入口。
- (void)updateAuthorization:(TSAIAuthorizationState)state controller:(TSAIChatVC *)controller {
    self.coordinator.authorizationState = state;
    NSNotification *change = [NSNotification notificationWithName:TSAIChatDeviceSessionDidChangeNotification
                                                            object:self.coordinator];
    [controller onSessionPhaseDidChange:change];
}

// 测试路由源只支持 AI 对话。
- (NSArray<TSAIAudioRouteCapability *> *)audioRouteCapabilitiesForFeature:(TSAIFeatureOptions)feature {
    XCTAssertFalse(NSThread.isMainThread);
    XCTAssertEqual(feature, TSAIFeatureAIChat);
    self.routeQueryCount += 1;
    return self.capabilities;
}

// 没有耳机状态同样要被缓存。
- (TSAIEarbudsMicrophoneStatus *)earbudsMicrophoneStatusForFeature:(TSAIFeatureOptions)feature {
    XCTAssertFalse(NSThread.isMainThread);
    XCTAssertEqual(feature, TSAIFeatureAIChat);
    return nil;
}

// 按实际枚举查找选项，不依赖显示顺序。
- (UIControl *)rowForOption:(NSInteger)option inRows:(NSArray<UIControl *> *)rows {
    for (UIControl *row in rows) {
        if (row.tag == option) { return row; }
    }
    return nil;
}

// 每轮由生产协调器生成不可串用的会话配置。
- (TSAIChatConfig *)singleRoundWithVoice:(BOOL)voice {
    return [self.coordinator sessionConfigForMode:TSAIChatConversationModeSingleRound
                                     voiceInput:voice endsInputOnSilence:NO];
}

// 只向独立键保存测试偏好，测试结束后立即清理。
- (TSAIChatAudioPreference *)preferenceForMode:(TSAIChatConversationMode)mode {
    TSAIChatAudioPreference *preference = [TSAIChatAudioPreference preferenceForConversationMode:mode];
    NSString *originalInputKey = preference.inputKey;
    NSString *originalOutputKey = preference.outputKey;
    TSAIChatAudioInputOption originalInput = preference.input;
    TSAIChatAudioOutputOption originalOutput = preference.output;
    NSString *inputKey = NSUUID.UUID.UUIDString;
    NSString *outputKey = NSUUID.UUID.UUIDString;
    preference.inputKey = inputKey;
    preference.outputKey = outputKey;
    [self addTeardownBlock:^{
        preference.input = originalInput;
        preference.output = originalOutput;
        preference.inputKey = originalInputKey;
        preference.outputKey = originalOutputKey;
        [NSUserDefaults.standardUserDefaults removeObjectForKey:inputKey];
        [NSUserDefaults.standardUserDefaults removeObjectForKey:outputKey];
    }];
    return preference;
}

// 测试替身只在当前用例生效，避免干扰授权与其它业务用例。
- (void)replacePreferenceMethod:(SEL)selector block:(id)block {
    Method method = class_getClassMethod(TSAIChatAudioPreference.class, selector);
    XCTAssertTrue(method != NULL, @"%@", NSStringFromSelector(selector));
    if (!method) { return; }
    IMP replacement = imp_implementationWithBlock(block);
    IMP original = method_setImplementation(method, replacement);
    [self addTeardownBlock:^{
        method_setImplementation(method, original);
        imp_removeBlock(replacement);
    }];
}

// 构造单条路由快照，不依赖硬件设备或当前音频会话。
- (TSAIAudioRouteCapability *)capabilityForInput:(TSAIAudioInputChannel)input
                                         output:(TSAIAudioOutputChannel)output
                                      available:(BOOL)available {
    return [TSAIAudioRouteCapability capabilityWithInputChannel:input outputChannel:output
        supportedFeatures:TSAIFeatureAIChat isAvailable:available supportsFullDuplex:NO
        echoCancellationMode:TSAIAudioEchoCancellationModeNone unavailableReason:available ? nil : @"硬件不可用"];
}

@end
