//
//  TSMetaFileTransferGuard.h
//  TopStepBleMetaKit
//

#import <Foundation/Foundation.h>
#import "TSMetaFileSender.h"
@class TSMetaFileUploader;

NS_ASSUME_NONNULL_BEGIN

/** @brief Cross-protocol file admission guard. @chinese 新旧文件协议的原子准入保护。 */
@interface TSMetaFileTransferGuard : NSObject
/** @brief TP task for the current handoff. Access under the guard lock.
 * @chinese 当前预留 TP 上传器的弱引用，只在门闩锁内核验原事务后访问。 */
@property (nonatomic, weak, nullable) TSMetaFileUploader *reservedUploadTask;
/** @brief Timed out TP handoff awaiting its final acknowledgement.
 * @chinese 等待结束确认的超时 TP 事务，仅供同一 UUID 的会话观察。 */
@property (nonatomic, copy, nullable) NSUUID *timedOutUploadIdentifier;
/** @brief Active PB handoff, including preparation.
 * @chinese 当前 PB 预留事务，包含预检阶段。 */
@property (nonatomic, copy, readonly, nullable) NSUUID *activeReservedPBOperation;
/** @brief Match a current or recently completed PB handoff.
 * @chinese 查询指定 UUID 是否属于当前或最近已结束的 PB 预留事务。
 * @param identifier Handoff identity / 预留事务标识。
 * @return YES for the matching PB handoff / 匹配 PB 预留事务时返回 YES。 */
- (BOOL)isReservedPBOperation:(nullable NSUUID *)identifier;
/** @brief Match a current or recently completed TP handoff.
 * @chinese 查询指定 UUID 是否属于当前或最近已结束的 TP 预留事务。
 * @param identifier Handoff identity / 预留事务标识。
 * @return YES for the matching TP handoff / 匹配 TP 预留事务时返回 YES。 */
- (BOOL)isReservedUploadOperation:(nullable NSUUID *)identifier;
/** @brief Check if the TP uploader has claimed this registration.
 * @chinese 查询指定 TP 事务是否已交给上传器。
 * @param identifier Handoff identity / 预留事务标识。
 * @return YES if claimed / 已认领时返回 YES。 */
- (BOOL)isClaimedUploadOperation:(nullable NSUUID *)identifier;
/** @brief Read the cleanup result after the file reservation has been released.
 * @chinese 读取同一连接最近一次已释放的预留事务的设备清场结论。
 * @param identifier Handoff identity / 预留事务标识。
 * @return Confirmed cleanliness, or nil while active or unmatched / 清场结果，未结束或不匹配时为 nil。 */
- (nullable NSNumber *)cleanupResultForReservedOperation:(nullable NSUUID *)identifier;
/** @brief Retire a reserved PB transfer after both its command and cancel reply timed out.
 * @chinese 仅释放文件命令和取消应答都超时的 PB 预留，不将取消记录为成功。
 * @param identifier Original PB handoff / 原 PB 预留标识。
 * @return YES if the same reservation was retired / 成功释放原预留时返回 YES。 */
- (BOOL)finishReservedPBAfterCancelTimeout:(NSUUID *)identifier;
/** @brief Check whether a new PB header may start a transfer after a missing cancel reply.
 * @chinese 查询原 PB 预留取消无应答后，是否允许以新文件头重新开始。
 * @param identifier Original PB handoff / 原 PB 预留标识。
 * @return YES only for that retired reservation on this connection / 仅匹配同一连接的已释放事务。 */
- (BOOL)allowsPBRestartAfterCancelTimeout:(NSUUID *)identifier;
/** @brief Check for an unclaimed TP registration. @chinese 核对原连接尚未交给上传器的 TP 文件登记。
 * @param identifier Operation identity / 操作标识。
 * @param generation Captured connection generation / 捕获的连接代次。
 * @return Whether the reservation can be claimed / 该登记是否可被接收。 */
- (BOOL)canClaimUploadOperation:(NSUUID *)identifier generation:(NSUInteger)generation;
/** @brief Transfer a reservation to one sender. @chinese 将预留的 TP 登记交给唯一上传器。
 * @param identifier Operation identity / 登记标识。
 * @param generation Connection generation / 连接代次。
 * @return Whether this sender acquired the reservation / 是否取得发送权。 */
- (BOOL)claimUploadOperation:(NSUUID *)identifier generation:(NSUInteger)generation;
/** @brief Shared guard. @chinese 获取唯一门闩。 @return Shared instance / 唯一实例。 */
+ (instancetype)sharedInstance;
/** @brief Register a legacy transaction. @chinese 登记旧协议事务，不改变旧协议之间的准入。
 * @param generation Current connection generation / 当前连接代次。
 * @param error Admission error / 准入错误。
 * @return Operation identifier or nil / 操作标识或nil。
 */
- (nullable NSUUID *)beginPBForGeneration:(NSUInteger)generation error:(NSError * _Nullable * _Nullable)error;
/** @brief Acquire upload exclusivity. @chinese 为新协议准备及发送取得独占。
 * @param generation Current connection generation / 当前连接代次。
 * @param error Admission error / 准入错误。
 * @return Operation identifier or nil / 操作标识或nil。
 */
