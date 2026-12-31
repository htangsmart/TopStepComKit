//
//  TSNpkBleConnect+Internal.h
//  TopStepNewPlatformKit
//
//  Created by Codex on 2026/10/27.
//

#import "TSNpkBleConnect.h"
#import "TSNpkReconnectCoordinator.h"

@class CBPeripheral;
@class TSMetaPeripheralInfo;

NS_ASSUME_NONNULL_BEGIN

/** @brief Internal entry for history-driven connections.
 *  @chinese 标记由历史记录触发的连接，避免自动请求解除本轮绑定失败的限制。 */
@protocol TSNpkHistoryConnecting <NSObject>
/** @brief Submit a saved connection.
 *  @chinese 提交历史连接请求。
 *  @param peripheral Saved target / 历史目标
 *  @param param Saved parameters / 历史参数
 *  @param identifier Saved system UUID for policy checks only / 仅用于重连策略校验的历史系统 UUID
 *  @param completion Result / 连接结果 */
- (void)connectFromHistory:(TSPeripheral *)peripheral param:(TSPeripheralConnectParam *)param
                identifier:(nullable NSUUID *)identifier completion:(TSCompletionBlock)completion;
@end

/** @brief Process-local policy after watch cancellation or a binding confirmation timeout.
 *  @chinese 手表取消或绑定确认等待超时后的进程内重连策略。 */
@interface TSNpkReconnectCoordinator ()
/** @brief Suspend automatic attempts for this process.
 *  @chinese 在本进程暂停对应历史记录的自动连接。
 *  @param userId User / 用户
 *  @param macAddress Device address / 设备地址 */
- (void)suppressReconnectForUser:(NSString *)userId macAddress:(NSString *)macAddress;

/** @brief Read the active restriction for this target.
 *  @chinese 读取该目标当前的重连限制。
 *  @param userId User / 用户
 *  @param macAddress Device address / 设备地址
 *  @return Version or nil / 限制版本，无限制时为空 */
- (nullable NSUUID *)cancellationForUser:(NSString *)userId macAddress:(NSString *)macAddress;

/** @brief Remove a matching restriction after explicit admission.
 *  @chinese 显式连接被接纳后仅解除对应版本的限制。
 *  @param userId User / 用户
 *  @param macAddress Device address / 设备地址
 *  @param version Original restriction / 请求开始时的限制版本 */
- (void)resumeReconnectForUser:(NSString *)userId macAddress:(NSString *)macAddress
                    ifMatching:(NSUUID *)version;

/** @brief Remember the identity that confirmed cancellation.
 *  @chinese 记录正式取消时已确认的设备身份。
 *  @param userId User / 用户
 *  @param macAddress Device address if known / 已知的设备地址
 *  @param identifier Verified system UUID / 已核验的系统 UUID */
- (void)suppressReconnectForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                      identifier:(nullable NSUUID *)identifier;

/** @brief Record a new restriction while claiming the original binding failure.
 *  @chinese 认领原绑定失败时记录对应原因和新版本。
 *  @param userId User / 用户
 *  @param macAddress Device address if known / 已知的设备地址
 *  @param identifier Verified system UUID / 已核验的系统 UUID
 *  @param reason Binding failure reason / 绑定失败原因
 *  @return Whether a target could be identified / 是否已识别目标并记录限制 */
- (BOOL)recordReconnectRestrictionForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                              identifier:(nullable NSUUID *)identifier reason:(NSString *)reason;

/** @brief Read the reason for blocking an automatic connection.
 *  @chinese 读取阻止自动连接的原因。
 *  @param userId User / 用户
 *  @param macAddress Device address if known / 已知的设备地址
 *  @param identifier System UUID if known / 已知的系统 UUID
 *  @return Reason or nil if unrestricted / 限制原因，无限制时为空 */
- (nullable NSString *)reconnectRestrictionReasonForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                                            identifier:(nullable NSUUID *)identifier;

/** @brief Check an address, falling back to the system UUID if an address is missing.
 *  @chinese 双方地址齐全时匹配地址，否则按同一系统 UUID 匹配。
 *  @param userId User / 用户
 *  @param macAddress Device address if known / 已知的设备地址
 *  @param identifier System UUID if known / 已知的系统 UUID
 *  @return Matching version or nil / 匹配的版本，无限制时为空 */
- (nullable NSUUID *)cancellationForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                              identifier:(nullable NSUUID *)identifier;

/** @brief Capture restrictions before the target lookup.
 *  @chinese 在查找外设前冻结该用户已有的限制版本。
 *  @param userId User / 用户
 *  @return Versions present at submission / 提交时的版本集合 */
- (NSSet<NSUUID *> *)cancellationVersionsForUser:(NSString *)userId;

