//
//  TSNpkAISpeechSession.h
//  TopStepNewPlatformKit
//
//  Created by Codex on 2026/10/27.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSAIWatchFaceDefines.h>
#import "TSNpkAISpeechDefines.h"
#import "TSNpkOpusDecoder.h"

@class TSNpkBleConnectionInformation;
@class TSNpkAISpeechSession;
@class TSNpkAIResultFragment;
@class TSMetaAIMessage;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Error domain for the NPK speech transport lifecycle
 * @chinese NPK 语音传输生命周期错误域
 */
FOUNDATION_EXPORT NSErrorDomain const TSNpkAISpeechErrorDomain;

/**
 * @brief Speech transport lifecycle errors
 * @chinese 语音传输生命周期错误
 */
typedef NS_ENUM(NSInteger, TSNpkAISpeechErrorCode) {
    TSNpkAISpeechErrorInvalidArgument = 1000,
    TSNpkAISpeechErrorNotReady,
    TSNpkAISpeechErrorBusy,
    TSNpkAISpeechErrorUnsupported,
    TSNpkAISpeechErrorStaleRequest,
    TSNpkAISpeechErrorOpeningRejected,
    TSNpkAISpeechErrorTimeout,
    TSNpkAISpeechErrorInvalidAudio,
    TSNpkAISpeechErrorOverflow,
    TSNpkAISpeechErrorCancelled,
    TSNpkAISpeechErrorDeviceExited,
    TSNpkAISpeechErrorDisconnected
};

/**
 * @brief Origin of one speech request
 * @chinese 单次语音请求的发起方
 */
typedef NS_ENUM(NSUInteger, TSNpkAISpeechInitiator) {
    TSNpkAISpeechInitiatorApp,
    TSNpkAISpeechInitiatorDevice
};

/**
 * @brief Local speech lifecycle state
 * @chinese 本地语音生命周期状态
 */
typedef NS_ENUM(NSUInteger, TSNpkAISpeechSessionState) {
    TSNpkAISpeechSessionStateIdle,
    TSNpkAISpeechSessionStatePending,
    TSNpkAISpeechSessionStatePreparing,
    TSNpkAISpeechSessionStateOpening,
    TSNpkAISpeechSessionStateAwaitingAudio,
    TSNpkAISpeechSessionStateStreaming,
    TSNpkAISpeechSessionStateInputCompleted,
    TSNpkAISpeechSessionStateEnding,
    TSNpkAISpeechSessionStateCleanupUnknown
};

/**
 * @brief Configuration copied when attaching a speech consumer
 * @chinese 登记语音消费者时复制的配置
 *
 * @discussion
 * [EN]: This is local policy, not a claim about firmware framing or cleanup barriers.
 * [CN]: 此配置是本地策略，不代表固件已经证明帧边界或清场屏障。
 */
@interface TSNpkAISpeechConfiguration : NSObject <NSCopying>

/**
 * @brief Opus packet framing mode
 * @chinese Opus 音频分帧模式
 *
 * @discussion
 * [EN]: Defaults to Unknown. The session uses the current Opus header and payloads to resolve
 *       framing on authenticated connections. An explicit mode takes precedence.
 * [CN]: 默认为 Unknown。已认证连接根据当前音频头和载荷自动判断分帧，显式指定的模式优先。
 */
@property (nonatomic, assign) TSNpkOpusFramingMode framingMode;

/**
 * @brief Preparation deadline in seconds
 * @chinese 准备阶段超时，单位秒
 *
 * @discussion
 * [EN]: Bounds device-request acceptance and transport admission.
 * [CN]: 限制设备请求等待接受及传输准入的时长。
 *
 * @note
 * [EN]: Defaults to 5; must be finite and positive.
 * [CN]: 默认为 5；必须为有限正数。
 */
@property (nonatomic, assign) NSTimeInterval preparationTimeout;

/**
 * @brief Opening-response deadline in seconds
 * @chinese 开启应答超时，单位秒
 *
 * @discussion
 * [EN]: Bounds the original 0x15 to 0x16 transaction.
 * [CN]: 限制原 0x15 到 0x16 开启事务的时长。
 *
 * @note
 * [EN]: Defaults to 5; no same-key response is assumed.
 * [CN]: 默认为 5；不假设同 key 应答。
 */
@property (nonatomic, assign) NSTimeInterval openingTimeout;

/**
 * @brief First decoded audio deadline in seconds
 * @chinese 首段解码音频超时，单位秒
 *
 * @discussion
 * [EN]: Starts after the matching opening response and includes the format header.
 * [CN]: 从匹配的开启应答后开始计时，包含等待格式头的时间。
 *
 * @note
 * [EN]: Defaults to 10; a header alone does not satisfy this deadline.
 * [CN]: 默认为 10；仅收到头部不能满足此期限。
 */
