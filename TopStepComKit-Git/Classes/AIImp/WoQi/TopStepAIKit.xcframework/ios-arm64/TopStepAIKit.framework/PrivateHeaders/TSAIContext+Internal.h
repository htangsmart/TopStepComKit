//
//  TSAIContext+Internal.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import "TSAIContext.h"

#import "TSAIAssistantProvider.h"
#import "TSAIAudioRecordProvider.h"
#import "TSAIAudioRouteDefines.h"
#import "TSAIDeviceBridge.h"
#import "TSAIProvider.h"
#import "TSAIQuestionAnswerProvider.h"
#import "TSAISystemAudioDriver+Internal.h"

@class TSAISharedEarbudsSession;
@class TSAIStreamingInterpreterInput;
@class TSAIAudioRouteConfiguration;
@class TSAIAudioRouteCoordinator;
@class TSAIConversationTranslationCoordinator;
@class TSAIInterpretationCoordinator;
@class TSAISessionOrchestrator;
@class TSAIStartEligibility;
@class TSAIStartRequest;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Internal mutable state for Context lifecycle orchestration
 * @chinese Context 生命周期编排使用的内部可变状态
 */
@interface TSAIContext (Internal)

/**
 * @brief Internal route coordinator shared by audio feature adapters
 * @chinese 音频业务适配器共用的内部路由协调器
 */
@property (atomic, strong, readonly, nullable)
    TSAIAudioRouteCoordinator *audioRouteCoordinator;

/** @brief Check the current A2DP output against the device address on the audio queue.
 *  @chinese 在音频队列核对当前 A2DP 输出端口与设备地址。
 *  @param identifier EN: Bluetooth address. CN: 蓝牙地址。
 *  @param completion EN: Match result delivered on the main queue. CN: 主队列返回匹配结果。 */
- (void)tsai_verifyA2DPOutputForDeviceIdentifier:(NSString *)identifier completion:(void (^)(BOOL matches))completion;

/**
 * @brief Internal transaction kernel shared by device-coordinated adapters
 * @chinese 设备协同适配器共用的内部事务内核
 */
@property (atomic, strong, readonly, nullable)
    TSAISessionOrchestrator *sessionOrchestrator;

/**
 * @brief Configure and arm a device question-answer session
 * @chinese 配置并等待设备问答会话
 */
- (NSString *)tsai_startDeviceQuestionAnswerWithConfig:
        (TSAIQuestionAnswerConfig *)config
                                                 completion:
        (nullable TSAICompletionBlock)completion;

/** @brief Arm with a text observer @chinese 配置设备问答及文字观察回调 */
- (NSString *)tsai_startDeviceQuestionAnswerWithConfig:(TSAIQuestionAnswerConfig *)config
                                             onEvent:(nullable TSAIDeviceQuestionAnswerEventBlock)onEvent
                                          completion:(nullable TSAICompletionBlock)completion;

/** @brief Stop a configured device question-answer session @chinese 停止已配置的设备问答会话 */
- (void)tsai_stopDeviceQuestionAnswerWithTaskId:(NSString *)taskId;

/**
 * @brief Configure and arm a device voice-translation session
 * @chinese 配置并等待设备语音翻译会话
 */
- (NSString *)tsai_startDeviceVoiceTranslationWithConfig:
        (TSAIDeviceVoiceTranslationConfig *)config
                                                  completion:
        (nullable TSAICompletionBlock)completion;

/** @brief Stop a configured device voice-translation session @chinese 停止已配置的设备语音翻译会话 */
- (void)tsai_stopDeviceVoiceTranslationWithTaskId:(NSString *)taskId;

/**
 * @brief Return whether a coordinated voice-translation device session is reserved
 * @chinese 返回是否存在已预留的设备协同语音翻译会话
 * @return EN: YES while the matching single-round session is preparing or active. CN: 对应单轮会话处于准备中或活动中时返回 YES。
 */
- (BOOL)tsai_hasReservedVoiceTranslationDeviceSession;