/** @brief Resume the resolved device only for versions seen at submission.
 *  @chinese 显式接纳后仅解除当前目标在提交时已有的限制。
 *  @param userId User / 用户
 *  @param macAddress Resolved device address / 已解析的设备地址
 *  @param identifier Admitted system UUID / 已接纳的系统 UUID
 *  @param versions Versions captured at submission / 提交时捕获的版本 */
- (void)resumeReconnectForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                    identifier:(nullable NSUUID *)identifier ifMatchingVersions:(NSSet<NSUUID *> *)versions;

/** @brief Recheck the admitted owner before removing matching restrictions.
 *  @chinese 在解除匹配版本的限制前同步复核实际接纳的连接归属。
 *  @param userId User / 用户
 *  @param macAddress Resolved device address / 已解析的设备地址
 *  @param identifier Admitted system UUID / 已接纳的系统 UUID
 *  @param versions Versions captured at submission / 提交时捕获的版本
 *  @param ownerValidator Read-only check of the original owner / 原连接归属的只读校验 */
- (void)resumeReconnectForUser:(NSString *)userId macAddress:(nullable NSString *)macAddress
                    identifier:(nullable NSUUID *)identifier ifMatchingVersions:(NSSet<NSUUID *> *)versions
                ownerValidator:(BOOL (^ _Nullable)(void))ownerValidator;
@end

/** @brief Published after an authenticated log binding is invalidated. @chinese 已认证的日志归属失效通知。 */
FOUNDATION_EXPORT NSNotificationName const TSNpkRealtimeLogBindingDidInvalidateNotification;

/**
 * @brief Continue the unbind attempt once its original connection has drained.
 * @chinese 原连接排空后继续本次解绑。
 * @param finished Optional main-queue callback on completion or invalidation / 解绑结束或失效时在主线程解除本次保护。
 */
typedef void (^TSNpkUnbindContinuation)(dispatch_block_t _Nullable finished);

/**
 * @brief Prepare the original connection for unbinding without coupling Core to optional services.
 * @chinese 可选业务在解绑前按原连接收尾，Core 不依赖具体业务模块。
 * @param peripheral Original physical target / 原物理外设。
 * @param generation Original connection generation / 原连接代次。
 * @param proceed Call once after preparation, from any queue / 准备完毕后从任意队列调用一次。
 */
typedef void (^TSNpkUnbindPreparationHandler)(CBPeripheral *peripheral, NSUInteger generation,
                                             TSNpkUnbindContinuation proceed);

/**
 * @brief Immutable information authenticated for one physical connection
 * @chinese 一次物理连接认证后的不可变设备信息
 *
 * @discussion
 * [EN]: Retained snapshots remain historical values after the shared source is invalidated.
 * [CN]: 共享信息源失效后，已持有的快照仍是历史值，不再表示当前连接就绪。
 */
@interface TSNpkBleConnectionInformation : NSObject <NSCopying>

/**
 * @brief Identifier of the authenticated peripheral
 * @chinese 已认证外设的标识
 *
 * @discussion
 * [EN]: Copies the physical peripheral UUID string captured at publication.
 * [CN]: 复制发布时捕获的物理外设 UUID 字符串。
 *
 * @note
 * [EN]: Nonempty and immutable; it is not the advertised name or an AI vendor credential.
 * [CN]: 非空且不可变；不是广播名称或 AI 供应商凭据。
 */
@property (nonatomic, copy, readonly) NSString *deviceIdentifier;

/**
 * @brief Physical connection generation of the information
 * @chinese 设备信息所属的物理连接代次
 *
 * @discussion
 * [EN]: Uses the sole generation supplied by BleMeta; a reconnect creates a different generation.
 * [CN]: 使用 BleMeta 提供的唯一连接代次；重新连接将产生不同代次。
 *
 * @note
 * [EN]: Immutable; do not replace it with a per-consumer counter.
 * [CN]: 不可变；不能用消费者自行维护的计数器替代。
 */
@property (nonatomic, assign, readonly) NSUInteger connectionGeneration;

/**
 * @brief Owner that published the authenticated information
 * @chinese 发布已认证信息的所有者
 *
 * @discussion
 * [EN]: Copies the owner token created for one connection attempt.
 * [CN]: 复制一次连接尝试创建的所有者标识。
 *
 * @note
 * [EN]: Internal identity only; it grants no service authorization.
 * [CN]: 仅用于内部归属判断，不代表服务授权。
 */
@property (nonatomic, copy, readonly) NSString *ownerToken;