@property (nonatomic, assign) NSTimeInterval firstAudioTimeout;

/**
 * @brief Decoded-audio inactivity deadline in seconds
 * @chinese 解码音频静默超时，单位秒
 *
 * @discussion
 * [EN]: Measures time since the last successfully decoded samples.
 * [CN]: 从最后成功解码的样本开始计时。
 *
 * @note
 * [EN]: Defaults to 5; transport packet counts do not reset it.
 * [CN]: 默认为 5；传输包数量不会重置此期限。
 */
@property (nonatomic, assign) NSTimeInterval inactivityTimeout;

/**
 * @brief Absolute local session deadline in seconds
 * @chinese 本地会话绝对超时，单位秒
 *
 * @discussion
 * [EN]: Bounds business after input. Device watch face generation and building get separate
 * deadlines. Its file transfers use protocol deadlines and preview confirmation has no deadline.
 * [CN]: 也约束关麦后的业务。设备表盘的生图和构建独立计时，文件使用协议超时，等待安装确认不限时。
 *
 * @note
 * [EN]: Defaults to 300; must be finite and positive.
 * [CN]: 默认为 300；必须为有限正数。
 */
@property (nonatomic, assign) NSTimeInterval maximumSessionDuration;

@end

/**
 * @brief Immutable identity of a single speech capture
 * @chinese 单次语音采集的不可变身份
 */
@interface TSNpkAISpeechRequest : NSObject <NSCopying>

/**
 * @brief Unique logical request identifier
 * @chinese 唯一逻辑请求标识
 *
 * @discussion
 * [EN]: Also identifies the original transport owner; never reused.
 * [CN]: 同时标识原传输所有者，不会复用。
 *
 * @note
 * [EN]: Nonempty and generated once by the session.
 * [CN]: 非空，由会话创建一次。
 */
@property (nonatomic, copy, readonly) NSString *requestIdentifier;

/**
 * @brief Consumer activation identity
 * @chinese 消费者激活身份
 *
 * @discussion
 * [EN]: Captures the consumer lease that created or received this request.
 * [CN]: 捕获创建或接收本请求的消费者租约。
 *
 * @note
 * [EN]: Historical requests retain their original value after detachment.
 * [CN]: 消费者解绑后，历史请求仍保留原值。
 */
@property (nonatomic, copy, readonly) NSString *activationToken;

/**
 * @brief Unique capture identifier
 * @chinese 唯一采集标识
 *
 * @discussion
 * [EN]: Separates audio callbacks from future captures of the same business scene.
 * [CN]: 将音频回调与同业务场景的后续采集区分。
 *
 * @note
 * [EN]: One value per request; this step supports a single capture only.
 * [CN]: 每个请求一个值；本步仅支持单次采集。
 */
@property (nonatomic, copy, readonly) NSString *captureIdentifier;

/**
 * @brief NPK wire scene
 * @chinese NPK 线协议场景
 *
 * @discussion
 * [EN]: Stores an explicitly validated NPK scene from 0 through 8.
 * [CN]: 保存已显式验证的 NPK 场景，取值 0 至 8。
 *
 * @note
 * [EN]: This value is not an AIKit scene enum.
 * [CN]: 此值不是 AIKit 场景枚举。
 */
@property (nonatomic, assign, readonly) TSNpkAISpeechScene scene;

/**
 * @brief Request origin
 * @chinese 请求来源
 *
 * @discussion
 * [EN]: Distinguishes App and device capability masks.
 * [CN]: 用于区分 App 与设备方向能力位图。
 *
 * @note
 * [EN]: Frozen when the request is created.
 * [CN]: 创建请求时冻结。
 */
@property (nonatomic, assign, readonly) TSNpkAISpeechInitiator initiator;

/**
 * @brief Authenticated device identifier
 * @chinese 已认证的设备标识
 *
 * @discussion
 * [EN]: Copies the authenticated physical peripheral UUID string.
 * [CN]: 复制已认证物理外设的 UUID 字符串。
 *
 * @note
 * [EN]: Never replaced by a later selected device.
 * [CN]: 不会替换为后来选择的设备。
 */
@property (nonatomic, copy, readonly) NSString *deviceIdentifier;

/**
 * @brief Original physical connection generation
 * @chinese 原物理连接代次
 *
 * @discussion
 * [EN]: Uses BleMeta's sole physical epoch.
 * [CN]: 使用 BleMeta 的唯一物理代次。
 *
 * @note
 * [EN]: Reconnecting requires a new request even for the same peripheral.
 * [CN]: 即使外设相同，重新连接也必须创建新请求。
 */
@property (nonatomic, assign, readonly) NSUInteger connectionGeneration;

