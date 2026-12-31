#import <Foundation/Foundation.h>
#import "TSAIWatchFaceObservation.h"
#import "TSAIWatchFaceSnapshot+Internal.h"

NS_ASSUME_NONNULL_BEGIN

@protocol TSPeripheralDialInterface;
@class TSDialInstallOptions;

/**
 * @brief Create a watch face error without exposing user input.
 * @chinese 创建不包含用户输入的表盘错误。
 *
 * @param code
 * EN: Watch face error code. Unrecognized values map to Unknown.
 * CN: 表盘错误码，未识别的值映射为 Unknown。
 *
 * @param cause
 * EN: Optional cause from which only a safe domain and numeric code may be retained.
 * CN: 可选原因，至多保留可安全公开的错误域与数字错误码。
 *
 * @return
 * EN: A watch face error with a fixed description and any sanitized cause.
 * CN: 含固定描述和可用脱敏原因的表盘错误。
 */
FOUNDATION_EXPORT NSError *TSAIWatchFaceErrorMake(TSAIWatchFaceErrorCode code, NSError * _Nullable cause);

/**
 * @brief Map a recognized cause to an AI watch face error.
 * @chinese 将可识别的错误原因转换为 AI 表盘错误。
 *
 * @param cause
 * EN: Error to inspect, or nil when no cause is available.
 * CN: 待检查的错误，没有可用原因时传 nil。
 *
 * @return
 * EN: The corresponding sanitized error, or an Unknown error if no recognized cause is found.
 * CN: 映射后的脱敏错误，找不到可识别的原因时返回 Unknown 错误。
 */
FOUNDATION_EXPORT NSError *TSAIWatchFaceMapError(NSError * _Nullable cause);

/**
 * @brief Route a confirmation to the request that owns the preview.
 * @chinese 将确认请求交给当前预览所属的表盘任务处理。
 */
@protocol TSAIWatchFaceRouting <NSObject>

/**
 * @brief Decide whether to accept a preview on the original request queue.
 * @chinese 在原请求队列上决定是否接受预览确认。
 *
 * @param imageID
 * EN: Identifier of the preview version being confirmed.
 * CN: 待确认的预览图版本标识。
 *
 * @param scopeID
 * EN: Device binding in effect when the command was submitted.
 * CN: 提交命令时的设备绑定标识。
 *
 * @param completion
 * EN: Called once on the processing queue with acceptance and any error. Only acceptance publishes a preparation snapshot first.
 * CN: 在处理队列回调一次，给出是否受理及错误。受理时先发布准备快照，拒绝时仅返回命令结果。
 */
- (void)confirmImageID:(NSString *)imageID scopeID:(NSString *)scopeID
    completion:(void (^)(BOOL accepted, NSError * _Nullable error))completion;
@end

/**
 * @brief Notify subscribers before a device binding ends.
 * @chinese 在设备绑定结束前通知订阅方。
 */
@protocol TSAIWatchFaceScopeLifecycle <NSObject>

/**
 * @brief Invalidate the previous binding and its subscriptions.
 * @chinese 使原绑定及其订阅失效。
 *
 * @param reason
 * EN: Reason the previous binding is no longer valid.
 * CN: 原绑定的失效原因。
 */
- (void)invalidateWatchFaceScopeWithReason:(TSAIWatchFaceInvalidationReason)reason;
@end

/**
 * @brief Share snapshots and deliver updates in order on the main thread for a single device binding.
 * @chinese 在同一设备绑定下共享和读取快照，并在主线程按序交付更新。
 */
@interface TSAIWatchFaceStore : NSObject

/**
 * @brief Coordinator that owns the original request and handles confirmation.
 * @chinese 持有原始请求并处理确认的协调器。
 */
@property (atomic, weak, nullable) id<TSAIWatchFaceRouting> router;

/**
 * @brief Binding identifier retained across temporary disconnections.
 * @chinese 临时断连后仍保留的设备绑定标识。
 */
@property (atomic, copy, readonly, nullable) NSString *scopeID;