/**
 * @brief Bind an interpreter task to the currently reserved voice-translation request
 * @chinese 将同传任务绑定到当前已预留的语音翻译请求
 * @param taskIdentifier EN: Interpreter task identifier. CN: 同传任务标识。
 * @param inputChannel EN: Effective input channel owned by the task. CN: 任务实际持有的输入通道。
 * @return EN: YES when the exact request owns the binding. CN: 精确请求成功取得绑定时返回 YES。
 */
- (BOOL)tsai_bindVoiceTranslationTaskIdentifier:(NSString *)taskIdentifier
                                    inputChannel:(TSAIAudioInputChannel)inputChannel;

/** @brief Bind an exact streaming device input before opening the microphone.
 * @chinese 开麦前独立绑定本轮连续输入。
 * @param taskIdentifier Provider identifier. 厂商任务号。
 * @param inputChannel Actual source. 真实输入。
 * @param stream Ordered input or nil for legacy tasks. 有序输入，旧任务传 nil。
 * @return Whether the binding succeeded. 绑定是否成功。 */
- (BOOL)tsai_bindVoiceTranslationTaskIdentifier:(NSString *)taskIdentifier
                                    inputChannel:(TSAIAudioInputChannel)inputChannel
                                          stream:(nullable TSAIStreamingInterpreterInput *)stream;

/**
 * @brief Remove a coordinated voice-translation binding for one task
 * @chinese 移除指定任务的设备协同语音翻译绑定
 * @param taskIdentifier EN: Interpreter task identifier. CN: 同传任务标识。
 */
- (void)tsai_unbindVoiceTranslationTaskIdentifier:(NSString *)taskIdentifier;

/** @brief Finish the original interpreter task input after the device microphone closes
 * @chinese 设备关麦后，按 Context 队列顺序结束原同传任务的输入
 * @param request EN: Original App request. CN: 原始 App 请求。
 * @return EN: Whether the original input was sealed after its queued PCM. CN: 原任务输入是否已在尾包交付后关闭。
 */
- (BOOL)tsai_finishAppInterpretationInputForRequest:(TSAIStartRequest *)request;

/**
 * @brief Internal conversation-translation coordinator owned by this Context
 * @chinese 当前 Context 持有的内部对话翻译编排器
 */
@property (atomic, strong, readonly, nullable)
    TSAIConversationTranslationCoordinator *conversationTranslationCoordinator;

/**
 * @brief Whether device text downlink is suppressed for coordinated interpreter tasks
 * @chinese 设备协同同传任务是否暂停向设备下发原文/译文文本
 *
 * @discussion
 * [EN]: Set by the conversation-translation coordinator for modes in which the
 *       charging case does not take part in display (portable mode).
 * [CN]: 由对话翻译编排器在充电仓不参与显示的模式（便携交流）下置为 YES。
 */
@property (atomic, assign) BOOL tsai_deviceVoiceTranslationTextDownlinkSuppressed;

/**
 * @brief Earbuds microphone session held by conversation translation for the whole conversation
 * @chinese 对话翻译整场持有的耳机麦克风会话
 *
 * @discussion
 * [EN]: Set by the conversation-translation coordinator when the user captures with the earbuds;
 *       coordinated interpreter rounds capture and play through it instead of bringing HFP up per round.
 * [CN]: 用户用耳机收音时由对话翻译编排器设置；设备协同的同传轮次经它采集与播放，不再每轮拉起 HFP。
 */
@property (atomic, strong, nullable) TSAISharedEarbudsSession *tsai_conversationEarbudsSession;

/**
 * @brief Internal session-level interpretation coordinator
 * @chinese 内部会话级同传编排器
 */
@property (atomic, strong, readonly, nullable)
    TSAIInterpretationCoordinator *interpretationCoordinator;

/**
 * @brief Whether device (Opus) TTS output streams as it arrives instead of after completion
 * @chinese 设备（Opus）TTS 输出是否边收边播，而非会话结束后再播
 *
 * @discussion
 * [EN]: Set by the interpretation session for continuous interpretation;
 *       device-initiated single-round translation keeps the suspended default.
 * [CN]: 由同传会话为连续同传设置；设备发起的单轮翻译保持默认的挂起行为。
 */
@property (atomic, assign) BOOL tsai_deviceVoiceTranslationOutputStreamingEnabled;