/**
 * @brief Original immutable authenticated information
 * @chinese 原不可变认证信息
 *
 * @discussion
 * [EN]: Carries the original connection owner and raw device declarations.
 * [CN]: 携带原连接所有者和原始设备声明。
 *
 * @note
 * [EN]: Historical information alone does not establish current connection readiness.
 * [CN]: 仅持有历史信息不能证明当前连接就绪。
 */
@property (nonatomic, strong, readonly) TSNpkBleConnectionInformation *connectionInformation;

/**
 * @brief Default initialization is unavailable. The speech session creates the request.
 * @chinese 禁用默认初始化，语音请求由会话创建。
 *
 * @return
 * EN: No request can be created with this initializer.
 * CN: 此初始化方法不可用，无法创建请求。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Default construction is unavailable. Obtain the request from its speech session.
 * @chinese 禁用默认构造方法，请从语音会话获取请求。
 *
 * @return
 * EN: No request can be created with this method.
 * CN: 此构造方法不可用，无法创建请求。
 */
+ (instancetype)new NS_UNAVAILABLE;

@end

/**
 * @brief Consumer of owned NPK speech events
 * @chinese 具归属 NPK 语音事件的消费者
 *
 * @discussion
 * [EN]: Events run in order on the attached serial queue. Every event retains its original request.
 * [CN]: 事件按序运行在登记的串行队列，每个事件均携带原请求。
 */
@protocol TSNpkAISpeechConsumer <NSObject>
@optional
/**
 * @brief Synchronously check whether a device scene can replace the pending preview without waiting for the consumer queue.
 * @chinese 同步检查设备场景是否能接替待安装的预览，不得等待消费者队列。
 *
 * @param session
 * EN: Speech session that received the device request.
 * CN: 接收设备请求的语音会话。
 *
 * @param scene
 * EN: Speech scene requested by the device.
 * CN: 设备请求的语音场景。
 *
 * @return
 * EN: YES if the consumer can handle the new scene, otherwise NO.
 * CN: 消费者能承接新场景时返回 YES，否则返回 NO。
 */
- (BOOL)speechSession:(TSNpkAISpeechSession *)session canReplacePreviewWithScene:(TSNpkAISpeechScene)scene;

/**
 * @brief Receive a device request awaiting explicit readiness
 * @chinese 接收等待显式就绪的设备请求
 *
 * @param session
 * EN: Original speech session.
 * CN: 原语音会话。
 *
 * @param request
 * EN: Immutable request to accept or reject once.
 * CN: 只能接受或拒绝一次的不可变请求。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session didReceivePendingRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive successful opening acknowledgement
 * @chinese 接收开启应答成功事件
 *
 * @param session
 * EN: Original session.
 * CN: 原会话。
 *
 * @param request
 * EN: Original successfully opened request.
 * CN: 原成功开启请求。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session didStartRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive ordered mono 16 kHz Int16LE PCM
 * @chinese 接收有序的单声道 16 kHz Int16LE PCM
 *
 * @param session
 * EN: Original session.
 * CN: 原会话。
 *
 * @param data
 * EN: Immutable PCM bytes; consume without retaining an unbounded backlog.
 * CN: 不可变 PCM 字节；消费时不可保留无界积压。
 *
 * @param request
 * EN: Original capture identity.
 * CN: 原采集身份。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session
   didReceivePCMData:(NSData *)data
              request:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive normal input completion after the final PCM
 * @chinese 在最后 PCM 后接收正常输入结束事件
 *
 * @param session
 * EN: Original session.
 * CN: 原会话。
 *
 * @param request
 * EN: Original request; its business reservation remains active.
 * CN: 原请求，其业务占位仍保持有效。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session didCompleteInputForRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive an answer request from the original opened Ask capture
 * @chinese 接收原已开启 Ask 采集的答案确认请求
 *
 * @param session
 * EN: Original speech session.
 * CN: 原语音会话。
 *
 * @param request
 * EN: Exact immutable Ask capture, retaining its original connection and consumer lease.
 * CN: 精确的原不可变 Ask 采集，保留原连接及消费者租约。
 *
 * @discussion
 * [EN]: Delivered in order on the consumer queue, with at most one delivery pending.
 *       The consumer validates its final-ASR phase and once-only consumption; this transport
 *       does not cache a signal for a later ASR phase or acknowledge it to firmware.
 * [CN]: 在消费者队列保序交付，至多保留一个待交付事件；消费者校验最终 ASR 阶段及一次消费。
 *       传输层不为未来 ASR 阶段缓存信号，也不向固件发送应答。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session didConfirmQuestionForRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive an AI action from the original device request.
 * @chinese 接收原设备请求下发的 AI 动作。
 *
 * @param session
 * EN: Speech session that received the device request.
 * CN: 接收设备请求的语音会话。
 *
 * @param message
 * EN: Decoded 0x02/0x6E action from the device.
 * CN: 设备发出的 0x02/0x6E 动作解析结果。
 *
 * @param request
 * EN: Original speech request associated with the action.
 * CN: 该动作对应的原语音请求。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session
  didReceiveAIMessage:(TSMetaAIMessage *)message
              request:(TSNpkAISpeechRequest *)request;

/**
 * @brief Receive a terminal event after local receive, codec and write barriers
 * @chinese 在本地接收、解码和写屏障后接收终止事件
 *
 * @param session
 * EN: Original session.
 * CN: 原会话。
 *
 * @param request
 * EN: Original ended request.
 * CN: 原已结束请求。
 *
 * @param error
 * EN: Failure or cancellation reason; nil for explicit normal business completion.
 * CN: 失败或取消原因；显式正常业务结束时为 nil。
 */
