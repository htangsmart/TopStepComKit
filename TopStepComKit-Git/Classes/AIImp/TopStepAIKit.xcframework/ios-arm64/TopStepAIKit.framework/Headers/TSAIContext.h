//
//  TSAIContext.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>
#import <CoreLocation/CoreLocation.h>

#import "TSAICapabilityInterface.h"
#import "TSAIContextConfiguration.h"
#import "TSAIContextDefines.h"
#import "TSAIConversationTranslationInterface.h"
#import "TSAIInterpretationInterface.h"
#import "TSAIDeviceAISessionInterface.h"
#import "TSAIFeatureInterface.h"
#import "TSAIAssistantInterface.h"
#import "TSAIInterpreterInterface.h"
#import "TSAIImageGenerationInterface.h"
#import "TSAIQuestionAnswerInterface.h"
#import "TSAIAudioRoutingInterface.h"
#import "TSAISpeechInterface.h"
#import "TSAITTSConfig.h"
#import "TSAITranslateInterface.h"
#import "TSAudioRecordInterface.h"
#import "TSAIVoiceTranslationInterface.h"
#import "TSAIHistoryInterface.h"
#import "TSAIMeetingMinutesInterface.h"
#import "TSAICloudHistoryInterface.h"
#import "TSAIMeetingCreationInterface.h"
#import "TSAIRecordProcessingInterface.h"
#import "TSAINativeSpeechPlaybackInterface.h"
#import "TSAIMultimodalInterface.h"
#import "TSAIDeviceIdentitySnapshot.h"
#import "TSAIDeviceCommandResult.h"
#import "TSAITaskContract.h"

@class TSAIChatContent;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Runtime scope for one platform and one AI provider
 * @chinese 一个平台与一个 AI Provider 对应的运行时作用域
 * @discussion EN: Observe question-answer and translation audio through the original media operation.
 *             CN: 按原媒体操作订阅问答及翻译输出，撤订不能代替播放完成确认。
 */
@interface TSAIContext : NSObject <TSAIFeatureInterface,
TSAICapabilityInterface,
TSAIActivatedService,
TSAIRequestCoordinating,
TSAIMediaTransactionService,
TSAIDeviceAISessionInterface>

/**
 * @brief Unique identifier of this Context instance
 * @chinese 当前 Context 实例的唯一标识
 */
@property (nonatomic, copy, readonly) NSString *contextIdentifier;

/** @brief Account or guest generation fixed at activation. @chinese 激活时绑定的账号或游客代次。 */
@property (nonatomic, copy, readonly) NSUUID *accountEpoch;

/** @brief Selected provider generation fixed at activation. @chinese 激活时绑定的服务代次。 */
@property (nonatomic, copy, readonly) NSUUID *providerEpoch;

/**
 * @brief Reserve a media operation on the current service without starting capture.
 * @chinese 为当前服务预登记原媒体操作，不开麦。进入异步选声、授权或提交前调用。
 * @param deadline Absolute monotonic deadline in seconds / 单调时钟的绝对截止秒
 * @return Original operation, or nil if unavailable, frozen or expired / 原操作，不可用、已冻结或到期时返回空
 */
- (nullable id<TSAITransaction>)prepareMediaOperationWithDeadline:(NSTimeInterval)deadline
    NS_SWIFT_NAME(prepareMediaOperation(deadline:));

/**
 * @brief Submit translated text after observing the original operation's media output.
 * @chinese 先订阅原操作的媒体输出，再提交译文进行语音合成。
 * @param text Translated text / 待合成的译文
 * @param configuration Speech settings for this operation / 本次操作使用的语音配置
 * @param operation Original operation from this Context / 当前上下文签发的原媒体操作
 * @param completion One submission result, independent of playback release / 单次提交结果，播放释放另行确认
 */
- (void)synthesizeTranslation:(NSString *)text
                configuration:(TSAITTSConfig *)configuration
                    operation:(id<TSAITransaction>)operation
                   completion:(TSDeviceAICompletionBlock)completion
    NS_SWIFT_NAME(synthesizeTranslation(_:configuration:operation:completion:));

/**
 * @brief Record the terminal cause of the original media operation.
 * @chinese 登记原媒体操作的终因，保留首次终因，播放与物理释放另行确认。
 * @param operation Operation issued by this Context / 当前上下文签发的原媒体操作
 * @param source Terminal cause / 终止来源
 * @param error Original failure, if any / 原始错误，正常结束时为空
 */