- (nullable NSUUID *)beginUploadForGeneration:(NSUInteger)generation error:(NSError * _Nullable * _Nullable)error;
/** @brief Close exactly one registration. @chinese 仅关闭指定登记；未确认清场时保留对应协议的隔离标记。
 * @param identifier Registered operation / 已登记操作。
 * @param clean Whether device state is known clean / 是否确认设备事务已清场。
 */
- (void)finishOperation:(nullable NSUUID *)identifier deviceStateKnownClean:(BOOL)clean;
/** @brief Check registration validity. @chinese 检查登记是否仍属于当前连接。
 * @param identifier Registered operation / 已登记操作。
 * @return YES for a live registration / 登记仍有效返回YES。
 */
- (BOOL)isOperationActive:(nullable NSUUID *)identifier;
/** @brief Advance the connection boundary. @chinese 更新连接代次并使旧登记及隔离信息失效。
 * @param generation New connection generation / 新连接代次。
 */
- (void)invalidateForConnectionGeneration:(NSUInteger)generation;

/**
 * @brief Acquire a neutral realtime transport lease
 * @chinese 取得中立的实时传输租约
 *
 * @param owner
 * EN: Unique logical operation owner; use a new value for every session.
 * CN: 逻辑操作的唯一所有者，每次会话必须使用新值。
 *
 * @param generation
 * EN: Current physical connection generation.
 * CN: 当前物理连接代次。
 *
 * @param error
 * EN: Receives a stale connection or admission error when acquisition fails.
 * CN: 获取失败时返回连接失效或准入错误。
 *
 * @return
 * EN: New lease identity, or nil if any file/realtime transaction or dirty state conflicts.
 * CN: 新租约标识；与文件、实时事务或未确认清场状态冲突时返回 nil。
 *
 * @discussion
 * [EN]: This guard never calls the request manager or waits on another queue.
 * [CN]: 此门闩不回调请求管理器，也不等待其他队列。
 */
- (nullable NSUUID *)beginRealtimeForOwner:(NSString *)owner
                              generation:(NSUInteger)generation
                                   error:(NSError * _Nullable * _Nullable)error;

/** @brief Admit a realtime session alongside the specified PB reservation.
 * @chinese 允许实时会话与指定的 PB 预留事务并存。
 * @param owner Session owner / 会话所有者。
 * @param generation Physical connection generation / 物理连接代次。
 * @param fileOperation Permitted reservation, or nil for exclusive admission / 可并行的登记，nil 表示独占。
 * @param error Admission error / 准入错误。
 * @return Realtime lease / 实时租约。 */
- (nullable NSUUID *)beginRealtimeForOwner:(NSString *)owner generation:(NSUInteger)generation
                        sharingPBOperation:(nullable NSUUID *)fileOperation error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Validate the exact realtime lease and physical generation
 * @chinese 核验原实时租约及其物理代次
 *
 * @param identifier
 * EN: Original lease identity.
 * CN: 原租约标识。
 *
 * @param owner
 * EN: Original logical owner.
 * CN: 原逻辑所有者。
 *
 * @param generation
 * EN: Original physical generation.
 * CN: 原物理连接代次。
 *
 * @return
 * EN: YES only while all three values match the active realtime lease.
 * CN: 三项均匹配当前实时租约时返回 YES。
 */
- (BOOL)isRealtimeOperationActive:(nullable NSUUID *)identifier
                           owner:(NSString *)owner
                      generation:(NSUInteger)generation;

/**
 * @brief Release only the captured realtime lease
 * @chinese 仅释放捕获的原实时租约
 *
 * @param identifier
 * EN: Original lease identity; a stale identity has no effect.
 * CN: 原租约标识；过期标识不产生副作用。
 *
 * @param clean
 * EN: Firmware barrier evidence; local write drain alone is insufficient.
 * CN: 固件清场屏障的证据；仅本地发送排空不足以证明清场。
 *
 * @discussion
 * [EN]: An unclean release blocks both file and realtime admission until a newer connection generation.
 * [CN]: 未确认清场的释放会阻止文件及实时准入，直至更新的物理连接代次。
 */
- (void)finishRealtimeOperation:(nullable NSUUID *)identifier deviceStateKnownClean:(BOOL)clean;

/**
 * @brief Atomically convert a realtime lease into an exclusive file registration
 * @chinese 将实时租约原子转换为独占的文件登记
 *
 * @param identifier
 * EN: Active realtime lease identity after its audio requests have drained.
 * CN: 音频请求已经排空后的有效实时租约标识。
 *
 * @param upload
 * EN: YES selects TP upload; NO selects PB.
 * CN: YES 选择 TP 上传，NO 选择 PB。
 *
 * @param error
 * EN: Receives the admission error for an inactive lease.
 * CN: 租约无效时返回准入错误。
 *
 * @return
 * EN: File identity to finish with finishOperation:deviceStateKnownClean:, or nil.
 * CN: 交由 finishOperation:deviceStateKnownClean: 释放的文件标识，失败为 nil。
 *
 * @discussion
 * [EN]: Reservation remains exclusive until the returned file registration finishes; no sender is started.
 * [CN]: 返回的文件登记结束前持续独占；本方法不启动文件发送器。
 */
