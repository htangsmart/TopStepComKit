//
//  TSBudsKitInit.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/24.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

@class TSBudsBleConnect;
@class TSBudsBattery;
@class TSBudsAITransport;

/**
 * @brief Core-owned AI events, independent of AIKit
 * @chinese Core 持有的 AI 事件，不依赖 AIKit
 */
typedef NS_ENUM(NSInteger, TSBudsAIEventKind) {
    TSBudsAIEventKindServiceAuthorization,
    TSBudsAIEventKindChatSession,
    TSBudsAIEventKindAudio,
    TSBudsAIEventKindAudioOverflow,
    TSBudsAIEventKindChatAudioChannel,
    /** @brief Keep the original stop event value. @chinese 保留原现场停录事件的枚举值。 */
    TSBudsAIEventKindRecordingStopRequest,
    TSBudsAIEventKindOnSiteRecordingStopRequested = TSBudsAIEventKindRecordingStopRequest,
    /** @brief A device recording request. @chinese 设备请求开始录音。 */
    TSBudsAIEventKindRecordingStartRequest,
    /** @brief Live work state for the original chat binding. @chinese 原对话绑定收到的实时工作态。 */
    TSBudsAIEventKindChatWorkState,
};

/**
 * @brief Receive one event on the main queue
 * @chinese 在主队列接收一次事件
 *
 * @param kind
 * EN: Typed event kind.
 * CN: 事件类型。
 *
 * @param payload
 * EN: Immutable payload with ingressSequence; channel events use audioChannel.
 * CN: 不可变载荷带 ingressSequence；通道事件使用 audioChannel。
 * EN: Audio uses opusAudioData, decodedPCMAudioData and purpose.
 * CN: 音频字段为 opusAudioData、decodedPCMAudioData 和 purpose。
 * EN: Recording requests carry the native recording scene in recordingScene.
 * CN: 录音请求通过 recordingScene 携带原生录音场景。
 * EN: Chat work state changes carry the native workState and are never replayed.
 * CN: 对话工作态变化使用 workState，不补发缓存。
 */
typedef void (^TSBudsAIEventHandler)(TSBudsAIEventKind kind, NSDictionary<NSString *, id> *payload);

/**
 * @brief Observe chat audio at Core ingress for local diagnostics
 * @chinese 在 Core 入口旁路观察对话音频，用于本地诊断
 * @param opusData
 * EN: Unmodified vendor Opus payload; packet boundaries are preserved by each callback.
 * CN: 未修改的厂商 Opus 载荷，每次回调保留原始包边界。
 * @param pcmData
 * EN: Unmodified vendor-decoded PCM; its format must be verified by the host.
 * CN: 未修改的厂商解码 PCM，格式须由宿主核实。
 * @param connectionIdentifier
 * EN: Local connection generation, not a firmware session identifier.
 * CN: 本地连接代次，不是固件会话标识。
 */
typedef void (^TSBudsAIChatAudioDiagnosticHandler)(NSData *opusData, NSData *pcmData, NSString *connectionIdentifier);

@interface TSBudsKitInit : TSBudsKitBase<TSKitInitInterface>

/**
 * @brief Set the optional process-wide chat audio diagnostic observer
 * @chinese 设置可选的进程级对话音频诊断观察者
 * @param handler
 * EN: Nil disables observation (the default). Copy and enqueue data without blocking the callback.
 * CN: nil 关闭观察（默认关闭）。回调内仅复制并入队，不得阻塞。
 * @discussion
 * [EN]: Called on the ingress thread before AI subscription/admission/overflow filtering.
 *       Does not start recording, change the device delegate, or consume audio for AI.
 * [CN]: 在音频入口线程、AI 订阅/准入/溢出筛选之前调用；不启动采音、不接管设备代理、不消费 AI 音频。
 */
+ (void)setChatAudioDiagnosticHandler:(nullable TSBudsAIChatAudioDiagnosticHandler)handler;

/**
 * @brief Connection event receiver owned by the Buds provider.
 * @chinese 由 Buds Provider 持有的连接事件接收者。
 * @discussion
 * [EN]: Assigned before initializing the vendor SDK.
 * [CN]: 必须在初始化厂商 SDK 前设置。
 * @note
 * [EN]: Weak reference; the provider keeps the receiver alive.
 * [CN]: 弱引用，生命周期由 Provider 保证。
 */
@property (nonatomic, weak) TSBudsBleConnect *bleConnector;

