#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>
#import <TopStepInterfaceKit/TSDeviceAIConnection.h>
#import <TopStepInterfaceKit/TSDeviceAICommand.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeIntegration.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Native operations dispatched to a platform. @chinese 由设备平台执行的原生命令。 */
typedef NS_ENUM(NSInteger, TSDeviceAIBridgeAction) {
    TSDeviceAIBridgeActionReady, TSDeviceAIBridgeActionStart, TSDeviceAIBridgeActionAccept,
    TSDeviceAIBridgeActionReject, TSDeviceAIBridgeActionEnd, TSDeviceAIBridgeActionFailure,
    TSDeviceAIBridgeActionQuestion, TSDeviceAIBridgeActionAnswer, TSDeviceAIBridgeActionChat,
    TSDeviceAIBridgeActionTranslation, TSDeviceAIBridgeActionFinishRecording,
    TSDeviceAIBridgeActionPauseRecording, TSDeviceAIBridgeActionTranscript,
    TSDeviceAIBridgeActionStartPCM, TSDeviceAIBridgeActionAppendPCM, TSDeviceAIBridgeActionFinishPCM,
    TSDeviceAIBridgeActionCancelPCM, TSDeviceAIBridgeActionWatchFaceText, TSDeviceAIBridgeActionWatchFaceImage,
};

/** @brief Read-only operation validation for SDK transports.
 * @chinese SDK 传输端仅核验原桥签发的凭证，无须继承桥实现。
 */
@protocol TSDeviceAIOperationValidating <NSObject>
/** @brief Check the exact token and purpose before dispatch.
 * @chinese 发送前在原串行队列核验凭证、用途、账号权限和截止。
 * @param operation Original token / 原凭证。
 * @param purpose Intended use / 用途。
 * @return Whether this exact token is live / 原凭证是否有效。
 */
- (BOOL)isOperation:(id<TSDeviceAIOperationToken>)operation validForPurpose:(TSDeviceAIPurpose)purpose;
@end

/** @brief Shared connection and session lifetime for SDK implementors.
 * @chinese SDK 平台共用的连接归属、设备交互及命令排序实现。
 */
@interface TSDeviceAIBridgeBase : NSObject <TSDeviceAIScopedSession, TSDeviceAIBridgeLifecycle, TSDeviceAIOperationProviding, TSDeviceAICapabilityProviding, TSDeviceAIOperationValidating>
/** @brief Serial native ingress and callback queue. @chinese 此连接的串行事件与回调队列。 */
@property (nonatomic, readonly) dispatch_queue_t bridgeQueue;
/** @brief Construct a bridge for a ready physical connection. @chinese 为就绪的物理连接构造唯一桥。
 * @param platformIdentifier Stable platform key / 平台标识。 @return Connection bridge / 连接桥。
 */
- (instancetype)initWithPlatformIdentifier:(NSString *)platformIdentifier;
/**
 * @brief Construct a bridge for a preallocated connection and attempt.
 * @chinese 使用装配层预分配的连接和尝试号构造原桥。
 * @param platformIdentifier Stable platform key / 平台标识。
 * @param connectionID Connection generation / 连接代次。
 * @param attemptID Connection attempt / 连接尝试。
 * @return One bridge / 对应唯一桥。
 */
- (instancetype)initWithPlatformIdentifier:(NSString *)platformIdentifier
                              connectionID:(NSUUID *)connectionID
                                 attemptID:(NSUUID *)attemptID;
/** @brief Check the original live claim before dispatch.
 * @chinese 设备发送前校验原认领，仅在当前所有者仍有效时通过。
 * @param claimID Original claim / 原认领。
 * @return Whether the claim is active / 是否有效。
 */
- (BOOL)isClaimActive:(NSUUID *)claimID;
/** @brief Validate ownership against a trusted account source. Default denies.
 * @chinese 子类在桥队列依据可信账号源核验原持有人及权限，默认拒绝。
 * @param purpose Intended use / 用途。
 * @param owner Request owner / 申请方。
 * @return Whether the owner is authorized / 是否授权。
 */