- (nullable NSUUID *)convertRealtimeOperation:(NSUUID *)identifier
                                   toUpload:(BOOL)upload
                                      error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Reclaim a completed file reservation as a realtime lease
 * @chinese 将已完成的文件登记回收为实时租约
 * @param identifier EN: Reserved file operation. CN: 已登记的文件事务。
 * @param owner EN: Original realtime owner. CN: 原实时所有者。
 * @param generation EN: Original connection generation. CN: 原连接代次。
 * @param error EN: Reclaim error. CN: 回收错误。
 * @return New realtime lease or nil / 新实时租约或nil。
 */
- (nullable NSUUID *)reclaimFileOperationToRealtime:(NSUUID *)identifier
                                               owner:(NSString *)owner
                                         generation:(NSUInteger)generation
                                              error:(NSError * _Nullable * _Nullable)error;
@end

/** @brief Private cancellation observation. @chinese 旧发送器取消清场的内部观察入口。 */
@interface TSMetaFileSender (FileTransferGuard)
/** @brief Bind a PB preparation token to the original reservation.
 * @chinese 为原 PB 预留事务绑定本次预检令牌。
 * @param identifier Reserved operation or nil / 预留事务标识，普通 PB 为 nil。
 * @return Preparation token / 预检令牌。 */
- (NSInteger)beginPrepareTokenForReservation:(nullable NSUUID *)identifier;
/** @brief Verify that a preparation token belongs to a specific handoff.
 * @chinese 同时校验原预检令牌与预留 UUID。
 * @param token Preparation token / 预检令牌。
 * @param identifier Original handoff / 原预留事务标识。
 * @return YES for the matching owner / 完全匹配时返回 YES。 */
- (BOOL)ownsPrepareToken:(NSInteger)token reservation:(NSUUID *)identifier;
/** @brief Cancel only the specified PB handoff, or observe its terminal result.
 * @chinese 仅取消指定 PB 预留事务，未发送或已结束时返回该事务的清场结论。
 * @param identifier Original file operation / 原文件事务标识。
 * @param completion Receives the cleanup result after release / 释放登记后收到设备清场结论。
 * @return YES if the PB handoff matched / 匹配 PB 预留事务时返回 YES。 */
- (BOOL)cancelReservedPBOperation:(nullable NSUUID *)identifier completion:(nullable void (^)(BOOL clean))completion;
/** @brief Active pre-admitted PB dial installation.
 * @chinese 正在安装的预留 PB 表盘事务。 */
@property (atomic, copy, readonly, nullable) NSUUID *activeDialOperation;
/**
 * @brief Current legacy sender registration identity
 * @chinese 旧发送器当前的文件准入登记标识
 *
 * @discussion
 * [EN]: Copied UUID assigned when PB admission succeeds; nil before registration
 *       or after that registration is released. Cancellation captures this value
 *       before its asynchronous device acknowledgement so a late result cannot
 *       release a later task's registration. It is not a file id or connection id.
 * [CN]: PB 准入成功时保存的 UUID；登记前或释放该登记后为 nil。取消门面须在等待
 *       设备异步应答前捕获此值，防止迟到结果释放后续任务的登记；它不是文件或连接编号。
 */
@property (atomic, copy, readonly, nullable) NSUUID *fileTransferOperationIdentifier;
/**
 * @brief Observe the cancellation of a reserved PB operation.
 * @chinese 查询指定 PB 事务是否在等待取消应答，可同时登记取消结果回调。
 * @param identifier Original operation / 原文件事务标识。
 * @param completion Optional callback for the cancellation result / 可选的取消结果回调。
 * @return YES if this operation is pending and the callback was accepted / 该事务仍在等待时返回 YES。
 */
- (BOOL)observeReservedCancellationForOperation:(nullable NSUUID *)identifier
                                    completion:(nullable TSMetaCompletionBlock)completion;
/**
 * @brief Check for a pending cancellation or a recently retryable timeout.
 * @chinese 识别尚在取消或已可重试的超时任务，供上层接续新会话。
 * @param identifier Original operation / 原文件事务标识。
 * @return YES for the matching pending or retryable operation / 仅匹配待取消或可重试的事务时返回 YES。
 */
- (BOOL)isRecoveringFromTimeoutForOperation:(nullable NSUUID *)identifier;
/** @brief Complete captured cancellation registration. @chinese 关闭取消前捕获的登记，不影响后来任务。
 * @param identifier Captured identity / 取消前捕获的身份。
 * @param clean Parsed device acknowledgement / 已解析的设备清场结果。
 */
- (void)finishCancellationForOperation:(nullable NSUUID *)identifier deviceStateKnownClean:(BOOL)clean;
@end

NS_ASSUME_NONNULL_END