/**
 * @brief Install an SDK-internal override for one device session use case
 * @chinese 为一个设备会话用例安装 SDK 内部的处理器覆盖层
 *
 * @discussion
 * [EN]: The override shadows the App/base registration until popped; requests
 *       already bound to the base registration keep it. Only one override per
 *       use case is kept; pushing again replaces it.
 * [CN]: 覆盖层在弹出前遮蔽 App/基础注册；已绑定基础注册的请求不受影响。
 *       每个用例只保留一个覆盖层，再次安装即替换。
 *
 * @param useCase EN: Generic device session use case. CN: 通用设备会话用例。
 * @param prepareHandler EN: Local preparation handler. CN: 本地准备处理器。
 * @param activationHandler EN: Activation handler. CN: 激活处理器。
 * @param inputCompletionHandler EN: Natural input completion handler. CN: 输入自然完成处理器。
 * @param terminationHandler EN: Idempotent termination handler. CN: 幂等终止处理器。
 * @param requiresBusinessCompletion EN: Whether the override retains the business lease. CN: 覆盖层是否保留业务租约。
 */
- (void)tsai_pushDeviceAISessionHandlerOverrideForUseCase:(TSAIUseCase)useCase
                                           prepareHandler:(TSAIDeviceAISessionPrepareHandler)prepareHandler
                                        activationHandler:(TSAIDeviceAISessionActivationHandler)activationHandler
                                   inputCompletionHandler:(TSAIDeviceAISessionInputCompletionHandler)inputCompletionHandler
                                       terminationHandler:(TSAIDeviceAISessionTerminationHandler)terminationHandler
                               requiresBusinessCompletion:(BOOL)requiresBusinessCompletion;

/**
 * @brief Remove the SDK-internal override for one device session use case
 * @chinese 移除一个设备会话用例的 SDK 内部处理器覆盖层
 * @param useCase EN: Generic device session use case. CN: 通用设备会话用例。
 */
- (void)tsai_popDeviceAISessionHandlerOverrideForUseCase:(TSAIUseCase)useCase;

/**
 * @brief Whether an SDK-internal override is installed for one device session use case
 * @chinese 一个设备会话用例当前是否安装了 SDK 内部覆盖层
 * @param useCase EN: Generic device session use case. CN: 通用设备会话用例。
 * @return EN: YES while an override is installed. CN: 覆盖层安装期间返回 YES。
 */
- (BOOL)tsai_hasDeviceAISessionHandlerOverrideForUseCase:(TSAIUseCase)useCase;

/**
 * @brief Enter the device conversation-translation product mode, preferring the language-aware bridge method
 * @chinese 进入设备对话翻译产品模式，优先使用携带语言的 Bridge 方法
 * @param mode EN: Product mode. CN: 产品模式。
 * @param selfLanguage EN: Local user language. CN: 本机用户语言。
 * @param peerLanguage EN: Peer language. CN: 对方语言。
 * @param completion EN: Device command result on the main thread. CN: 主线程回调设备命令结果。
 */
- (void)tsai_startDeviceConversationTranslationWithMode:(TSAIConversationTranslationMode)mode
                                           selfLanguage:(TSAILanguage)selfLanguage
                                           peerLanguage:(TSAILanguage)peerLanguage
                                             completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Activation token accepted by this Context
 * @chinese 当前 Context 接受的激活标识
 */
@property (nonatomic, copy, readonly, nullable) NSString *activationToken;

/**
 * @brief Root Provider bound to this Context
 * @chinese 绑定到当前 Context 的根 Provider
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIProvider> provider;

/**
 * @brief DeviceBridge bound to this Context
 * @chinese 绑定到当前 Context 的 DeviceBridge
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIDeviceBridge> deviceBridge;

/**
 * @brief Device voice-translation bridge used by the internal coordinator
 * @chinese 内部编排器使用的设备语音翻译 Bridge
 */
@property (nonatomic, strong, readonly, nullable)
    id<TSAIDeviceVoiceTranslationBridge> deviceVoiceTranslationBridge;

/**
 * @brief Device question-answer bridge used by the internal coordinator
 * @chinese 内部编排器使用的设备 AI 问答 Bridge
 */