/**
 * @brief Identifier of the active connection, or nil while disconnected.
 * @chinese 当前连接标识，断开连接时为 nil。
 */
@property (atomic, copy, readonly, nullable) NSString *connectionID;

/**
 * @brief Snapshot sequence number that increases within the current binding.
 * @chinese 当前绑定范围内递增的快照序号。
 */
@property (atomic, assign, readonly) uint64_t sequence;

/**
 * @brief Latest visible snapshot, or nil while the connection is unavailable.
 * @chinese 当前可读取的最新快照，连接不可用时为 nil。
 */
@property (atomic, strong, readonly, nullable) TSAIWatchFaceSnapshot *latestSnapshot;

/**
 * @brief Whether an independent image installation currently owns the watch face task.
 * @chinese 独立图片安装任务是否正在占用表盘安装通道。
 */
@property (nonatomic, assign, readonly) BOOL independentInstallationActive;

/**
 * @brief Activate or restore a connection for a verified device and user.
 * @chinese 根据已验证的设备和用户激活或恢复连接。
 *
 * @param deviceID
 * EN: Verified device identifier. An empty identifier suspends the current connection.
 * CN: 已确认的设备标识，传入空值会暂停当前连接。
 *
 * @param userID
 * EN: Verified user identifier for the binding. A different user invalidates the previous binding.
 * CN: 已确认的绑定用户标识，切换用户会使原绑定失效。
 */
- (void)activateDeviceID:(NSString *)deviceID bindingUserID:(NSString *)userID;

/**
 * @brief Activate a connection for a known binding.
 * @chinese 为指定绑定激活连接。
 *
 * @param scopeID
 * EN: Nonempty binding identifier. Reusing the same binding preserves subscriptions.
 * CN: 非空绑定标识，恢复同一绑定时保留订阅。
 *
 * @param connectionID
 * EN: Nonempty connection identifier. Repeating the active identifier does not publish another snapshot.
 * CN: 非空连接标识，重复传入当前连接标识不会再次发布快照。
 */
- (void)activateScope:(NSString *)scopeID connectionID:(NSString *)connectionID;

/**
 * @brief Suspend the matching connection while retaining subscriptions and a terminal summary.
 * @chinese 暂停匹配的连接，保留订阅和终态摘要。
 *
 * @param connectionID
 * EN: Connection to suspend. A nil or stale identifier has no effect.
 * CN: 待暂停的连接标识，传 nil 或过期标识时忽略。
 */
- (void)suspendConnection:(nullable NSString *)connectionID;

/**
 * @brief Clear the current binding and notify its remaining subscribers.
 * @chinese 清除当前绑定并通知仍然有效的订阅方。
 *
 * @param reason
 * EN: Invalidation reason delivered asynchronously on the main thread.
 * CN: 在主线程异步交付的订阅失效原因。
 */
- (void)invalidateScopeWithReason:(TSAIWatchFaceInvalidationReason)reason;

/**
 * @brief Record an installation outcome before result synchronization without publishing a snapshot.
 * @chinese 在结果同步前记录安装结果，供断连时使用，不额外发布快照。
 *
 * @param sessionID
 * EN: Identifier of the active installation session.
 * CN: 当前安装会话标识。
 *
 * @param scopeID
 * EN: Binding associated with the session.
 * CN: 会话所属的绑定标识。
 *
 * @param connectionID
 * EN: Connection associated with the session.
 * CN: 会话所属的连接标识。
 *
 * @param outcome
 * EN: Known installation outcome, or Unknown when it cannot be verified.
 * CN: 已知的安装结果，无法核实时为 Unknown。
 */
- (void)recordSessionID:(NSString *)sessionID scopeID:(NSString *)scopeID connectionID:(NSString *)connectionID
    outcome:(TSAIWatchFaceInstallOutcome)outcome;

