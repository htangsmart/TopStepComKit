//
//  TSDeviceAIBridgeIntegration.h
//  TopStepInterfaceKit
//

#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

@protocol TSAIBridgeInterface;
@protocol TSAIBridgeDelegate;
@class TSAIDeviceCoordination;
@class TSAIDeviceStatusInfoModel;

/**
 * @brief Connection-lifetime operations used by platform and SDK integrations.
 * @chinese 供设备平台与门面控制连接生命周期的协议。
 */
@protocol TSDeviceAIBridgeLifecycle <NSObject>

/**
 * @brief Permanently retire the bridge and settle outstanding sessions and commands.
 * @chinese 永久停用桥及其 ID，结束活动交互并结清在途命令。
 *
 * @param reason
 * EN: The cause of retirement, such as disconnection or a platform switch.
 * CN: 使桥退役的原因，例如断连或切换底层平台。
 *
 * @param completion
 * EN: Receives the cleanup result once. Concurrent retirement calls wait for the same cleanup.
 * CN: 清理后回调一次。重复请求等待同一次清理及其结果。
 */
- (void)retireWithReason:(TSDeviceAIEndReason)reason
              completion:(TSDeviceAICompletionBlock)completion;

@end

/** @brief Device facts and hardware authentication for official integrations.
 * @chinese 提供设备真实身份及原生鉴权，仅由具备该能力的平台实现。
 */
@protocol TSDeviceAIHardwareProviding <NSObject>
@optional
/** @brief Physical MAC. @chinese 当前设备真实 MAC。 @return MAC or nil / MAC 或空。 */
- (nullable NSString *)ts_deviceIdentifier;
/** @brief Native device name. @chinese 原生设备名称。 @return Name or nil / 名称或空。 */
- (nullable NSString *)ts_deviceDisplayName;
/** @brief Product category. @chinese 设备类别。 @return Category or nil / 类别或空。 */
- (nullable NSString *)ts_deviceProductCategory;
/** @brief Device authorization facts. @chinese 原生鉴权参数。 @return Native parameters / 原生参数。 */
- (nullable NSDictionary<NSString *, id> *)ts_deviceAuthenticationParameters;
/** @brief Identify a managed hardware service. @chinese 查询原生服务。 @param serviceIdentifier Service / 服务。 @return Support / 支持情况。 */
- (BOOL)ts_managesAuthenticationService:(NSString *)serviceIdentifier;
/** @brief Check verified system output. @chinese 查询已核实的系统输出。 @return Verified / 已核实。 */
- (BOOL)ts_usesVerifiedHostA2DPForCurrentChat;
/** @brief Check the current device chat without requesting another acceptance.
 * @chinese 查询本轮设备对话的能力，接听中和已接听均不重复发起接听。
 * @param coordination Original device request / 设备发起的原协同对象。
 * @return YES while this chat is supported on the same connection. / 原连接仍支持本轮对话时返回 YES。
 */
- (BOOL)ts_isCurrentDeviceChatWithCoordination:(TSAIDeviceCoordination *)coordination;
/** @brief Whether the active device route provides hardware echo cancellation.
 * @chinese 查询当前连接与音频通道是否提供设备侧回声消除。 @return Current capability / 当前能力。
 */
- (BOOL)ts_hasDeviceEchoCancellation;
/** @brief Whether the current case can report its companion earbuds.
 * @chinese 查询当前充电仓能否读取配套耳机的状态。 @return Current capability / 当前能力。
 */
- (BOOL)ts_canReportEarbudsStatus;
@end

#pragma mark - 录音协同

/**
 * @brief How to handle one incoming recording request before admitting a session.
 * @chinese 设备录音请求在分配会话标识前的处理方式。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIRecordingDisposition) {
    /** @brief Discard this request without replay. @chinese 放弃本次请求，后续不再重试。 */
    TSDeviceAIRecordingDispositionReject = 0,
    /** @brief Wait for a listener without capturing audio. @chinese 空闲等待监听就绪，期间不采音。 */
    TSDeviceAIRecordingDispositionDefer,
    /** @brief Offer the request for acceptance or rejection. @chinese 交付请求，仍须由接收方接受或拒绝。 */
    TSDeviceAIRecordingDispositionOffer,
};