- (void)speechSession:(TSNpkAISpeechSession *)session
       didEndRequest:(TSNpkAISpeechRequest *)request
                 error:(nullable NSError *)error;
@end

/**
 * @brief Long-lived owner of NPK speech notifications and one active capture
 * @chinese 长期持有 NPK 语音通知并管理单个活动采集的所有者
 *
 * @discussion
 * [EN]: Provider readiness belongs to the consumer. The consumer calls start or accept only after it is ready.
 * [CN]: Provider 就绪由消费者负责；消费者仅在真正就绪后调用 start 或 accept。
 * [EN]: Error completions for retired or unknown consumer leases fall back to the main queue.
 * [CN]: 已解绑或未知消费者租约的错误完成回调使用主队列。
 */
@interface TSNpkAISpeechSession : NSObject

/**
 * @brief Current local lifecycle state
 * @chinese 当前本地生命周期状态
 *
 * @discussion
 * [EN]: A synchronized snapshot of the private control queue state.
 * [CN]: 私有控制队列状态的同步快照。
 *
 * @note
 * [EN]: CleanupUnknown prevents reuse for incomplete or failed cleanup until the physical connection generation changes.
 * [CN]: 未完成或失败的清理会进入 CleanupUnknown，直至物理连接代次变化前阻止复用。
 */
@property (nonatomic, assign, readonly) TSNpkAISpeechSessionState state;

/**
 * @brief Current immutable request snapshot
 * @chinese 当前不可变请求快照
 *
 * @discussion
 * [EN]: Includes pending, opening, input and business phases.
 * [CN]: 包含等待、开启、输入和业务占位阶段。
 *
 * @note
 * [EN]: Nil when there is no local request; retained old values remain historical.
 * [CN]: 无本地请求时为 nil；已持有的旧值仍为历史记录。
 */
@property (nonatomic, strong, readonly, nullable) TSNpkAISpeechRequest *currentRequest;

/**
 * @brief Obtain the long-lived speech owner
 * @chinese 获取长期语音所有者
 *
 * @return
 * EN: Process-local shared owner.
 * CN: 进程内共享所有者。
 */
+ (instancetype)sharedSession;

/**
 * @brief Register permanent protocol listeners once
 * @chinese 一次性登记永久协议监听
 *
 * @discussion
 * [EN]: Keeps listeners when consumers detach, including the ability to reject unhandled device requests.
 * [CN]: 消费者解绑后保留监听，以继续拒绝无人处理的设备请求。
 */
- (void)startObserving;

/**
 * @brief Attach a weak consumer and freeze its configuration
 * @chinese 登记弱引用消费者并冻结其配置
 *
 * @param consumer
 * EN: Event consumer; PCM handling is required before opening audio.
 * CN: 事件消费者；开启音频前必须实现 PCM 消费。
 *
 * @param queue
 * EN: Caller-owned serial event queue; never the session control or BLE delegate queue.
 * CN: 调用方持有的串行事件队列；不可为会话控制或 BLE 代理队列。
 *
 * @param configuration
 * EN: Configuration copied before asynchronous admission.
 * CN: 异步准入前复制的配置。
 *
 * @param completion
 * EN: Called once on queue with the lease or an error; an existing consumer is never silently replaced.
 * CN: 在 queue 回调一次，返回租约或错误；不会静默替换已有消费者。
 */
- (void)attachConsumer:(id<TSNpkAISpeechConsumer>)consumer
                 queue:(dispatch_queue_t)queue
         configuration:(TSNpkAISpeechConfiguration *)configuration
            completion:(void (^)(NSUUID * _Nullable lease, NSError * _Nullable error))completion;

/**
 * @brief Detach only the original consumer and await its local barriers
 * @chinese 仅解绑原消费者并等待其本地屏障
 *
 * @param lease
 * EN: Original consumer lease; a stale lease cannot detach a newer consumer.
 * CN: 原消费者租约；旧租约不能解绑新消费者。
 *
 * @param completion
 * EN: Called once on the original consumer queue after its barriers; a stale unregistered lease uses main.
 * CN: 原屏障完成后在原消费者队列回调一次；已注销的旧租约使用主队列。
 */