@property (nonatomic, strong, readonly, nullable)
    id<TSAIDeviceQuestionAnswerBridge> deviceQuestionAnswerBridge;

/**
 * @brief Assistant Provider used by internal device events
 * @chinese 内部设备事件使用的 AI 助手 Provider
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIAssistantProvider> assistantProvider;

/**
 * @brief Question-answer Provider used by the internal device coordinator
 * @chinese 内部设备编排器使用的 AI 问答 Provider
 */
@property (nonatomic, strong, readonly, nullable)
    id<TSAIQuestionAnswerProvider> questionAnswerProvider;

/**
 * @brief Audio recording Provider used by internal device events
 * @chinese 内部设备事件使用的 AI 录音 Provider
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIAudioRecordProvider> audioRecordProvider;

/**
 * @brief Prepare the internal dependencies for one activation
 * @chinese 为一次激活准备内部依赖
 *
 * @param activationToken
 * EN: Unique token for this activation
 * CN: 本次激活的唯一标识
 *
 * @param provider
 * EN: Root Provider created for this Context
 * CN: 为当前 Context 创建的根 Provider
 *
 * @param deviceBridge
 * EN: DeviceBridge created for this Context
 * CN: 为当前 Context 创建的 DeviceBridge
 */
- (void)tsai_prepareWithActivationToken:(NSString *)activationToken
                               provider:(id<TSAIProvider>)provider
                           deviceBridge:(id<TSAIDeviceBridge>)deviceBridge;

/**
 * @brief Start routing connection and authentication events to the initialized Provider
 * @chinese 开始向已初始化的 Provider 转发连接与鉴权事件
 */
- (void)tsai_activateProviderEventRouting;

/**
 * @brief Invalidate the current activation token
 * @chinese 使当前激活标识立即失效
 */
- (void)tsai_invalidateActivation;

/**
 * @brief Clear lifecycle dependencies while retaining public adapters
 * @chinese 清空生命周期依赖并保留公开适配器
 */
- (void)tsai_clearBindings;

/**
 * @brief Return whether this Context currently accepts public operations
 * @chinese 返回当前 Context 是否接受公开能力调用
 *
 * @return
 * EN: YES only while the activation token is valid and state is Active
 * CN: 仅激活标识有效且状态为 Active 时返回 YES
 */
- (BOOL)tsai_isActive;

/**
 * @brief Return the root Provider only while this Context is active
 * @chinese 仅在当前 Context 激活时返回根 Provider
 *
 * @return
 * EN: Active root Provider, or nil when inactive or unavailable
 * CN: 激活中的根 Provider；未激活或不可用时返回 nil
 */
- (nullable id<TSAIProvider>)tsai_activeProvider;

/**
 * @brief Return the DeviceBridge only while this Context is active
 * @chinese 仅在当前 Context 激活时返回 DeviceBridge
 *
 * @return
 * EN: Active DeviceBridge, or nil when inactive
 * CN: 激活中的 DeviceBridge；未激活时返回 nil
 */
- (nullable id<TSAIDeviceBridge>)tsai_activeDeviceBridge;

/**
 * @brief Audio driver for one session, chosen by its effective route
 * @chinese 按实际路由为一次会话选择音频驱动
 *
 * @discussion
 * EN: An App-started session with SCO input gets a new earbuds driver (asynchronous start only);
 *     every other session gets the Provider system driver. Device-started SCO sessions keep the
 *     Provider driver until the SCO-firmware phase. Resolve once when the session starts.
 *     Callers passing an SCO input must use the asynchronous start (and preflight); the earbuds
 *     driver rejects the synchronous start with NotSupported.
 * CN: App 发起且输入为 SCO 的会话得到新的耳机驱动（只支持异步启动）；其他会话返回 Provider 的系统驱动。
 *     设备发起的 SCO 会话在 SCO 固件一期之前仍用 Provider 驱动。在会话开始时解析一次。
 *     传入 SCO 输入的调用方必须走异步启动（及预检）；耳机驱动的同步启动会以 NotSupported 拒绝。
 *     目前只有同传 Adapter 调用；对话、录音、语音识别在各自接入期改为异步后再调用。
 *
 * @param route
 * EN: Effective route of the session, as returned by the route coordinator
 * CN: 会话的实际路由（路由协调器返回的路由）
 *
 * @param owner
 * EN: Who started the session
 * CN: 会话发起方
 *
 * @param featureName
 * EN: Feature name for logs and the audio session arbiter
 * CN: 功能名（日志与音频会话仲裁用）
 *
 * @return
 * EN: The driver, or nil when the Provider has no system driver
 * CN: 驱动；Provider 没有系统驱动时为 nil
 */