/**
 * @brief Optional recording operations for SDKs using a scoped bridge claim.
 * @chinese 使用认领标识的 SDK 可选录音操作。
 * @discussion
 * [EN]: Check for reserve, start and release together before reserving. Otherwise use the regular start API.
 * Releasing a claim invalidates its reservations. A stale claim or reservation fails with TSDeviceAIErrorSessionExpired.
 * [CN]: 预占、启动和释放三个方法均可用时才启用预占，否则沿用普通启动接口。
 * 认领解除后其预占自动失效。使用过期认领或预占凭证操作时返回 TSDeviceAIErrorSessionExpired，不影响后续录音。
 */
@protocol TSDeviceAIRecordingIntegration <NSObject>
@optional

/**
 * @brief Reserve input for one App recording before route preparation, without starting capture.
 * @chinese 准备音频路由前为一次 App 录音预占输入通道，暂不开麦。
 * @param coordination Immutable App recording scene and route / 本次 App 录音的不可变场景和路由。
 * @param claimID Current bridge claim / 本次桥认领标识。
 * @param error Optional reason for refusal / 可选的预占失败原因。
 * @return A single-use reservation, or nil on refusal. No session ID is issued yet. / 一次性预占凭证，失败返回空，此时尚未分配会话标识。
 */
- (nullable NSUUID *)ts_reserveRecordingWithCoordination:(TSAIDeviceCoordination *)coordination
                                               forClaim:(NSUUID *)claimID
                                                  error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Start with the reserved coordination. A matching reservation is consumed even on failure.
 * @chinese 按原场景和路由启动。匹配的预占凭证即使启动失败也会失效，失败时不得另发普通启动请求。
 * @param reservationID Original recording reservation / 原录音预占凭证。
 * @param claimID Claim that reserved the input / 发起预占的认领标识。
 * @param completion One asynchronous result on the bridge queue, before PCM on success / 原桥队列异步回调一次，成功回执先于音频。
 * @return The session ID to use for all subsequent operations, or nil if refused. / 受理后使用返回的会话标识操作，未受理返回空。
 */
- (nullable NSString *)ts_startReservedRecording:(NSUUID *)reservationID
                                       forClaim:(NSUUID *)claimID
                                     completion:(TSDeviceAIStartCompletionBlock)completion;

/**
 * @brief Release only an unconsumed reservation without opening or stopping the microphone.
 * @chinese 仅归还尚未启动的预占，不开关麦，也不产生会话结束事件。
 * @param reservationID Original recording reservation / 原录音预占凭证。
 * @param claimID Claim that reserved the input / 发起预占的认领标识。
 * @param error Optional reason for refusal / 可选的释放失败原因。
 * @return YES if the matching reservation was released. / 原预占释放成功返回 YES。
 */
- (BOOL)ts_releaseRecordingReservation:(NSUUID *)reservationID
                              forClaim:(NSUUID *)claimID
                                 error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Recheck a deferred request after listener registration. Never replay a consumed or expired request.
 * @chinese 监听就绪后重新检查原连接暂存的请求，已处理、撤回或过期的请求不再交付。
 * @param claimID Current bridge claim / 本次桥认领标识。
 */
- (void)ts_retryPendingRecordingForClaim:(NSUUID *)claimID;
@end

/**
 * @brief Optional SDK callbacks on the original bridge delegate for recording admission and control.
 * @chinese 原桥代理可选实现的录音准入与控制回调。
 * @discussion
 * [EN]: Without these callbacks the existing delegate flow applies. Deliver events in order on the bridge
 * queue for the original claim, even before start completes. A stop or interruption does not confirm closure.
 * [CN]: 未实现时沿用现有代理流程。事件按原认领在桥队列依次交付，启动完成前也可收到。
 * 停止意图和中断均不代表已关麦，输入结束与会话终态仍由原代理回调交付。
 */
@protocol TSDeviceAIRecordingObserver <NSObject>
@optional

/**
 * @brief Check readiness synchronously without waiting for other queues or device I/O.
 * @chinese 同步判断是否可交付录音请求，不等待其他队列或设备响应。
 * @param bridge Originating bridge / 原设备桥。
 * @param claimID Current bridge claim / 本次桥认领标识。
 * @return Reject, defer only if retry is supported, or offer once. / 拒绝、等待监听或交付一次。仅支持重试时可暂存。
 */