/**
 * @brief Battery receiver owned by the current Buds provider.
 * @chinese 当前 Buds 实例池持有的电量接收者。
 *
 * @discussion
 * [EN]: Capture the subscription on the SDK callback thread before routing to the main queue.
 * [CN]: SDK 回调线程在转发到主队列前确定本次上报所属的订阅。
 *
 * @note
 * [EN]: Nil before the battery module is created and after the instance pool is cleared.
 * [CN]: 电量模块创建前和实例池清理后均为 nil。
 */
@property (atomic, weak, nullable) TSBudsBattery *batteryProvider;

/**
 * @brief Return the bootstrapped Core event owner
 * @chinese 返回已启动的 Core 事件所有者
 *
 * @return
 * EN: Existing runtime or nil; never initializes Bluetooth.
 * CN: 已有运行时或 nil，不触发蓝牙初始化。
 */
+ (nullable instancetype)activeInstance;

/**
 * @brief Return the current ready device
 * @chinese 返回当前就绪设备
 *
 * @return
 * EN: The current ready device, or nil.
 * CN: 当前就绪设备；未就绪时为 nil。
 */
- (nullable id<AIBudsDeviceConvertible>)currentAIReadyDevice;

/**
 * @brief Return the current connection observation generation
 * @chinese 返回当前连接观测代次
 *
 * @return
 * EN: Core connection epoch, not a firmware sequence number.
 * CN: Core 连接代次，不是固件序号。
 */
- (NSUInteger)currentAIConnectionEpoch;

/**
 * @brief Carry initialization state into the immediately following ready epoch.
 * @chinese 将本次初始化状态交接到紧邻的就绪代次。
 *
 * @param device
 * EN: Exact device accepted by the current connection session.
 * CN: 当前连接会话接纳的精确设备对象。
 *
 * @param initializationEpoch
 * EN: Epoch captured immediately before the connector increments it for ready.
 * CN: 连接器为 ready 递增代次前立即捕获的初始化代次。
 *
 * @discussion
 * [EN]: Main queue only, before publishing connected. Transfers state, never commands or audio.
 * [CN]: 仅主队列调用，且须先于连接成功发布；只交接状态，不迁移动作或音频。
 */
- (void)prepareAIStateForReadyDevice:(id<AIBudsDeviceConvertible>)device
               initializationEpoch:(NSUInteger)initializationEpoch;

/**
 * @brief Read the latest software ingress sequence
 * @chinese 读取最新的软件事件入口序号
 * @return EN: Monotonic Core sequence, not a firmware request ID.
 * CN: Core 单调序号，不是固件请求 ID。
 */
- (NSUInteger)currentAIEventSequence;

/**
 * @brief Read the unclaimed on-site recording button event on the main queue.
 * @chinese 在主队列读取尚未受理的现场录音按键事件。
 * @param device EN: Exact ready device. CN: 当前就绪设备对象。
 * @return EN: Original ingress sequence, or zero when unavailable.
 * CN: 原始入口序号，不可用时返回零。
 */
- (NSUInteger)pendingRecordingStartSequenceForDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Consume one matching recording button event before accepting or rejecting it.
 * @chinese 在接纳或拒绝前消费指定的录音按键事件。
 * @param device EN: Exact ready device. CN: 当前就绪设备对象。
 * @param sequence EN: Original ingress sequence. CN: 原始入口序号。
 * @return EN: YES only for the first consumer while the event is valid.
 * CN: 仅在有效期内首次消费时返回 YES。
 */
- (BOOL)consumeRecordingStartForDevice:(id<AIBudsDeviceConvertible>)device sequence:(NSUInteger)sequence;

/**
 * @brief Read the current connection's reported chat channel
 * @chinese 读取当前连接已报告的聊天通道
 * @param device EN: Exact ready device. CN: 精确的就绪设备。
 * @return EN: Native channel number, or nil until reported for this epoch.
 * CN: 原生通道数值；本代次尚未报告时为 nil。
 */
- (nullable NSNumber *)currentAIChatAudioChannelForDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Acquire exclusive chat transport ownership on the main queue
 * @chinese 在主队列获取聊天传输独占权
 * @param device EN: Exact ready device. CN: 精确就绪设备。
 * @param owner EN: Unique request lease identifier. CN: 唯一请求占用标识。
 * @return EN: YES only for the current owner or a free connection epoch.
 * CN: 仅当前持有者或空闲连接代次返回 YES。
 */