/**
 * @brief Commit an immutable snapshot for the current binding and connection.
 * @chinese 为当前绑定和连接提交不可变快照。
 *
 * @param scopeID
 * EN: Binding on which the request began.
 * CN: 发起请求时的绑定标识。
 *
 * @param connectionID
 * EN: Connection on which the request began.
 * CN: 发起请求时的连接标识。
 *
 * @param builder
 * EN: Builds a snapshot using the supplied next sequence number. Do not call client code from this block.
 * CN: 使用传入的下一序号构造快照，禁止在此回调中调用接入方代码。
 *
 * @param afterDelivery
 * EN: Optional block queued once on the main thread after snapshot deliveries, even for a rejected update.
 * CN: 可选回调，在快照交付任务之后加入主队列执行一次，即使快照未被接收也会执行。
 *
 * @return
 * EN: YES if the snapshot was accepted and stored, or NO for a stale connection or invalid update.
 * CN: 快照已接收并保存时返回 YES，连接已过期或更新无效时返回 NO。
 */
- (BOOL)publishInScope:(NSString *)scopeID connectionID:(NSString *)connectionID
    builder:(TSAIWatchFaceSnapshot *(^)(uint64_t sequence))builder
    afterDelivery:(nullable void (^)(void))afterDelivery;

/**
 * @brief Register an independent observer for the current binding.
 * @chinese 为当前绑定注册独立观察者。
 *
 * @param handler
 * EN: Receives the current snapshot when available and subsequent updates in order on the main thread.
 * CN: 在主线程按序接收可用的当前快照及后续更新。
 *
 * @param invalidated
 * EN: Receives the reason when the SDK invalidates this subscription. Explicit cancellation does not trigger it.
 * CN: SDK 主动作废订阅时接收失效原因，主动注销不会触发。
 *
 * @return
 * EN: A subscription token the caller must retain to continue receiving updates.
 * CN: 订阅凭据，调用方须强引用该凭据才能持续接收更新。
 */
- (id<TSAIWatchFaceObservation>)observeAIWatchFace:(void (^)(TSAIWatchFaceSnapshot *snapshot))handler
    invalidated:(void (^)(TSAIWatchFaceInvalidationReason reason))invalidated;

/**
 * @brief Read the current snapshot synchronously without advancing its sequence.
 * @chinese 同步读取当前快照，读取时保持序号不变。
 *
 * @return
 * EN: The latest snapshot, or nil if the device is not ready.
 * CN: 最新快照，设备未就绪时返回 nil。
 */
- (nullable TSAIWatchFaceSnapshot *)currentAIWatchFaceSnapshot;

/**
 * @brief Submit a confirmation to the coordinator that owns the preview.
 * @chinese 将预览确认请求交给原任务的协调器。
 *
 * @param imageID
 * EN: Nonempty identifier of the preview the user actually saw.
 * CN: 用户实际看到的预览图版本标识，不能为空。
 *
 * @param completion
 * EN: Called once on the main thread with YES and nil or NO and an error. Snapshots report installation results.
 * CN: 在主线程回调一次，受理时返回 YES 和 nil，拒绝时返回 NO 和错误。安装结果由快照报告。
 */
- (void)confirmAIWatchFaceWithImageID:(NSString *)imageID
    completion:(void (^)(BOOL accepted, NSError * _Nullable error))completion;

/**
 * @brief Request a separate installation for an image selected in the app.
 * @chinese 为 App 选择的图片单独申请安装。
 *
 * @param image
 * EN: Decodable still image used as the watch face background.
 * CN: 用作表盘背景的可解码静态图片。
 *
 * @param options
 * EN: Installation options, or nil for the default slot selection policy.
 * CN: 安装选项，传 nil 使用默认选位策略。
 *
 * @param dial
 * EN: Watch face interface for the current connection.
 * CN: 当前连接的表盘接口。
 *
 * @param completion
 * EN: Main-thread callback with the new session ID before the first preparation snapshot, or nil and an error on rejection.
 * CN: 主线程回调，受理时在首份准备快照前返回新会话标识，拒绝时返回 nil 和错误。
 */
- (void)installImage:(UIImage *)image options:(nullable TSDialInstallOptions *)options
    dial:(id<TSPeripheralDialInterface>)dial
    completion:(void (^)(NSString * _Nullable sessionID, NSError * _Nullable error))completion;
@end

NS_ASSUME_NONNULL_END