- (void)finishMediaOperation:(id<TSAITransaction>)operation
                      source:(TSAITerminalSource)source
                       error:(nullable NSError *)error
    NS_SWIFT_NAME(finishMediaOperation(_:source:error:));

/**
 * @brief Platform identifier configured for this Context
 * @chinese 当前 Context 配置的平台标识
 */
@property (nonatomic, copy, readonly) NSString *platformIdentifier;

/**
 * @brief Verified physical identity when exposed by the active device bridge
 * @chinese 活动设备桥提供的已校验物理身份
 * @discussion EN: Nil when unavailable or disconnected; no product type is inferred.
 *             CN: 不可用或断连时为 nil，不推断产品类型。
 */
@property (nonatomic, copy, readonly, nullable) TSAIDeviceIdentitySnapshot *deviceIdentity;

/**
 * @brief Current Context lifecycle state
 * @chinese 当前 Context 生命周期状态
 */
@property (atomic, assign, readonly) TSAIContextState state;

/**
 * @brief Current provider authorization state
 * @chinese 当前 Provider 鉴权状态
 */
@property (atomic, assign, readonly) TSAIAuthorizationState authorizationState;

/**
 * @brief Observe the current authorization snapshot and subsequent revisions atomically.
 * @chinese 按所有者原子订阅鉴权快照与后续变更，回调包含原尝试号和源端版本。
 * @param ownerID Subscription owner / 订阅所有者
 * @param handler State, authorization attempt and revision / 状态、鉴权尝试号和版本号
 * @return Installed subscription, or nil on rejection / 已安装的订阅，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeAuthorizationForOwner:(NSUUID *)ownerID
    handler:(void (^)(TSAIAuthorizationState state, NSUInteger attempt, NSUInteger revision))handler
    NS_SWIFT_NAME(observeAuthorization(forOwner:handler:));

/**
 * @brief Publish handler readiness after event and detail registration completes.
 * @chinese 完成事件与详情注册后更新接收能力。连接和授权仍由原 Context 复核。
 * @param ready Whether the original handlers can accept events / 原处理器能否接收事件
 */
- (void)setDeviceHandlersReady:(BOOL)ready NS_SWIFT_NAME(setDeviceHandlersReady(_:));

/**
 * @brief Stop admitting new device requests while preserving existing drain operations.
 * @chinese 冻结本上下文的新设备请求，保留原任务清退所需的受限操作。
 */
- (void)freezeDeviceAdmissions NS_SWIFT_NAME(freezeDeviceAdmissions());

/**
 * @brief Fetch the languages supported for a business scenario using the active context.
 * @chinese 查询当前已激活的 Context 在指定业务场景下支持的语言，服务由 SDK 内部选择。
 *
 * @param scenario
 * EN: Business scenario to query.
 * CN: 要查询的业务场景。
 *
 * @param completion
 * EN: Called once asynchronously on the main queue. An empty array indicates a successful query with no entries.
 * CN: 在主队列异步回调一次。空数组表示查询成功，但没有可选语言。
 *
 * @discussion
 * EN: TSAIErrorCodeNotSupported means the service does not offer a language list for this scenario. TSAIErrorCodeContextInactive means the context was inactive or its activation changed before delivery.
 * CN: TSAIErrorCodeNotSupported 表示当前服务不提供该场景的语言列表。Context 未激活或在结果返回前失效时，返回 TSAIErrorCodeContextInactive。
 * EN: Services requiring a connected, authenticated device return TSAIErrorCodeAuthorizationRequired if unavailable. A change of authorization during the query cancels the result.
 * CN: 依赖设备鉴权的服务在设备未连接或未鉴权时返回 TSAIErrorCodeAuthorizationRequired。查询期间鉴权变化会取消原结果。
 */
- (void)fetchSupportedLanguagesForScenario:(TSAILanguageScenario)scenario
                               completion:(TSAILanguageCompletion)completion
    NS_SWIFT_NAME(fetchSupportedLanguages(for:completion:));

/**
 * @brief Fetch voices for a business scenario and output language.
 * @chinese 查询指定业务场景和输出语言下可用的音色。
 *
 * @param scenario
 * EN: Business scenario to query.
 * CN: 要查询的业务场景。
 *
 * @param language
 * EN: Output language code, such as zh-CN. For translation, use the target language.
 * CN: 输出语言码，例如 zh-CN。翻译场景传入目标语言码。
 *
 * @param completion
 * EN: Called once asynchronously on the main queue with the voice list or a query error.
 * CN: 在主队列异步回调一次，返回音色列表或查询错误。
 *
 * @discussion
 * EN: TSAIErrorCodeNotSupported means no voice list is available for this scenario or language. Use each speakerId only with the playback engine specified by source.
 * CN: TSAIErrorCodeNotSupported 表示当前场景或语言不提供音色列表。每个 speakerId 仅适用于其 source 指定的播放引擎。
 */