/**
 * @brief Independent copy of the authenticated protobuf information
 * @chinese 已认证 protobuf 设备信息的独立副本
 *
 * @discussion
 * [EN]: Captures the message at publication and returns a new copy on every read.
 * [CN]: 发布时冻结消息，每次读取都返回新的副本。
 *
 * @note
 * [EN]: Never nil; mutating a returned message cannot change this snapshot or the shared source.
 * [CN]: 不为 nil；修改返回消息不会改变当前快照或共享信息源。
 */
@property (nonatomic, copy, readonly) TSMetaPeripheralInfo *peripheralInfo;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

@interface TSNpkBleConnect (ConnectionOwnership)
/** @brief Check whether this connector owns the current authenticated token.
 * @chinese 核实调用方是本次已认证连接的实际连接器。
 * @param owner Identifier captured with the peripheral snapshot. / 外设快照记录的所有者。
 * @return YES while this connector owns the connection. / 此连接器拥有当前连接时为 YES。 */
- (BOOL)ownsConnectionToken:(nullable NSString *)owner;
@end

/**
 * @brief Internal source for owner-scoped authenticated connection information
 * @chinese 按所有者隔离的已认证连接信息内部源
 *
 * @discussion
 * [EN]: Shared by all connector instances without depending on AI or replacing public connection callbacks.
 * [CN]: 所有连接器实例共享，不依赖 AI，也不替换公开连接回调。
 */
@interface TSNpkBleConnect (Internal)

/** @brief Optional preparation shared by connector instances. @chinese 连接器共享的可选解绑准备回调。 */
@property (class, nonatomic, copy, nullable) TSNpkUnbindPreparationHandler unbindPreparationHandler;

/**
 * @brief Publish readiness at the authenticated Connected transition.
 * @chinese 在认证完成的 Connected 状态发布实时日志就绪。
 * @param owner Connection owner / 连接归属。
 * @param generation Original generation / 原连接代次。
 * @return Whether the published connection still matches / 原连接是否仍匹配。
 */
+ (BOOL)markRealtimeLogReadyForOwner:(NSString *)owner
                         generation:(NSUInteger)generation;

/**
 * @brief Read the authenticated log binding atomically.
 * @chinese 原子读取实时日志的已认证归属。
 * @param peripheral Output peripheral / 输出外设。
 * @param generation Output connection generation / 输出连接代次。
 * @return Owner of the ready connection, or nil / 就绪连接的归属，或 nil。
 */
+ (nullable NSString *)realtimeLogOwnerForPeripheral:(CBPeripheral * _Nullable * _Nonnull)peripheral
                                          generation:(NSUInteger *)generation;

/**
 * @brief Replace the current information owner
 * @chinese 替换当前设备信息所有者
 *
 * @param handler
 * EN: Optional callback scheduled on main when this owner is superseded;
 *     compare the original owner before local cleanup.
 * CN: 该所有者被替换时异步投递到主队列的可选回调；本地清理前须比较原所有者。
 *
 * @return
 * EN: A unique token; starting another owner invalidates any published information.
 * CN: 唯一标识；后续新所有者会使已发布信息失效。
 */
+ (NSString *)beginDeviceInformationOwnerWithInvalidationHandler:(nullable dispatch_block_t)handler;

/**
 * @brief Check ownership before a physical connection is bound
 * @chinese 在物理连接绑定前检查所有者
 *
 * @param owner
 * EN: Original connection-attempt token.
 * CN: 原连接尝试标识。
 *
 * @return
 * EN: YES only while the original token is current.
 * CN: 仅原标识仍为当前所有者时返回 YES。
 */
+ (BOOL)isCurrentDeviceInformationOwner:(NSString *)owner;

/**
 * @brief Bind the current owner to a connected physical generation
 * @chinese 将当前所有者绑定到已连接的物理代次
 *
 * @param owner
 * EN: Original connection-attempt token.
 * CN: 原连接尝试标识。
 *
 * @param peripheral
 * EN: Physical peripheral captured by the connection callback.
 * CN: 连接回调捕获的物理外设。
 *
 * @param generation
 * EN: Generation captured from the same physical connection.
 * CN: 从同一次物理连接捕获的代次。
 *
 * @return
 * EN: YES only if ownership and the physical connection still match; prior information is cleared on rebinding.
 * CN: 仅所有者和物理连接仍匹配时返回 YES；重新绑定将清除旧信息。
 */
+ (BOOL)bindDeviceInformationOwner:(NSString *)owner
                        peripheral:(CBPeripheral *)peripheral
                        generation:(NSUInteger)generation;

/**
 * @brief Check the exact owner and physical binding
 * @chinese 检查精确所有者与物理连接绑定
 *
 * @param owner
 * EN: Original owner token.
 * CN: 原所有者标识。
 *
 * @param peripheral
 * EN: Original physical peripheral.
 * CN: 原物理外设。
 *
 * @param generation
 * EN: Original physical generation.
 * CN: 原物理连接代次。
 *
 * @return
 * EN: YES only while all three still match the connected physical source.
 * CN: 仅三项仍匹配已连接的物理信息源时返回 YES。
 */