- (void)detachConsumerForLease:(NSUUID *)lease completion:(nullable dispatch_block_t)completion;

/**
 * @brief Start one App-origin Opus capture after consumer readiness
 * @chinese 消费者就绪后启动一次 App 发起的 Opus 采集
 *
 * @param scene
 * EN: Explicit NPK scene declared by the App-origin capability mask.
 * CN: App 方向能力位图声明的显式 NPK 场景。
 *
 * @param lease
 * EN: Current consumer lease.
 * CN: 当前消费者租约。
 *
 * @param completion
 * EN: Called once on the consumer queue after the matching response, or with an error.
 * CN: 收到匹配应答后或失败时，在消费者队列回调一次。
 *
 * @discussion
 * [EN]: Captures authenticated information and the exact peripheral at call entry; changing the connection while queued
 *       returns NotReady instead of rebinding the intent to a later device.
 * [CN]: 在调用入口冻结认证信息及确切外设；排队期间换连接返回 NotReady，不将原意图重绑到后来的设备。
 */
- (void)startScene:(TSNpkAISpeechScene)scene
     consumerLease:(NSUUID *)lease
        completion:(void (^)(TSNpkAISpeechRequest * _Nullable request, NSError * _Nullable error))completion;

/**
 * @brief Start with a caller identity available before opening acknowledgement
 * @chinese 使用开启应答前已确定的调用方标识启动
 *
 * @param scene
 * EN: Declared NPK scene.
 * CN: 已声明的 NPK 场景。
 *
 * @param lease
 * EN: Original consumer lease.
 * CN: 原消费者租约。
 *
 * @param identifier
 * EN: Unique nonempty caller identity, never reused across starts.
 * CN: 非空唯一调用标识，各次启动不得复用。
 *
 * @param completion
 * EN: Original start result on the consumer queue; physical target is frozen at call entry.
 * CN: 消费者队列上的原启动结果；在调用入口冻结物理目标。
 */
- (void)startScene:(TSNpkAISpeechScene)scene
     consumerLease:(NSUUID *)lease
 requestIdentifier:(NSString *)identifier
        completion:(void (^)(TSNpkAISpeechRequest * _Nullable request, NSError * _Nullable error))completion;

/**
 * @brief End a caller-owned start even while acknowledgement is pending
 * @chinese 在等待应答期间也能结束调用方所属启动
 *
 * @param identifier
 * EN: Identity passed to the corresponding start call.
 * CN: 对应启动调用传入的标识。
 *
 * @param lease
 * EN: Original consumer lease; both values must match.
 * CN: 原消费者租约，两项必须匹配。
 *
 * @param completion
 * EN: Consumer-queue completion after local barriers, or a stale-request error.
 * CN: 本地屏障后的消费者队列完成回调，或原请求失效错误。
 */
- (void)endRequestWithIdentifier:(NSString *)identifier consumerLease:(NSUUID *)lease
                     completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief Validate an exact request for business result delivery
 * @chinese 核验业务结果交付的精确请求
 *
 * @param request
 * EN: Original capture request; normal input completion retains business ownership.
 * CN: 原采集请求，正常输入结束仍保留业务归属。
 *
 * @return
 * EN: YES while its authenticated business gate remains current and unblocked.
 * CN: 已认证业务门禁仍有效且未封闭时返回 YES。
 */
- (BOOL)isCurrentResultRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Send one complete AI-result protocol fragment under the existing owner
 * @chinese 在现有所有者下发送一个完整 AI 结果协议片段
 *
 * @param fragment
 * EN: Immutable payload and common multipart metadata.
 * CN: 不可变载荷与通用分包元数据。
 *
 * @param request
 * EN: Original capture request.
 * CN: 原采集请求。
 *
 * @param groupIdentifier
 * EN: Unique snapshot-group identity; do not reuse it after cancellation or completion.
 * CN: 唯一快照组标识，取消或完成后不得复用。
 *
 * @param completion
 * EN: Called once on the consumer queue for local transmission only; no device display ACK is implied.
 * CN: 仅本地发送终态在消费者队列回调一次，不表示设备显示应答。
 */
- (void)sendAIResultFragment:(TSNpkAIResultFragment *)fragment request:(TSNpkAISpeechRequest *)request
           groupIdentifier:(NSString *)groupIdentifier completion:(void (^)(NSError * _Nullable error))completion;

/**
 * @brief Cancel and drain only the captured result group
 * @chinese 仅取消并排空捕获的原结果组
 *
 * @param groupIdentifier
 * EN: Original group identity; other groups and control requests are untouched.
 * CN: 原组标识，不影响其他组或控制请求。
 *
 * @param request
 * EN: Original capture identity.
 * CN: 原采集标识。
 *
 * @param completion
 * EN: Called once on the consumer queue after original owned write barriers.
 * CN: 原具归属写屏障后在消费者队列回调一次。
 *
 * @discussion
 * [EN]: Cancelling a possibly submitted partial group blocks further results for this capture.
 * [CN]: 取消可能已提交的半组会封闭本次采集的后续结果通道。
 */