- (nullable id<TSAISystemAudioDriver>)tsai_audioDriverForEffectiveRoute:(TSAIAudioRouteConfiguration *)route
                                                                  owner:(TSAIAudioDriverOwner)owner
                                                            featureName:(NSString *)featureName;

/**
 * @brief Update whether the App has registered a device-origin start handler for a non-generic use case
 * @chinese 更新 App 是否已为非通用用例（对话、录音）注册设备发起处理器
 *
 * @discussion
 * [EN]: Generic device session use cases (voice translation, question-answer,
 *       watch face, ride hailing) are ignored: their availability is derived
 *       from the session handler route registry.
 * [CN]: 通用设备会话用例（语音翻译、问答、表盘、打车）忽略此调用，其可用性由处理器路由注册表派生。
 *
 * @param available EN: Whether the handler is available. CN: 处理器是否可用。
 * @param useCase EN: Device-origin use case. CN: 设备发起的业务用例。
 */
- (void)tsai_setDeviceStartHandlerAvailable:(BOOL)available
                                  forUseCase:(TSAIUseCase)useCase;

/**
 * @brief Register the session handler route of one generic device session use case for its owner
 * @chinese 以指定所有者注册一个通用设备会话用例的处理器路由
 *
 * @discussion
 * [EN]: Shared implementation behind the public App API and the bridge-facing
 *       `TSAIContext+DeviceBusiness` API. The owner must match
 *       `TSAIDeviceSessionRouteOwnerForUseCase(useCase)`; a mismatch is rejected
 *       and nothing changes. Registering again for the same use case replaces
 *       the existing route of that owner.
 * [CN]: 公开 App API 与桥接专用 `TSAIContext+DeviceBusiness` API 共用的实现。
 *       owner 必须与 `TSAIDeviceSessionRouteOwnerForUseCase(useCase)` 一致，不一致即拒绝且
 *       不改动任何状态。同一用例再次注册会替换该所有者的现有路由。
 *
 * @param useCase EN: Generic device session use case. CN: 通用设备会话用例。
 * @param owner EN: Caller's claimed owner. CN: 调用方声明的所有者。
 * @param prepareHandler EN: Local preparation handler; required. CN: 本地准备处理器；必填。
 * @param activationHandler EN: Activation handler; required. CN: 激活处理器；必填。
 * @param inputCompletionHandler EN: Natural input completion handler; required. CN: 输入自然完成处理器；必填。
 * @param terminationHandler EN: Idempotent termination handler; required. CN: 幂等终止处理器；必填。
 * @param voiceDataHandler EN: Voice-data consumer; optional. CN: 语音数据消费者；可选。
 * @param requiresBusinessCompletion EN: Whether the business reservation is retained after input completes. CN: 输入完成后是否保留业务占位。
 * @return EN: YES when registered. CN: 已注册返回 YES。
 */
- (BOOL)tsai_registerDeviceSessionHandlerForUseCase:(TSAIUseCase)useCase
                                               owner:(TSAIDeviceSessionRouteOwner)owner
                                      prepareHandler:(nullable TSAIDeviceAISessionPrepareHandler)prepareHandler
                                   activationHandler:(nullable TSAIDeviceAISessionActivationHandler)activationHandler
                              inputCompletionHandler:(nullable TSAIDeviceAISessionInputCompletionHandler)inputCompletionHandler
                                  terminationHandler:(nullable TSAIDeviceAISessionTerminationHandler)terminationHandler
                                    voiceDataHandler:(nullable TSAIDeviceAISessionVoiceDataHandler)voiceDataHandler
                          requiresBusinessCompletion:(BOOL)requiresBusinessCompletion;