- (void)fetchSupportedVoicesForScenario:(TSAILanguageScenario)scenario
                               language:(NSString *)language
                             completion:(TSAIVoiceCompletion)completion
    NS_SWIFT_NAME(fetchSupportedVoices(for:language:completion:));

/**
 * @brief Assistant capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 助手能力
 */
@property (atomic, strong, readonly, nullable) id<TSAIAssistantInterface> assistant;

/**
 * @brief Question-answer capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 问答能力
 */
@property (atomic, strong, readonly, nullable) id<TSAIQuestionAnswerInterface> questionAnswer;

/**
 * @brief Translation capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 翻译能力
 */
@property (atomic, strong, readonly, nullable) id<TSAITranslateInterface> translate;

/**
 * @brief Speech capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 语音能力
 */
@property (atomic, strong, readonly, nullable) id<TSAISpeechInterface> speech;

/**
 * @brief Interpretation capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 同声传译能力
 */
@property (atomic, strong, readonly, nullable) id<TSAIInterpreterInterface> interpreter;

/**
 * @brief Two-party conversation translation bound to this Context
 * @chinese 绑定到当前 Context 的双人对话翻译能力
 *
 * @discussion
 * [EN]: Available only when the interpreter capability and a device session
 *       bridge are both bound; nil otherwise.
 * [CN]: 仅当同传能力与设备会话 Bridge 均已绑定时可用，否则为 nil。
 */
@property (atomic, strong, readonly, nullable)
id<TSAIConversationTranslationInterface> conversationTranslation;

/**
 * @brief Session-level simultaneous interpretation bound to this Context
 * @chinese 绑定到当前 Context 的会话级同声传译能力
 *
 * @discussion
 * [EN]: Preferred over the task-level `interpreter` for App-driven
 *       interpretation. Available whenever the interpreter capability is
 *       bound; charging-case pickup additionally needs the device session
 *       bridge, which `availablePickups` reflects.
 * [CN]: App 发起同传时优先使用本能力而非 task 级 `interpreter`。同传能力绑定后即可用；
 *       充电仓拾音还需要设备会话 Bridge，`availablePickups` 会反映这一点。
 */
@property (atomic, strong, readonly, nullable) id<TSAIInterpretationInterface> interpretation;

/**
 * @brief Audio recording capability bound to this Context
 * @chinese 绑定到当前 Context 的 AI 录音能力
 */
@property (atomic, strong, readonly, nullable) id<TSAudioRecordInterface> audioRecord;

/**
 * @brief Image generation capability bound to this Context
 * @chinese 绑定到当前 Context 的图片生成能力
 */
@property (atomic, strong, readonly, nullable) id<TSAIImageGenerationInterface> imageGeneration;

/**
 * @brief Read-only audio-route discovery for this Context
 * @chinese 当前 Context 的只读音频路由发现接口
 */
@property (atomic, strong, readonly, nullable) id<TSAIAudioRoutingInterface> audioRouting;

/**
 * @brief Phone-microphone two-language translation
 * @chinese 手机麦克风双语翻译
 * @discussion
 * [EN]: Independent from device conversation translation.
 * [CN]: 独立于设备多端点对话翻译。
 * @note
 * [EN]: Nil when the selected Provider does not implement this capability.
 * [CN]: 所选 Provider 未实现时为 nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAIVoiceTranslationInterface> voiceTranslation;
/**
 * @brief Historical records and external file playback
 * @chinese 历史记录与外部文件回放
 * @discussion
 * [EN]: Query scope explicitly distinguishes observed records from all local history.
 * [CN]: 查询范围明确区分已观察的记录和全部本地历史。
 * @note
 * [EN]: Changing device or account does not implicitly delete records.
 * [CN]: 切换设备或账号不会隐式删除记录。
 */