- (void)cancelAIResultGroup:(NSString *)groupIdentifier request:(TSNpkAISpeechRequest *)request
                completion:(nullable dispatch_block_t)completion;

/**
 * @brief Accept the exact pending device request once
 * @chinese 仅接受一次精确的待处理设备请求
 *
 * @param request
 * EN: The immutable pending request originally delivered to this consumer.
 * CN: 原先交付给该消费者的不可变待处理请求。
 *
 * @param lease
 * EN: Original consumer lease.
 * CN: 原消费者租约。
 *
 * @param completion
 * EN: Called once on the consumer queue after matching acknowledgement or failure.
 * CN: 匹配应答或失败后，在消费者队列回调一次。
 */
- (void)acceptRequest:(TSNpkAISpeechRequest *)request
        consumerLease:(NSUUID *)lease
           completion:(void (^)(TSNpkAISpeechRequest * _Nullable request, NSError * _Nullable error))completion;

/**
 * @brief Reject the exact pending device request with an App close
 * @chinese 用 App 关闭指令拒绝精确的待处理设备请求
 *
 * @param request
 * EN: Original pending request; already consumed requests are rejected locally.
 * CN: 原待处理请求；已消费的请求会在本地拒绝。
 *
 * @param lease
 * EN: Original consumer lease.
 * CN: 原消费者租约。
 *
 * @param completion
 * EN: Called once after local drain with admission/write failure, or nil for a locally sent rejection.
 * CN: 本地排空后回调一次，返回准入/写入错误；本地拒绝发送完成时为 nil。
 *
 * @discussion
 * [EN]: The consumer still receives Cancelled as the business end reason. No device cleanup ACK is implied.
 * [CN]: 消费者仍收到 Cancelled 业务结束原因；此结果不代表设备清场应答。
 * [EN]: Same-connection reuse requires both a successful local close and the original device scene's final exit.
 * [CN]: 本地关闭写入成功且原设备场景最终退出后，才可在同一连接复用。
 */
- (void)rejectRequest:(TSNpkAISpeechRequest *)request
        consumerLease:(NSUUID *)lease
           completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief Reject a pending device request with the corresponding app-side close reason.
 * @chinese 使用对应的 App 关闭原因拒绝待处理的设备开启请求。
 *
 * @param request
 * EN: Original pending device request.
 * CN: 原待处理设备请求。
 *
 * @param lease
 * EN: Consumer lease associated with the original request.
 * CN: 原请求对应的消费者租约。
 *
 * @param authenticationFailed
 * EN: YES when an authorization failure has been confirmed.
 * CN: 确认授权失败时传 YES。
 *
 * @param completion
 * EN: Optional callback invoked once with the local transmission result.
 * CN: 可选回调，仅回调一次，返回本地发送结果。
 */
- (void)rejectRequest:(TSNpkAISpeechRequest *)request
        consumerLease:(NSUUID *)lease
 authenticationFailed:(BOOL)authenticationFailed
           completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief Close recording input and drain accepted audio without ending its business reservation
 * @chinese 关闭录音输入并排空已接纳音频，保留业务占位
 *
 * @param request
 * EN: Exact original recording request whose input has opened.
 * CN: 已开启输入的原始录音请求对象。
 *
 * @param lease
 * EN: Original consumer lease, never rebound to a later consumer.
 * CN: 原消费者租约，不重新绑定后来的消费者。
 *
 * @param completion
 * EN: Called once on the consumer queue after ordered input completion or after termination with the original error.
 * CN: 输入完成事件按序交付后，在原消费者队列回调一次，若请求终止则清理后返回原错误。
 *
 * @discussion
 * [EN]: Recording only. Repeated calls wait for the same local close and drain. Finalize the provider after the
 *       ordered input completion event. This callback does not confirm firmware cleanup.
 * [CN]: 仅支持录音场景。重复调用等待同一次本地关闭和排空。收到有序的输入完成事件后再结束 Provider，
 *       此回调不表示固件已完成清理。
 */
- (void)closeInputForRequest:(TSNpkAISpeechRequest *)request
              consumerLease:(NSUUID *)lease
                 completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief End the original logical request and await local cleanup
 * @chinese 结束原逻辑请求并等待本地清理
 *
 * @param request
 * EN: Original pending, opening, streaming or input-completed request.
 * CN: 原等待、开启、输入中或输入已完成的请求。
 *
 * @param lease
 * EN: Original consumer lease.
 * CN: 原消费者租约。
 *
 * @param completion
 * EN: Called once on the consumer queue after local barriers; incomplete or failed cleanup remains isolated.
 * CN: 本地屏障后在消费者队列回调一次；未完成或失败的清理继续隔离。
 */
