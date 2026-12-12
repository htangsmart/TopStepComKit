#import <Foundation/Foundation.h>
#import "TSAIContractDefines.h"

@class TSAIWoQiConfiguration;
@class WQATCapability;
@class WQATGlassesAIChatManager;
@class WQATGlassesAIChatConfigManager;
@class WQATNormalTranslateManager;
@class WQATSimultaneousEardanceManager;
@class WQATMeetingMinutesManager;
@class WQATGlassesAIChatDBModel;
@class TSAIDeviceCommandRequest;
@class AVAudioSessionPortDescription;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Public SDK calls used by the Runtime
 * @chinese Runtime 使用的厂商公开调用边界
 */
@protocol TSAIWoQiSDKAccess <NSObject>
/**
 * @brief Install the process-wide SDK log callback and disable direct console output
 * @chinese 安装进程级 SDK 日志回调，并关闭厂商直接控制台输出
 *
 * @param handler
 * EN: Callback on the vendor's calling thread.
 * CN: 在厂商调用线程交付的日志回调。
 */
- (void)configureLoggingWithHandler:(void (^)(NSString *type, NSString *message))handler;
/**
 * @brief Start SDK initialization
 * @chinese 发起 SDK 初始化
 * @param macAddress EN: Verified hardware MAC. CN: 已校验的硬件 MAC。
 * @param configuration EN: Frozen host configuration. CN: 冻结后的宿主配置。
 * @param completion EN: SDK initialization or capability update. CN: SDK 初始化或能力更新回调。
 */
- (void)initializeWithMAC:(NSString *)macAddress
           configuration:(TSAIWoQiConfiguration *)configuration
              completion:(void (^)(BOOL success, WQATCapability *_Nullable capability,
                                    NSString *_Nullable message))completion;
/**
 * @brief Obtain the public chat manager
 * @chinese 获取公开聊天对象
 * @param error EN: SDK error. CN: SDK 错误。
 * @return EN: SDK manager, if available. CN: 可用的 SDK 对象。
 */
- (nullable WQATGlassesAIChatManager *)chatManagerWithError:(NSError *_Nullable *_Nullable)error;
/**
 * @brief Obtain the public chat configuration
 * @chinese 获取公开聊天配置
 * @param error EN: SDK error. CN: SDK 错误。
 * @return EN: SDK configuration, if available. CN: 可用的 SDK 配置。
 */
- (nullable WQATGlassesAIChatConfigManager *)chatConfigurationWithError:(NSError *_Nullable *_Nullable)error;
/**
 * @brief Obtain the public phone translation manager
 * @chinese 获取公开手机翻译对象
 * @param configuration EN: Initial language defaults. CN: 初始语种默认值。
 * @param error EN: SDK error. CN: SDK 错误。
 * @return EN: SDK manager, if available. CN: 可用的 SDK 对象。
 */
- (nullable WQATNormalTranslateManager *)translationManagerWithConfiguration:(TSAIWoQiConfiguration *)configuration
                                                                      error:(NSError *_Nullable *_Nullable)error;
/**
 * @brief Obtain the public interpretation manager
 * @chinese 获取公开同传对象
 * @param configuration EN: Initial language defaults. CN: 初始语种默认值。
 * @param error EN: SDK error. CN: SDK 错误。
 * @return EN: SDK manager, if available. CN: 可用的 SDK 对象。
 */
- (nullable WQATSimultaneousEardanceManager *)interpretationManagerWithConfiguration:(TSAIWoQiConfiguration *)configuration
                                                                               error:(NSError *_Nullable *_Nullable)error;
/**
 * @brief Obtain the public meeting manager
 * @chinese 获取公开会议对象
 * @param error EN: SDK error. CN: SDK 错误。
 * @return EN: SDK manager, if available. CN: 可用的 SDK 对象。
 */
- (nullable WQATMeetingMinutesManager *)meetingManagerWithError:(NSError *_Nullable *_Nullable)error;
@end

/**
 * @brief Schedule a bounded lifecycle check
 * @chinese 调度有界生命周期检查
 * @param interval EN: Delay in seconds. CN: 延迟秒数。
 * @param action EN: Action delivered on the main thread. CN: 在主线程交付的动作。
 */