@property (atomic, strong, readonly, nullable) id<TSAIHistoryInterface> history;
/**
 * @brief Meeting audio upload and summary generation
 * @chinese 会议音频上传与纪要生成
 * @discussion
 * [EN]: Uses completed local audio files, not a recording interface.
 * [CN]: 使用已经完成的本地音频文件，不提供录音接口。
 * @note
 * [EN]: Nil when the Provider does not implement it.
 * [CN]: Provider 未实现时为 nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAIMeetingMinutesInterface> meetingMinutes;

/**
 * @brief Structured cloud history bound to this Context
 * @chinese 绑定到当前Context的结构化云历史
 * @discussion
 * [EN]: Separate from local history and local audio files.
 * [CN]: 与本地历史和本地音频文件分开。
 * @note
 * [EN]: Nil when the selected product does not install it.
 * [CN]: 所选产品未安装时为nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAICloudHistoryInterface> cloudHistory;

/**
 * @brief Meeting creation bound to this Context
 * @chinese 绑定到当前Context的会议创建
 * @discussion
 * [EN]: A created identifier is not a completed summary.
 * [CN]: 创建标识不表示摘要已经完成。
 * @note
 * [EN]: Nil when the selected product does not install it.
 * [CN]: 所选产品未安装时为nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAIMeetingCreationInterface> meetingCreation;

/**
 * @brief Structured summaries and mind maps for recordings. Nil when unavailable.
 * @chinese 生成录音结构化摘要和思维导图。按当前能力传入转写原文或音频，未提供该服务时为空。
 */
@property (atomic, strong, readonly, nullable) id<TSAIRecordProcessingInterface> recordProcessing;

/**
 * @brief Recording post-processing capabilities of the current activation. Never nil.
 * @chinese 当前激活周期的录音后处理能力（文件转写、摘要模板、思维导图），始终非空。
 * @discussion
 * [EN]: Each flag uses the same checks as starting that request, so a supported flag can be started.
 *       Read it after activation and authorization, and read it again when needed instead of caching.
 * [CN]: 每一项与发起对应请求使用同一套准入判断，显示支持即可发起。
 *       请在激活并授权完成后读取；需要时重新读取，不要缓存。
 */
@property (nonatomic, strong, readonly) TSAIRecordProcessingCapabilities *recordProcessingCapabilities;

/**
 * @brief Provider-owned speech playback bound to this Context
 * @chinese 绑定到当前Context的Provider原生播报
 * @discussion
 * [EN]: Does not promise PCM data, chunks or a synthesized file.
 * [CN]: 不承诺PCM数据、分片或合成文件。
 * @note
 * [EN]: Nil when native playback is not installed.
 * [CN]: 未安装原生播报时为nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAINativeSpeechPlaybackInterface> nativeSpeechPlayback;

/**
 * @brief Explicit multimodal messages bound to this Context
 * @chinese 绑定到当前Context的显式多模态消息
 * @discussion
 * [EN]: Supports message understanding, never image generation.
 * [CN]: 提供消息理解，不表示图片生成。
 * @note
 * [EN]: Nil when this product does not install the capability.
 * [CN]: 产品未安装该能力时为nil。
 */
@property (atomic, strong, readonly, nullable) id<TSAIMultimodalInterface> multimodal;

/**
 * @brief Observe actual device command execution results
 * @chinese 观察设备指令的真实执行结果
 * @param handler
 * EN: Main-thread result callback; nil removes the observer. Cloud text is not an execution result.
 * CN: 主线程结果回调，nil 移除观察；云端回复文本不作为执行结果。
 */
- (void)registerDeviceCommandResultHandler:(nullable void (^)(TSAIDeviceCommandResult *result))handler;

/** @brief Whether the current activation installs a host-claiming source, even before chat begins.
 *  @chinese 当前激活是否安装支持宿主领取的来源，可在对话开始前查询。 */
@property (nonatomic, readonly) BOOL supportsClaimedDeviceCommands;

/** @brief Bind a command to a provider-verified recognition and the current device activation.
 *  @chinese 绑定来源已核实的识别结果及当前设备激活身份。
 *  @param type Device action / 设备动作。 @param content Original intent / 原始意图。
 *  @return Stable receipt for this round and intent, or nil / 同轮同意图收据，无法核实时为空。 */
- (nullable TSAIDeviceCommandRequest *)prepareDeviceCommand:(TSAIDeviceCommandType)type
                                                 forContent:(TSAIChatContent *)content
NS_SWIFT_NAME(prepareDeviceCommand(_:for:));

/** @brief Verify the original recognition before ringing the phone locally.
 *  @chinese 在手机响铃前核实查找意图属于当前设备、激活代次与原轮。
 *  @param content Original recognition / 原始识别内容。
 *  @return Whether the source still authorizes this intent / 来源是否仍授权此意图。 */
- (BOOL)canHandleFindPhoneForContent:(TSAIChatContent *)content NS_SWIFT_NAME(canHandleFindPhone(_:));