- (TSDeviceAIRecordingDisposition)aiBridge:(id<TSAIBridgeInterface>)bridge
             recordingDispositionForClaim:(NSUUID *)claimID;

/**
 * @brief A device stop withdrew a reservation before a session ID was issued.
 * @chinese 设备在分配会话标识前撤回了预占，停止准备，原凭证已失效。
 * @param bridge Originating bridge / 原设备桥。
 * @param reservationID Withdrawn reservation / 已撤回的预占凭证。
 * @param claimID Original bridge claim / 原认领标识。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge
    didWithdrawRecordingReservation:(NSUUID *)reservationID
                          forClaim:(NSUUID *)claimID;

/**
 * @brief Withdraw a pending start or request a normal stop that preserves the last input frames.
 * @chinese 设备请求撤回尚未完成的启动，或正常停止已启动的录音并保留尾帧。
 * @param bridge Originating bridge / 原设备桥。
 * @param sessionID Original pending or active recording ID / 待启动或已启动的原录音会话标识。
 * @param claimID Original bridge claim / 原认领标识。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge
    didRequestRecordingStopForSessionID:(NSString *)sessionID
                               forClaim:(NSUUID *)claimID;

/**
 * @brief Interrupt local processing of the original input while device closure is pending.
 * @chinese 设备关麦尚未确认时，中断原录音的本地处理，保留原会话占用。
 * @param bridge Originating bridge / 原设备桥。
 * @param sessionID Original recording ID / 原录音会话标识。
 * @param claimID Original bridge claim / 原认领标识。
 * @param error Cause of input failure / 输入中断原因。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge
    didInterruptRecordingForSessionID:(NSString *)sessionID
                             forClaim:(NSUUID *)claimID
                                error:(NSError *)error;
@end

#pragma mark - 表盘预览交接

/**
 * @brief Optional handoff from a device watch-face preview to an App session.
 * @chinese 设备表盘预览向 App 会话交接的可选能力。
 */
@protocol TSDeviceAIWatchFacePreviewIntegration <NSObject>
@optional
/**
 * @brief Atomically claim the delivered preview while it awaits installation confirmation.
 * @chinese 仅在预览已交付且等待安装确认时认领该版本，接替和确认安装只能有一方成功。
 * @discussion
 * [EN]: Decide synchronously without waiting for callbacks or device I/O. Start the replacement separately
 * only after successful cleanup and the original session's terminal event. If unsupported, keep the current session.
 * [CN]: 同步裁决，不等待回调或设备响应。清理成功且收到原会话终态后，调用方才可另行启动新会话。
 * 未实现该能力时保留原会话。
 * @param sessionID Original preview session / 原预览会话标识。
 * @param revision Latest successfully delivered, nonzero revision / 最近成功交付的非零预览版本。
 * @param coordination Proposed non-watch-face App scene and route / App 拟启动的非表盘场景及路由。
 * @param claimID Original bridge claim / 原认领标识。
 * @param completion One asynchronous cleanup result or refusal error on the bridge queue / 原桥队列异步回调一次清理结果或拒绝原因。
 * @return YES if cleanup was claimed. NO leaves the original session unchanged. / 成功认领清理返回 YES，拒绝时原会话不变。
 */
- (BOOL)ts_retireWatchFacePreviewForSessionID:(NSString *)sessionID
                                     revision:(NSUInteger)revision
                      replacementCoordination:(TSAIDeviceCoordination *)coordination
                                     forClaim:(NSUUID *)claimID
                                   completion:(TSDeviceAICompletionBlock)completion;
@end

#pragma mark - 连接退役

/** @brief Observe the original connection retiring even when no session is active. @chinese 接收原桥退役事件，包括空闲断连。 */
@protocol TSDeviceAIBridgeConnectionObserver <NSObject>
/** @brief Original bridge retired. @chinese 原连接已退役。 @param bridge Original bridge / 原桥。 @param reason Cause / 原因。 */
- (void)aiBridgeDidRetire:(id<TSAIBridgeInterface>)bridge reason:(TSDeviceAIEndReason)reason;
@end

NS_ASSUME_NONNULL_END