typedef void (^TSAIWoQiTimeoutSchedulingBlock)(NSTimeInterval interval, dispatch_block_t action);

FOUNDATION_EXPORT NSErrorDomain const TSAIWoQiErrorDomain;

/**
 * @brief Output requirements of native WoQi businesses
 * @chinese WoQi 原生业务的输出要求
 */
typedef NS_ENUM(NSInteger, TSAIWoQiOutputScene) {
    /**
     * @brief Existing conversation outputs
     * @chinese 对话既有系统输出
     */
    TSAIWoQiOutputSceneConversation,
    /**
     * @brief Headphone-only interpretation
     * @chinese 必须使用耳机的同传
     */
    TSAIWoQiOutputSceneInterpretation,
    /**
     * @brief Phone translation or history playback
     * @chinese 手机翻译或历史播放
     */
    TSAIWoQiOutputScenePlayback,
};

/**
 * @brief WoQi adapter errors
 * @chinese WoQi 适配层错误
 */
typedef NS_ENUM(NSInteger, TSAIWoQiErrorCode) {
    TSAIWoQiErrorCodeInvalidConfiguration = 7101,
    TSAIWoQiErrorCodeUnavailable = 7102,
    TSAIWoQiErrorCodeBusy = 7103,
    TSAIWoQiErrorCodeUnsupported = 7104,
    TSAIWoQiErrorCodeCancelled = 7105,
    TSAIWoQiErrorCodeTimeout = 7106,
    TSAIWoQiErrorCodeInvalidAudio = 7107,
    TSAIWoQiErrorCodeRouteUnavailable = 7108,
    TSAIWoQiErrorCodeUnverifiedLifecycle = 7109,
};

/**
 * @brief Main-thread owner of the process-wide WoQi SDK
 * @chinese 在主线程管理进程级 WoQi SDK 所有权
 */
@interface TSAIWoQiRuntime : NSObject

/**
 * @brief Frozen host configuration
 * @chinese 已冻结的宿主配置
 * @discussion
 * [EN]: Copied at construction.
 * [CN]: 创建时复制。
 * @note
 * [EN]: Never log credentials.
 * [CN]: 禁止输出凭证日志。
 */
@property (nonatomic, strong, readonly) TSAIWoQiConfiguration *configuration;

/**
 * @brief Current vendor capability snapshot
 * @chinese 当前厂商能力快照
 * @discussion
 * [EN]: Updated by vendor initialization callbacks.
 * [CN]: 随厂商初始化回调更新。
 * @note
 * [EN]: Nil before successful initialization.
 * [CN]: 初始化成功前为 nil。
 */
@property (nonatomic, strong, readonly, nullable) WQATCapability *capability;

/**
 * @brief Current chat manager
 * @chinese 当前聊天管理器
 * @discussion
 * [EN]: Obtained from the public SDK factory.
 * [CN]: 由 SDK 公开工厂获取。
 * @note
 * [EN]: Nil when chat is unavailable.
 * [CN]: 聊天不可用时为 nil。
 */
@property (nonatomic, strong, readonly, nullable) WQATGlassesAIChatManager *chatManager;

/**
 * @brief Current chat configuration manager
 * @chinese 当前聊天配置管理器
 * @discussion
 * [EN]: Access on the main thread.
 * [CN]: 仅在主线程访问。
 * @note
 * [EN]: Nil when chat is unavailable.
 * [CN]: 聊天不可用时为 nil。
 */
@property (nonatomic, strong, readonly, nullable) WQATGlassesAIChatConfigManager *configManager;

/**
 * @brief Whether this owner initialized successfully
 * @chinese 当前所有者是否初始化成功
 * @discussion
 * [EN]: Includes the SDK cached-success state.
 * [CN]: 包含 SDK 缓存成功状态。
 * @note
 * [EN]: Does not imply every service is enabled.
 * [CN]: 不代表所有业务均已开通。
 */
@property (nonatomic, assign, readonly, getter=isInitialized) BOOL initialized;

/**
 * @brief Whether the first SDK initialization result is still outstanding
 * @chinese SDK 首次初始化结果是否仍未返回
 * @discussion [EN]: Independent of local timeout or cancellation. [CN]: 不因本地超时或取消而清除。
 * @note [EN]: Outstanding initialization keeps process ownership. [CN]: 在途初始化保留进程所有权。
 */