/**
 * @brief Unregister the session handler route of one generic device session use case for its owner
 * @chinese 以指定所有者注销一个通用设备会话用例的处理器路由
 *
 * @discussion
 * [EN]: Removes the route only when the stored route belongs to `owner`; a
 *       route owned by someone else, or an active SDK override, is untouched.
 * [CN]: 仅当现有路由属于 `owner` 时移除；他人所有的路由与活动中的 SDK 覆盖层不受影响。
 *
 * @param useCase EN: Generic device session use case. CN: 通用设备会话用例。
 * @param owner EN: Caller's claimed owner. CN: 调用方声明的所有者。
 */
- (void)tsai_unregisterDeviceSessionHandlerForUseCase:(TSAIUseCase)useCase
                                                owner:(TSAIDeviceSessionRouteOwner)owner;

/**
 * @brief Evaluate start eligibility, optionally assuming the SDK session will provide the route
 * @chinese 校验启动资格，可假定 SDK 会话将提供路由
 *
 * @discussion
 * [EN]: Same checks as `startEligibilityForRequest:`. With `assumingSDKRoute`
 *       set, an App-initiated request on an SDK-owned use case passes the route
 *       check even though no override is installed yet; SDK session
 *       coordinators use this before `start`, because they install their
 *       override only when the session actually starts.
 * [CN]: 与 `startEligibilityForRequest:` 相同的检查。`assumingSDKRoute` 为 YES 时，
 *       SDK 自有用例的 App 发起请求即使尚未安装覆盖层也通过路由检查；SDK 会话协调器在
 *       `start` 之前用它，因为覆盖层只在会话真正开始时安装。
 *
 * @param request EN: Start request. CN: 启动请求。
 * @param assumingSDKRoute EN: Whether the caller will provide the SDK route itself. CN: 调用方是否将自行提供 SDK 路由。
 * @return EN: Supported, or the error the start would fail with. CN: 支持，或启动将失败的错误。
 */
- (TSAIStartEligibility *)tsai_startEligibilityForRequest:(TSAIStartRequest *)request
                                         assumingSDKRoute:(BOOL)assumingSDKRoute;

/**
 * @brief Update lifecycle state
 * @chinese 更新生命周期状态
 *
 * @param state
 * EN: New lifecycle state
 * CN: 新的生命周期状态
 */
- (void)tsai_updateState:(TSAIContextState)state;

/**
 * @brief Update authorization state
 * @chinese 更新鉴权状态
 *
 * @param authorizationState
 * EN: New authorization state
 * CN: 新的鉴权状态
 */
- (void)tsai_updateAuthorizationState:(TSAIAuthorizationState)authorizationState;

/**
 * @brief Bind public-facing capability adapters to this Context
 * @chinese 绑定当前 Context 对外能力适配器
 *
 * @param assistant
 * EN: Assistant capability adapter
 * CN: AI 助手能力适配器
 *
 * @param questionAnswer
 * EN: Question-answer capability adapter
 * CN: AI 问答能力适配器
 *
 * @param translate
 * EN: Translation capability adapter
 * CN: 翻译能力适配器
 *
 * @param speech
 * EN: Speech capability adapter
 * CN: 语音能力适配器
 *
 * @param interpreter
 * EN: Interpreter capability adapter
 * CN: 同传能力适配器
 *
 * @param audioRecord
 * EN: Audio recording capability adapter
 * CN: 录音能力适配器
 *
 * @param imageGeneration
 * EN: Image generation capability adapter
 * CN: 图片生成能力适配器
 */
- (void)tsai_bindAssistant:(nullable id<TSAIAssistantInterface>)assistant
            questionAnswer:(nullable id<TSAIQuestionAnswerInterface>)questionAnswer
                 translate:(nullable id<TSAITranslateInterface>)translate
                    speech:(nullable id<TSAISpeechInterface>)speech
               interpreter:(nullable id<TSAIInterpreterInterface>)interpreter
               audioRecord:(nullable id<TSAudioRecordInterface>)audioRecord
           imageGeneration:(nullable id<TSAIImageGenerationInterface>)imageGeneration;

@end

NS_ASSUME_NONNULL_END