- (void)endRequest:(TSNpkAISpeechRequest *)request
     consumerLease:(NSUUID *)lease
        completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief End the original watch face request and report business and transport cleanup errors separately.
 * @chinese 结束原表盘请求，分别报告业务错误与通道清理结果。
 *
 * @param request
 * EN: Original speech request for the current watch face.
 * CN: 发起本轮表盘业务的原语音请求。
 *
 * @param lease
 * EN: Consumer lease associated with the original request.
 * CN: 原请求对应的消费者租约。
 *
 * @param businessError
 * EN: First watch face error, or nil if the operation succeeded.
 * CN: 表盘业务首次发生的错误，成功时传 nil。
 *
 * @param completion
 * EN: Optional callback reporting the outcome of transport cleanup.
 * CN: 清理结束后返回通道清理结果的可选回调。
 */
- (void)endRequest:(TSNpkAISpeechRequest *)request
     consumerLease:(NSUUID *)lease
watchFaceBusinessError:(nullable NSError *)businessError
        completion:(nullable void (^)(NSError * _Nullable error))completion;

/**
 * @brief Start the image generation timer for the active watch face request.
 * @chinese 为当前表盘请求的图片生成阶段单独计时。
 *
 * @param request
 * EN: Original watch face request after audio input has ended.
 * CN: 已结束拾音的原表盘请求。
 */
- (void)watchFaceGenerationStartedForRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Wait for installation confirmation or new voice input after sending the preview and its result.
 * @chinese 预览图及结果发送成功后，等待手表确认安装或重新拾音。
 *
 * @param request
 * EN: Original speech request for the current watch face.
 * CN: 发起本轮表盘业务的原语音请求。
 */
- (void)watchFacePreviewReadyForRequest:(TSNpkAISpeechRequest *)request;

/**
 * @brief Register one-time callbacks for the current preview on the speech control queue.
 * @chinese 为当前预览图注册在语音控制队列执行的一次性回调。
 *
 * @param request
 * EN: Original watch face request from the device.
 * CN: 手表发起的原始表盘请求。
 *
 * @param imageID
 * EN: Unique identifier of the current preview image.
 * CN: 当前预览图的唯一标识。
 *
 * @param ready
 * EN: Indicates whether to display the preview. Early watch confirmation returns NO with no error.
 * CN: 指示是否展示预览图。手表提前确认时返回 NO，错误为 nil。
 *
 * @param claimed
 * EN: Identifies whether the watch or the app confirmed installation first.
 * CN: 指明最先确认安装的是手表还是手机。
 *
 * @param drained
 * EN: Receives nil once pending BLE writes finish, or an error if waiting fails.
 * CN: 已接收的普通蓝牙指令全部写完后返回 nil，等待失败时返回错误。
 *
 * @note
 * [EN]: These callbacks must never wait synchronously for the business queue.
 * [CN]: 回调中禁止同步等待业务队列。
 */
- (void)watchFacePreviewReadyForRequest:(TSNpkAISpeechRequest *)request
                               imageID:(NSString *)imageID
                                 ready:(void (^)(BOOL visible, NSError * _Nullable error))ready
                               claimed:(void (^)(TSAIWatchFaceSource source))claimed
                               drained:(void (^)(NSError * _Nullable error))drained;

/**
 * @brief Submit a validated app confirmation for the original request on the speech control queue.
 * @chinese 在语音控制队列提交已通过校验的手机确认请求，与手表确认按接收顺序处理。
 *
 * @param request
 * EN: Original watch face request from the device.
 * CN: 手表发起的原始表盘请求。
 *
 * @param imageID
 * EN: Identifier of the preview shown in the app.
 * CN: 手机页面实际展示的预览图标识。
 *
 * @param completion
 * EN: Reports only whether the request was accepted, before the BLE drain callback.
 * CN: 在普通蓝牙指令排空回调前答复是否受理，受理成功不代表表盘已安装。
 */
- (void)confirmWatchFaceForRequest:(TSNpkAISpeechRequest *)request
                          imageID:(NSString *)imageID
                       completion:(void (^)(BOOL accepted, NSError * _Nullable error))completion;

/**
 * @brief Retire the current preview and drain pending BLE writes for a verified regeneration request from the watch.
 * @chinese 收到手表发起且通过校验的同轮换图请求后，撤回当前预览图并等待普通蓝牙指令写完。
 *
 * @param request
 * EN: Original watch face request from the device.
 * CN: 手表发起的原始表盘请求。
 *
 * @param imageID
 * EN: Identifier of the preview to retire.
 * CN: 待撤回的预览图标识。
 *
 * @param completion
 * EN: Receives nil when pending writes finish, or an error if validation or draining fails.
 * CN: 普通指令写完后返回 nil，校验或等待失败时返回错误。
 */