@property (atomic, assign, readonly) BOOL sdkInitializationInFlight;

/**
 * @brief Current logical activity owner
 * @chinese 当前逻辑业务所有者
 * @discussion
 * [EN]: Serializes chat, translation and file playback.
 * [CN]: 串行协调聊天、翻译与文件回放。
 * @note
 * [EN]: Nil does not prove vendor callback draining.
 * [CN]: nil 不证明厂商旧回调已经排空。
 */
@property (nonatomic, copy, readonly, nullable) NSString *activityOwner;

/**
 * @brief Logical owner of audio capture or playback
 * @chinese 音频采集或播放的逻辑所有者
 * @discussion [EN]: Pure file upload/query ownership is separate. [CN]: 与纯文件上传/查询占用分开。
 * @note [EN]: Ownership never proves physical callback draining. [CN]: 所有权不证明物理回调排空。
 */
@property (nonatomic, copy, readonly, nullable) NSString *audioActivityOwner;

/**
 * @brief Changes to the observable audio-idle state
 * @chinese 可观察音频空闲状态的变化
 * @discussion [EN]: Main-thread delivery after ownership or SDK flag changes. [CN]: 所有权或 SDK 标志变化后在主线程交付。
 * @note [EN]: Not a vendor physical-drain acknowledgement. [CN]: 不是厂商物理排空回执。
 */
@property (nonatomic, copy, nullable) void (^audioSessionIdleDidChangeHandler)(BOOL idle);

/**
 * @brief Read-only device identity check at the actual SDK admission boundary
 * @chinese SDK 实际准入边界使用的只读设备身份检查
 * @discussion
 * EN: The Root installs a main-thread check of its frozen UUID and MAC. The
 *     callback must not cancel tasks or mutate the Runtime while validating.
 * CN: Root 安装主线程检查，比较冻结 UUID 与 MAC；检查本身不得取消任务或修改 Runtime。
 * @note
 * EN: A queued connection event is not required before this check rejects a switch.
 * CN: 无需等待排队的连接事件即可拒绝已切换身份。
 */
@property (nonatomic, copy, nullable) BOOL (^identityAdmissionValidator)(void);

/**
 * @brief Capability refresh callback
 * @chinese 能力刷新回调
 * @discussion
 * [EN]: Delivered on the main thread after a vendor update.
 * [CN]: 厂商更新后在主线程调用。
 * @note
 * [EN]: Optional and independent of one-shot initialization completion.
 * [CN]: 可空，与初始化单次完成分开。
 */
@property (nonatomic, copy, nullable) void (^capabilityDidChangeHandler)(BOOL success, NSError *_Nullable error);

/**
 * @brief Observer of chat records actually updated in this Context
 * @chinese 当前 Context 实际更新聊天记录的观察回调
 * @discussion
 * [EN]: Forwarded on the main thread by the chat provider.
 * [CN]: 由聊天 Provider 在主线程转发。
 * @note
 * [EN]: Does not imply the audio file is complete.
 * [CN]: 不代表关联音频文件已经写完。
 */
@property (nonatomic, copy, nullable) void (^historyDidUpdateHandler)(WQATGlassesAIChatDBModel *model);

/**
 * @brief Neutral command forwarding to the owning provider
 * @chinese 向所属 Provider 转发中立指令
 * @discussion
 * [EN]: Core remains the execution owner.
 * [CN]: 仍由 Core 决定是否执行。
 * @note
 * [EN]: No vendor execution-result upload API exists.
 * [CN]: 厂商没有执行结果回传接口。
 */
@property (nonatomic, copy, nullable) void (^deviceCommandHandler)(TSAIDeviceCommandRequest *request);

/**
 * @brief Construct an owner with host configuration
 * @chinese 使用宿主配置创建所有者
 * @param configuration
 * EN: Configuration to copy.
 * CN: 需要复制的配置。
 * @return
 * EN: A new runtime.
 * CN: 新的 Runtime。
 */
- (instancetype)initWithConfiguration:(TSAIWoQiConfiguration *)configuration;