/**
 * @brief Submit a host decision for one command claimed by this activation.
 * @chinese 针对当前激活已领取的命令提交宿主决定，交接和设备动作由 SDK 负责。
 * @param executionID Exact command identifier / 原命令的执行标识
 * @param decision Permission or confirmation decision / 权限或确认结果
 * @param completion One outcome for the original command / 原指令的一次结算结果
 */
- (void)executeClaimedDeviceCommand:(NSUUID *)executionID
                          decision:(TSAICommandDecision)decision
                        completion:(TSAITransactionReply)completion
    NS_SWIFT_NAME(executeClaimedDeviceCommand(_:decision:completion:));

/**
 * @brief Create an inactive Context from configuration
 * @chinese 根据配置创建未激活的 Context
 *
 * @param configuration
 * EN: Context configuration
 * CN: Context 配置
 *
 * @return
 * EN: A new inactive Context
 * CN: 新的未激活 Context
 */
- (instancetype)initWithConfiguration:(TSAIContextConfiguration *)configuration NS_DESIGNATED_INITIALIZER;

/**
 * @brief Return whether every requested AI feature is available in this Context
 * @chinese 返回当前 Context 是否支持全部指定 AI 功能
 *
 * @param features
 * EN: One or more standardized AI features
 * CN: 一个或多个标准 AI 功能
 *
 * @return
 * EN: YES when the bound Provider supports every feature and each required
 *     Context route is established
 * CN: 绑定 Provider 支持全部功能且必要 Context 路由已建立时返回 YES
 */
- (BOOL)supportsAIFeatures:(TSAIFeatureOptions)features;

/**
 * @brief Evaluate whether one complete AI request can start now
 * @chinese 校验一个完整 AI 请求当前是否可以启动
 * @param request EN: Immutable complete start request. CN: 不可变的完整启动请求。
 * @return EN: Binary eligibility with an exact error when unsupported. CN: 二态启动资格；不支持时携带准确错误。
 */
- (TSAIStartEligibility *)startEligibilityForRequest:(TSAIStartRequest *)request;

/**
 * @brief Register a Context state callback
 * @chinese 注册 Context 状态回调
 *
 * @param stateBlock
 * EN: Callback invoked when the Context state changes; nil clears it
 * CN: Context 状态变化时调用的回调，传 nil 表示清除
 */
- (void)registerStateDidChange:(nullable void (^)(TSAIContextState state))stateBlock;

/**
 * @brief Register an authorization state callback
 * @chinese 注册鉴权状态回调
 *
 * @param stateBlock
 * EN: Callback invoked when authorization state changes; nil clears it
 * CN: 鉴权状态变化时调用的回调，传 nil 表示清除
 */
- (void)registerAuthorizationStateDidChange:
(nullable void (^)(TSAIAuthorizationState state))stateBlock;

/**
 * @brief Update the user's current location for location-dependent AI features
 * @chinese 更新用户当前位置，供依赖位置的 AI 功能使用
 *
 * @discussion
 * [EN]: Questions such as "what's the weather today" or "restaurants near
 *       me" are routed by the cloud to a location intent
 *       (`TSAIChatIntentTypeLocationQuery`) and are not answered until the
 *       client supplies a location. Call this once when entering an AI
 *       feature page if the App already holds location permission, and again
 *       after obtaining a fix in response to a LocationQuery intent, then
 *       replay the round with `replayPendingIntentRoundWithText:taskId:`.
 *       The value is cached by the Context and forwarded to the bound
 *       Provider (also re-applied when a Provider is bound later), so it
 *       may be called before activation. nil clears the location.
 *       Because some vendors only read the location at session start, Apps
 *       should additionally put a human-readable place name into
 *       `TSAIChatConfig.initialPrompt`.
 * [CN]: "今天天气怎么样"、"附近有什么餐厅"这类问题会被云端判为定位意图
 *       （`TSAIChatIntentTypeLocationQuery`），拿不到定位就不会回答。
 *       建议在进入 AI 功能页且已有定位权限时调用一次；收到 LocationQuery 意图并取得定位后
 *       再次调用，然后用 `replayPendingIntentRoundWithText:taskId:` 重发该轮。
 *       Context 会缓存该值并转发给已绑定的 Provider（之后绑定的 Provider 也会补发），
 *       因此可在激活前调用。传 nil 清除。
 *       部分厂商只在会话启动时读取位置，App 应同时把可读地名写入
 *       `TSAIChatConfig.initialPrompt`。
 *
 * @param location
 * EN: Current location; nil clears it
 * CN: 当前位置；传 nil 清除
 */
- (void)updateCurrentLocation:(nullable CLLocation *)location;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