- (void)regenerateWatchFaceForRequest:(TSNpkAISpeechRequest *)request
                             imageID:(NSString *)imageID
                          completion:(void (^)(NSError * _Nullable error))completion;

/**
 * @brief Register handlers for regeneration on a watch verified to support replacing the current preview.
 * @chinese 为实测支持同轮换图的手表注册当前预览图的重生成回调。
 *
 * @param request
 * EN: Original watch face request from the device.
 * CN: 手表发起的原始表盘请求。
 *
 * @param imageID
 * EN: Unique identifier of the current preview image.
 * CN: 当前预览图的唯一标识。
 *
 * @param claimed
 * EN: Receives the original watch message when the regeneration request is accepted.
 * CN: 换图请求被受理时，接收手表发送的原始消息。
 *
 * @param drained
 * EN: Receives nil once pending BLE writes finish, or an error if waiting fails.
 * CN: 已接收的普通蓝牙指令全部写完后返回 nil，等待失败时返回错误。
 */
- (void)enableWatchFaceRegenerationForRequest:(TSNpkAISpeechRequest *)request
                                     imageID:(NSString *)imageID
                                     claimed:(void (^)(TSMetaAIMessage *message))claimed
                                     drained:(void (^)(NSError * _Nullable error))drained;

/**
 * @brief Retire a pending preview for an explicit app scene change without waiting for a BLE response.
 * @chinese 手机主动切换场景时退出等待确认的预览，不同步等待蓝牙应答。
 *
 * @param request
 * EN: Original speech request for the current watch face.
 * CN: 发起本轮表盘业务的原语音请求。
 *
 * @param completion
 * EN: Receives the cleanup result only if the request to retire this preview was accepted.
 * CN: 仅在受理退出预览请求后回调，返回清理结果。
 *
 * @return
 * EN: YES if the pending preview was accepted for cleanup, otherwise NO.
 * CN: 已受理当前预览的清理请求时返回 YES，否则返回 NO。
 */
- (BOOL)retireWatchFacePreview:(TSNpkAISpeechRequest *)request
                    completion:(void (^)(NSError * _Nullable error))completion;

/**
 * @brief Transfer exclusive channel access from the active speech request to a file operation.
 * @chinese 将原语音请求使用的实时通道交给独占文件传输任务。
 *
 * @param request
 * EN: Original request after voice input has ended.
 * CN: 已结束语音输入的原请求。
 *
 * @param upload
 * EN: YES for a TP upload, NO for a PB transfer.
 * CN: TP 上传传 YES，PB 传输传 NO。
 *
 * @param completion
 * EN: Receives the reserved file operation identifier after pending writes finish, or an error.
 * CN: 原请求的写入完成后，返回预留的文件事务标识或错误。
 */
- (void)handoffRealtimeToFileForRequest:(TSNpkAISpeechRequest *)request
                                toUpload:(BOOL)upload
                               completion:(void (^)(NSUUID * _Nullable fileOperation,
                                                    NSError * _Nullable error))completion;

/**
 * @brief Restore realtime access for the original request after the file operation ends.
 * @chinese 文件事务结束后，为原请求恢复实时通道。
 *
 * @param request
 * EN: Original speech request for the current watch face.
 * CN: 发起本轮表盘业务的原语音请求。
 *
 * @param completion
 * EN: Receives nil when realtime access resumes, or an error if the request is rejected.
 * CN: 恢复实时通道成功时返回 nil，申请被拒绝时返回错误。
 */
- (void)resumeRealtimeForRequest:(TSNpkAISpeechRequest *)request
                       completion:(void (^)(NSError * _Nullable error))completion;

/**
 * @brief Atomically reclaim realtime access from a completed file operation.
 * @chinese 从已完成的文件事务中原子地收回原请求的实时通道。
 *
 * @param request
 * EN: Original speech request for the current watch face.
 * CN: 发起本轮表盘业务的原语音请求。
 *
 * @param fileOperation
 * EN: File operation ID. Pass nil to use the request's saved ID or apply directly if no ID is available.
 * CN: 文件事务标识。传 nil 时先使用原请求保存的标识，若无标识则直接申请实时通道。
 *
 * @param completion
 * EN: Receives nil when realtime access resumes, or an error if the request is rejected.
 * CN: 恢复实时通道成功时返回 nil，申请被拒绝时返回错误。
 */
- (void)resumeRealtimeForRequest:(TSNpkAISpeechRequest *)request
                   fileOperation:(nullable NSUUID *)fileOperation
                       completion:(void (^)(NSError * _Nullable error))completion;

@end

NS_ASSUME_NONNULL_END