/**
 * @brief Construct with injectable public SDK calls and scheduling
 * @chinese 使用可注入的公开 SDK 调用及调度器创建 Runtime
 * @param configuration EN: Host configuration to copy. CN: 要复制的宿主配置。
 * @param SDKAccess EN: Public SDK call boundary. CN: SDK 公开调用边界。
 * @param timeoutSchedulingBlock EN: Main-thread lifecycle scheduler. CN: 主线程生命周期调度器。
 * @return EN: A new Runtime. CN: 新 Runtime。
 */
- (instancetype)initWithConfiguration:(TSAIWoQiConfiguration *)configuration
                            SDKAccess:(id<TSAIWoQiSDKAccess>)SDKAccess
               timeoutSchedulingBlock:(TSAIWoQiTimeoutSchedulingBlock)timeoutSchedulingBlock;

/**
 * @brief Initialize using the bridge-verified MAC
 * @chinese 使用桥接器验证后的真实 MAC 初始化
 * @param macAddress
 * EN: MAC with original case and separators.
 * CN: 保留原大小写与分隔符的 MAC。
 * @param completion
 * EN: Main-thread completion called once.
 * CN: 主线程调用一次的完成回调。
 */
- (void)initializeWithMAC:(NSString *)macAddress completion:(TSAICompletionBlock)completion;

/**
 * @brief Stop the vendor chat and release this logical owner
 * @chinese 停止厂商聊天并释放当前逻辑所有者
 * @param completion
 * EN: Main-thread result based on exposed vendor activity flags.
 * CN: 根据厂商公开活动状态在主线程返回结果。
 */
- (void)shutdownWithCompletion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Close new-activity admission before cancelling callbacks
 * @chinese 在取消回调前关闭新业务准入
 * @discussion EN: Keeps process ownership until explicit shutdown is verified. CN: 在明确关闭可验证前保留进程所有权。
 * @note EN: Does not itself stop a business or complete initialization. CN: 本方法不停止业务，也不完成初始化。
 */
- (void)invalidateActivityAdmission;

/**
 * @brief Acquire one main-thread business activity
 * @chinese 在主线程取得一个业务活动
 * @param owner
 * EN: Stable task or session identifier.
 * CN: 稳定的任务或会话标识。
 * @param error
 * EN: Receives an unavailable or busy error.
 * CN: 接收未就绪或占用错误。
 * @return
 * EN: YES when acquired.
 * CN: 成功取得时返回 YES。
 */
- (BOOL)acquireActivityForOwner:(NSString *)owner error:(NSError *_Nullable *_Nullable)error;

/**
 * @brief Acquire SDK business ownership and optionally audio ownership
 * @chinese 取得 SDK 业务占用并按需取得音频所有权
 * @param owner EN: Stable operation identifier. CN: 稳定业务标识。
 * @param usesAudio EN: Whether this operation captures or plays audio. CN: 是否采集或播放音频。
 * @param error EN: Admission error. CN: 准入错误。
 * @return EN: YES when acquired. CN: 成功取得时为 YES。
 */
- (BOOL)acquireActivityForOwner:(NSString *)owner usesAudio:(BOOL)usesAudio
                         error:(NSError *_Nullable *_Nullable)error;

/**
 * @brief Release only the matching logical activity
 * @chinese 仅释放匹配的逻辑业务活动
 * @param owner
 * EN: Previously acquired owner.
 * CN: 先前取得的所有者标识。
 */
- (void)releaseActivityForOwner:(NSString *)owner;

/**
 * @brief Check audio ownership and the SDK's exposed audio flags
 * @chinese 检查音频所有权及 SDK 公开音频标志
 * @return
 * EN: File-only SDK operations are excluded; YES is not a physical-drain acknowledgement.
 * CN: 不计纯文件 SDK 业务；YES 不是物理排空回执。
 */
- (BOOL)isAudioSessionIdle;

/**
 * @brief Refresh observable audio state and notify a real transition
 * @chinese 刷新可观察音频状态并通知真实变化
 * @discussion [EN]: May be called after SDK ASR/playback state updates. [CN]: 在 SDK ASR/播放状态更新后调用。
 * @note [EN]: Repeated identical states do not emit notifications. [CN]: 重复相同状态不发通知。
 */