- (BOOL)authorizesOperationForPurpose:(TSDeviceAIPurpose)purpose owner:(id<TSDeviceAIOperationOwner>)owner;
/** @brief Revoke the previous account generation.
 * @chinese 账号变更后立即撤销旧代次的操作，保留其他代次。
 * @param accountEpoch Previous generation / 旧账号代次。
 */
- (void)invalidateOperationsForAccountEpoch:(NSUUID *)accountEpoch;
/** @brief Drain only native work owned by the specified token.
 * @chinese 子类须确认本凭证的在途任务和监听已排空，同握手的其他持有人不受影响。默认未确认。
 * @param operation Issued token / 原凭证。
 * @param cancelled Whether cancellation was requested / 是否取消。
 * @param completion Drain receipt / 排空结果。
 */
- (void)drainOperation:(id<TSDeviceAIOperationToken>)operation cancelled:(BOOL)cancelled completion:(TSDeviceAICompletionBlock)completion;
/** @brief Obtain immutable device facts on the bridge queue.
 * @chinese 子类从原连接读取不可变事实，不启动会话。未知时返回空。
 * @return A versioned snapshot or nil / 带版本的快照或空。
 */
- (nullable id<TSDeviceAICapabilitySnapshot>)currentCapabilitySnapshot;
/** @brief Publish a new revision from the original device.
 * @chinese 设备能力变化后调用，通知仍在订阅的本代观察者。
 */
- (void)capabilitiesDidChange;
/** @brief Bounded native receipt window, in seconds.
 * @chinese 原生回执的有限等待秒数，默认 30 秒。设备实现可按已验证的时限覆写。
 * @return Native timeout in seconds / 等待秒数。
 */
- (NSTimeInterval)nativeOperationTimeout;
/**
 * @brief Bind the account generation on the trusted assembly path.
 * @chinese 装配层在发布、换账号或退出时设置账号代次。传空断开；不替代平台授权校验。
 * @param accountEpoch Current generation or nil / 当前账号代次或空。
 */
- (void)bindAccountEpoch:(nullable NSUUID *)accountEpoch;
/**
 * @brief Verify the live account binding.
 * @chinese 校验原连接及原账号仍有效。
 * @param epoch Expected generation / 期望代次。
 * @return YES while bound / 仍绑定时为真。
 */
- (BOOL)isAccountEpochCurrent:(NSUUID *)epoch;
/**
 * @brief Verify all identities of a physical interaction.
 * @chinese 核对原桥签发的会话、事务与认领，清退阶段拒绝新命令。
 * @param sessionID Public session / 原公开会话。
 * @param transactionID Transaction from the bridge outcome / 原桥状态快照中的事务号。
 * @param claimID Original claim / 原认领。
 * @return YES only during active use / 仅活动时为真。
 */
- (BOOL)isSession:(NSString *)sessionID transaction:(NSUUID *)transactionID activeForClaim:(NSUUID *)claimID;
/**
 * @brief Register one restricted command before draining the session.
 * @chinese 清退前按原会话身份登记不可改参的单次命令，不执行硬件动作。
 * @param command Immutable command / 不可变命令。
 * @param scope Current session scope / 原会话归属。
 * @param completion Token or error / 凭证或失败。
 */
- (void)beginHandoffForCommand:(id<TSDeviceAICommand>)command
                         scope:(id<TSDeviceAICommandScope>)scope
                    completion:(TSDeviceAIOperationReply)completion;
/**
 * @brief Check or consume one immutable handoff following confirmed release.
 * @chinese 原会话释放后，订阅、预检仅核验；订阅成功后仅在原队列真正执行前消耗一次。
 * @param command Original command / 原命令。
 * @param scope Independent execution scope / 仅带交接凭证的新作用域。
 * @param consume YES on physical submit / 仅提交前传真。
 * @return YES when valid and unused / 归属有效且未使用。
 */
- (BOOL)validateHandoffForCommand:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope consume:(BOOL)consume;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
/** @brief Acquire the native consumer. @chinese 获取设备传输的独占接收权。
 * @param completion Native acquisition result / 获取结果。
 */