+ (BOOL)isCurrentDeviceInformationOwner:(NSString *)owner
                             peripheral:(CBPeripheral *)peripheral
                             generation:(NSUInteger)generation;

/**
 * @brief Publish authenticated information for the exact current binding
 * @chinese 为精确的当前连接发布已认证信息
 *
 * @param info
 * EN: Successfully read device information; nil is never published.
 * CN: 成功读取的设备信息；不得发布 nil。
 *
 * @param owner
 * EN: Original owner token.
 * CN: 原所有者标识。
 *
 * @param peripheral
 * EN: Physical peripheral captured before authentication.
 * CN: 认证开始前捕获的物理外设。
 *
 * @param generation
 * EN: Physical generation captured before authentication.
 * CN: 认证开始前捕获的物理连接代次。
 *
 * @return
 * EN: YES when the immutable information was accepted; stale callbacks return NO.
 * CN: 接受不可变信息时返回 YES；过期回调返回 NO。
 */
+ (BOOL)recordAuthenticatedDeviceInformation:(TSMetaPeripheralInfo *)info
                                      owner:(NSString *)owner
                                 peripheral:(CBPeripheral *)peripheral
                                 generation:(NSUInteger)generation;

/**
 * @brief Invalidate only the matching physical binding
 * @chinese 仅使匹配的物理连接绑定失效
 *
 * @param owner
 * EN: Original owner token.
 * CN: 原所有者标识。
 *
 * @param peripheral
 * EN: Original peripheral.
 * CN: 原物理外设。
 *
 * @param generation
 * EN: Original physical generation.
 * CN: 原物理连接代次。
 *
 * @discussion
 * [EN]: Clears the binding and information without ending the owner,
 *       so its automatic reconnect may bind a new generation.
 * [CN]: 清除绑定和信息但保留所有者，使该所有者的自动重连可以绑定新代次。
 */
+ (void)invalidateDeviceInformationForOwner:(NSString *)owner
                                peripheral:(CBPeripheral *)peripheral
                                generation:(NSUInteger)generation;

/**
 * @brief End only the matching information owner
 * @chinese 仅结束匹配的设备信息所有者
 *
 * @param owner
 * EN: Original owner token; an already superseded token does nothing.
 * CN: 原所有者标识；已被替换的标识不产生影响。
 */
+ (void)endDeviceInformationOwner:(NSString *)owner;

/**
 * @brief Read information only while its physical binding remains current
 * @chinese 仅在物理连接绑定仍有效时读取设备信息
 *
 * @return
 * EN: Immutable current information, or nil before publication and after invalidation.
 * CN: 当前不可变信息；尚未发布或已经失效时为 nil。
 */
+ (nullable TSNpkBleConnectionInformation *)authenticatedDeviceInformation;

/**
 * @brief Observe current information with an atomic initial replay
 * @chinese 观察当前设备信息并原子登记初始重放
 *
 * @param observer
 * EN: Receives an immutable snapshot or nil and a monotonically increasing source version on main.
 * CN: 在主队列接收不可变快照或 nil，以及单调递增的信息源版本。
 *
 * @return
 * EN: A unique registration token; remove it when the consumer stops.
 *     A nil observer is defensively rejected with an empty token.
 * CN: 唯一观察标识；消费者停止时须移除。对 nil 观察者防御性返回空标识。
 *
 * @discussion
 * [EN]: Registration and initial replay are ordered under one source lock. Delivery is always asynchronous and outside
 *       that lock. Superseded queued versions may be coalesced; initial replay can never overwrite a newer version.
 * [CN]: 登记与初始重放在同一信息源锁下排序；交付始终异步且不持有该锁。允许合并已过期的排队版本，
 *       初始重放不会覆盖较新的版本。
 */
+ (NSString *)observeAuthenticatedDeviceInformation:
    (void (^)(TSNpkBleConnectionInformation * _Nullable information, NSUInteger version))observer;

/**
 * @brief Remove an observation and suppress its pending deliveries
 * @chinese 移除观察并抑制尚未交付的排队回调
 *
 * @param token
 * EN: Token returned by registration.
 * CN: 登记时返回的观察标识。
 *
 * @discussion
 * [EN]: A callback already executing may finish; callbacks not yet claimed for delivery are suppressed.
 * [CN]: 已经开始执行的回调可以完成；尚未取得交付权的回调会被抑制。
 */
+ (void)removeDeviceInformationObserver:(NSString *)token;

@end

NS_ASSUME_NONNULL_END