- (void)refreshAudioSessionIdleState;

/**
 * @brief Obtain the public translation manager
 * @chinese 获取公开的翻译管理器
 * @param error
 * EN: Factory error.
 * CN: 工厂错误。
 * @return
 * EN: Manager, or nil.
 * CN: 管理器或 nil。
 */
- (nullable WQATNormalTranslateManager *)normalTranslateManagerWithError:(NSError *_Nullable *_Nullable)error;

/**
 * @brief Obtain the public interpretation manager
 * @chinese 获取公开的同传管理器
 * @param error
 * EN: Factory error.
 * CN: 工厂错误。
 * @return
 * EN: Manager, or nil.
 * CN: 管理器或 nil。
 */
- (nullable WQATSimultaneousEardanceManager *)simultaneousEardanceManagerWithError:(NSError *_Nullable *_Nullable)error;

/**
 * @brief Obtain the public meeting manager
 * @chinese 获取公开的会议管理器
 * @param error
 * EN: Factory error.
 * CN: 工厂错误。
 * @return
 * EN: Manager, or nil.
 * CN: 管理器或 nil。
 */
- (nullable WQATMeetingMinutesManager *)meetingMinutesManagerWithError:(NSError *_Nullable *_Nullable)error;

/**
 * @brief Construct an adapter error
 * @chinese 创建适配层错误
 * @param code
 * EN: Adapter error code.
 * CN: 适配层错误码。
 * @param description
 * EN: Human-readable reason.
 * CN: 可读错误原因。
 * @return
 * EN: Error containing a description.
 * CN: 包含说明的错误。
 */
/**
 * @brief Mask an identifier for logs
 * @chinese 日志中脱敏显示标识
 * @param value
 * EN: MAC or other identifier.
 * CN: MAC 或其他标识。
 * @return
 * EN: Only the trailing characters, or "<empty>".
 * CN: 仅保留尾部字符；空值返回 "<empty>"。
 */
+ (NSString *)maskedLogValue:(nullable NSString *)value;

/**
 * @brief Shorten a task identifier for logs
 * @chinese 日志中缩短任务标识
 * @param identifier
 * EN: UUID-like identifier.
 * CN: 类 UUID 标识。
 * @return
 * EN: The first eight characters, or "<nil>".
 * CN: 前 8 个字符；空值返回 "<nil>"。
 */
+ (NSString *)shortLogIdentifier:(nullable NSString *)identifier;

/**
 * @brief Validate a current output snapshot without changing the audio session
 * @chinese 校验当前输出快照，不修改音频会话
 *
 * @param ports
 * EN: Actual system output ports captured for this check.
 * CN: 本次检查读取的系统实际输出端口。
 *
 * @param scene
 * EN: Business-specific output requirements.
 * CN: 业务对应的输出要求。
 *
 * @param excludedPortNames
 * EN: Legacy conversation exclusions; names never grant Bluetooth admission.
 * CN: 旧对话场景排除项；名称不能用于放行蓝牙端口。
 *
 * @return
 * EN: Nil when allowed, otherwise a route or configuration error.
 * CN: 允许时返回 nil，否则返回路由或配置错误。
 */
- (nullable NSError *)outputErrorForPorts:(NSArray<AVAudioSessionPortDescription *> *)ports
                                   scene:(TSAIWoQiOutputScene)scene
                       excludedPortNames:(NSArray<NSString *> *)excludedPortNames;

/**
 * @brief Describe the current audio route for logs
 * @chinese 生成当前音频路由的日志描述
 * @param allowedBluetoothUIDs
 * EN: Explicit Bluetooth UIDs; list membership alone does not represent final policy admission.
 * CN: 显式蓝牙 UID；仅标注列表命中，不代表最终策略准入结果。
 * @return
 * EN: Inputs and outputs with port type, name and UID.
 * CN: 包含端口类型、名称与 UID 的输入输出描述。
 */
+ (NSString *)audioRouteLogDescriptionWithAllowedBluetoothUIDs:(nullable NSArray<NSString *> *)allowedBluetoothUIDs;

+ (NSError *)errorWithCode:(TSAIWoQiErrorCode)code description:(NSString *)description;

@end

NS_ASSUME_NONNULL_END