- (void)prepareForDelegateWithCompletion:(TSDeviceAICompletionBlock)completion;
/** @brief Release and drain the original native consumer. @chinese 结清原传输的在途命令并释放接收权。
 * @param completion Native cleanup result / 清理结果。
 */
- (void)detachFromDeviceWithCompletion:(TSDeviceAICompletionBlock)completion;
/** @brief Check whether the platform can display this Chat round before queuing text.
 * @chinese 在替换队列中的文本前核验该平台能否显示此轮 Chat。
 * @param roundIndex Zero-based Chat round / 从零开始的 Chat 轮次。
 * @return YES if this round can be admitted / 此轮是否可以入队。
 */
- (BOOL)supportsChatTextRound:(NSInteger)roundIndex;
/** @brief Execute one native command, completing at its transport boundary.
 *     Completing a playback drain excludes cancellation of that same stream.
 * @chinese 执行设备命令并在本次传输真实完成时回调。启动和结束可能同时在途；同一段播放的正常结束和取消互斥。
 * @param action Native operation / 命令。
 * @param sessionID Assigned public ID, nil for readiness / 会话标识，就绪操作为空。
 * @param arguments Original claimID for every action, transactionID for each session action, and the operation arguments.
 *   每个动作携原 claimID，涉及会话时另携 transactionID，均为 NSUUID。异步回执须保留原值。
 * @discussion A successful End or Reject receipt certifies actual hardware release. Report uncertain delivery
 *   until verified and deliver late release through receiveEndForSessionID:reason:error:.
 *   结束或拒绝成功仅在确证硬件释放后提交。单有确认包时回报未确认，迟到释放按原会话交付。
 * @param completion Transport result / 设备传输结果。
 */
- (void)performDeviceAction:(TSDeviceAIBridgeAction)action sessionID:(nullable NSString *)sessionID
                  arguments:(NSDictionary<NSString *, id> *)arguments completion:(TSDeviceAICompletionBlock)completion;
/** @brief Admit an incoming request. @chinese 按连接独占规则受理原生请求。
 * @param coordination Native scene and route / 场景与路由。 @param sessionID Unique original ID / 唯一 ID。
 * @return YES when admitted, otherwise the caller must reject the device / 受理成功，否则平台负责原生拒绝。
 */
- (BOOL)receiveDeviceStartWithCoordination:(TSAIDeviceCoordination *)coordination sessionID:(NSString *)sessionID;
/** @brief Deliver device PCM. @chinese 交付设备 PCM。 @param pcm Decoded data / 解码数据。 @param sessionID Original ID / 原 ID。 */
- (void)receivePCM:(NSData *)pcm sessionID:(NSString *)sessionID;
/** @brief Mark end of input. @chinese 交付本轮输入结束。 @param sessionID Original ID / 原 ID。 */
- (void)receiveInputEndForSessionID:(NSString *)sessionID;
/** @brief Deliver a device control. @chinese 交付设备控制。 @param control Command / 控制。 @param sessionID Original ID / 原 ID。 */
- (void)receiveControl:(TSDeviceAIControl)control sessionID:(NSString *)sessionID;
/** @brief Deliver a preview request. @chinese 交付本版预览请求。 @param request Preview parameters / 预览参数。 @param sessionID Original ID / 原 ID。 */
- (void)receivePreview:(TSDeviceAIWatchFaceImageRequest *)request sessionID:(NSString *)sessionID;
/** @brief Deliver language metadata before its matching audio. @chinese 先于对应音频交付语言元数据。
 * @param source Source language / 源语言。 @param target Target language / 目标语言。 @param sessionID Original ID / 原 ID。
 */
- (void)receiveTranslationFrom:(NSString *)source to:(NSString *)target sessionID:(NSString *)sessionID;
/** @brief Close a session at the native boundary. @chinese 设备已终结该场景。
 * @param sessionID Original ID / 原 ID。 @param reason End reason / 结束原因。 @param error Native error / 设备错误。
 */
- (void)receiveEndForSessionID:(NSString *)sessionID reason:(TSDeviceAIEndReason)reason error:(nullable NSError *)error;
@end

NS_ASSUME_NONNULL_END