- (BOOL)acquireAIChatForDevice:(id<AIBudsDeviceConvertible>)device owner:(NSUUID *)owner;

/**
 * @brief Track a dispatched on-site microphone command until stop is confirmed.
 * @chinese 在主队列登记实际下发的现场开麦，供同设备自动重连后核对。
 * @param owner EN: Current microphone lease. CN: 当前麦克风占用标识。
 * @param recording EN: AI recording, excluding translation. CN: 是否为 AI 录音，排除翻译。
 */
- (void)willStartOnSiteMicrophoneForOwner:(NSUUID *)owner recording:(BOOL)recording;

/**
 * @brief Clear recovery information after a matching native stop acknowledgement.
 * @chinese 收到对应原生关麦成功回执后，在主队列清理恢复信息。
 * @param owner EN: Original microphone lease. CN: 原麦克风占用标识。
 */
- (void)didStopOnSiteMicrophoneForOwner:(NSUUID *)owner;

/**
 * @brief Reclaim an idle transport for a late recording start acknowledgement
 * @chinese 仅当同一连接未被后续请求占用过时，允许原录音重新占用通道补关麦
 * @param device EN: Original ready device. CN: 原就绪设备。
 * @param owner EN: Original recording owner. CN: 原录音占用标识。
 * @return EN: YES if reclaimed on the main queue. CN: 在主队列重新取得占用时返回 YES。
 */
- (BOOL)reacquireRecordingForDevice:(id<AIBudsDeviceConvertible>)device owner:(NSUUID *)owner;

/**
 * @brief Release a lease only after confirmed transport termination
 * @chinese 仅在确认传输终止后释放占用
 * @param owner EN: Original owner; mismatches are ignored. Main queue only.
 * CN: 原始持有者；不匹配则忽略。仅主队列调用。
 */
- (void)releaseAIChatForOwner:(NSUUID *)owner;

/**
 * @brief Reuse the native authentication owner for this connection
 * @chinese 复用本连接的原生认证所有者
 * @param device EN: Exact ready device. CN: 精确就绪设备。
 * @return EN: Connection-owned transport or nil; main queue only.
 *         CN: 连接持有的传输对象或 nil；仅在主队列调用。
 */
- (nullable TSBudsAITransport *)authenticationTransportForDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Subscribe to AI events for the current ready device
 * @chinese 订阅当前就绪设备的 AI 事件
 *
 * @param device
 * EN: Exact current device object.
 * CN: 精确的当前设备对象。
 *
 * @param handler
 * EN: Main-queue callback; authorization is replayed for the same epoch only.
 * CN: 主队列回调；授权快照仅在同一代次补发。
 *
 * @return
 * EN: Cancellation token, or nil when not ready. Call on the main queue.
 * CN: 取消令牌；未就绪时为 nil。须在主队列调用。
 *
 * @discussion
 * [EN]: Audio ingress is bounded to 64 queued chunks and 512 KiB; overflow is an explicit event.
 * [CN]: 待交付音频最多 64 块、512 KiB；溢出会发送明确事件。
 */
- (nullable NSUUID *)subscribeAIEventsForDevice:(id<AIBudsDeviceConvertible>)device
                                       handler:(TSBudsAIEventHandler)handler;

/**
 * @brief Install the single command-producing Chat recipient for a ready connection.
 * @chinese 为当前就绪连接安装唯一能回应设备请求的对话接收方。
 * @param device Exact ready device / 当前就绪设备。
 * @param handler Native event recipient / 原生事件接收方。
 * @return Subscription token, or nil when occupied / 订阅标识，已有处理方时为空。
 */
- (nullable NSUUID *)subscribeChatEventsForDevice:(id<AIBudsDeviceConvertible>)device
                                          handler:(TSBudsAIEventHandler)handler;

/**
 * @brief Cancel the exact event subscription
 * @chinese 取消精确的事件订阅
 *
 * @param token
 * EN: Token returned by subscribe; nil is ignored. Call on the main queue.
 * CN: 订阅返回的令牌；nil 不处理。须在主队列调用。
 *
 * @discussion
 * [EN]: After return, queued events cannot call this subscription; callbacks are serialized on main.
 * [CN]: 返回后排队事件不能再调用该订阅；回调在主队列串行执行。
 */
- (void)unsubscribeAIEventsWithToken:(nullable NSUUID *)token;

@end

NS_ASSUME_NONNULL_END
