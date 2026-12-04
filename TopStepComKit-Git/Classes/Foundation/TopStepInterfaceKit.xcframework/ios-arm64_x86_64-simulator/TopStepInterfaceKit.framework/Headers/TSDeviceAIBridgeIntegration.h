//
//  TSDeviceAIBridgeIntegration.h
//  TopStepInterfaceKit
//

#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

@protocol TSAIBridgeInterface;
@protocol TSAIBridgeDelegate;
@class TSAIDeviceStatusInfoModel;

/**
 * @brief Implemented by a platform with its AI component installed.
 * @chinese 安装了 AI 组件的平台供 SDK 间调用的协议。
 */
@protocol TSDeviceAIBridgeProviding <NSObject>

/**
 * @brief Read the bridge owned by the current platform instance.
 * @chinese 读取当前平台实例持有的桥。
 *
 * @return
 * EN: The same object as the platform's public aiBridge for this connection, or nil if unavailable.
 * CN: 本次连接对应的平台公开 aiBridge 原对象，入口不可用时为空。
 */
- (nullable id<TSAIBridgeInterface>)ts_currentAIBridge;

@optional
/**
 * @brief Change publication for this platform instance and return its cached bridge under the same lock.
 * @chinese 门面切换时，在同一把锁内设置此平台实例的发布权并取出已缓存的桥；直接集成默认允许发布。
 * @param enabled YES after the selected platform finishes initialization. / 选中平台初始化成功后传 YES。
 * @return The previously issued bridge, including one already retiring, or nil. / 已发布的原桥（含退役中），未发布过则为空。
 */
- (nullable id<TSAIBridgeInterface>)ts_setAIBridgePublicationEnabled:(BOOL)enabled;

@end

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
/** @brief Authenticate the current connection. @chinese 为当前连接鉴权。 @param serviceIdentifier Service / 服务。 @param completion Result / 结果。 */
- (void)ts_authenticateService:(NSString *)serviceIdentifier completion:(TSDeviceAICompletionBlock)completion;
/** @brief Set playback ownership. @chinese 设置播放归属。 @param enabled Provider plays sound / 服务负责播放。 */
- (void)ts_setProviderManagedChatPlayback:(BOOL)enabled;
/** @brief Check verified system output. @chinese 查询已核实的系统输出。 @return Verified / 已核实。 */
- (BOOL)ts_usesVerifiedHostA2DPForCurrentChat;
/** @brief Whether the active device route provides hardware echo cancellation.
 * @chinese 查询当前连接与音频通道是否提供设备侧回声消除。 @return Current capability / 当前能力。
 */
- (BOOL)ts_hasDeviceEchoCancellation;
/** @brief Whether the current case can report its companion earbuds.
 * @chinese 查询当前充电仓能否读取配套耳机的状态。 @return Current capability / 当前能力。
 */
- (BOOL)ts_canReportEarbudsStatus;
/** @brief Read one wear-state snapshot on the original connection.
 * @chinese 读取原连接的一次耳机状态，认领失效后返回错误。
 * @param owner Original bridge delegate / 原认领代理。
 * @param completion Snapshot or failure / 状态或错误。
 */
- (void)ts_queryEarbudsForOwner:(id<TSAIBridgeDelegate>)owner
                    completion:(void (^)(TSAIDeviceStatusInfoModel * _Nullable status, NSError * _Nullable error))completion;
/** @brief Observe wear-state changes for the current owner.
 * @chinese 订阅本次认领的耳机状态变化。空状态表示设备当前未报告状态。
 * @param handler Observer, nil to remove / 接收方，传空解除。
 * @param owner Original bridge delegate / 原认领代理。
 */
- (void)ts_setEarbudsStatusHandler:(void (^ _Nullable)(TSAIDeviceStatusInfoModel * _Nullable status))handler
                         forOwner:(id<TSAIBridgeDelegate>)owner;
/** @brief Write a vendor authentication packet. @chinese 发送原生鉴权数据。
 * @param data Native packet / 原生数据。 @param completion Native receipt / 写入结果。
 */
- (void)ts_sendAuthenticationData:(NSData *)data completion:(TSDeviceAICompletionBlock)completion;
/** @brief Receive native authentication packets while claimed. @chinese 安装本次认领对应的鉴权接收器。
 * @param handler Callback, nil removes it / 回调，传空解除。
 */
- (void)ts_setAuthenticationDataHandler:(void (^ _Nullable)(NSData *data))handler;
@end

/** @brief Observe the original connection retiring even when no session is active. @chinese 接收原桥退役事件，包括空闲断连。 */
@protocol TSDeviceAIBridgeConnectionObserver <NSObject>
/** @brief Original bridge retired. @chinese 原连接已退役。 @param bridge Original bridge / 原桥。 @param reason Cause / 原因。 */
- (void)aiBridgeDidRetire:(id<TSAIBridgeInterface>)bridge reason:(TSDeviceAIEndReason)reason;
@end

NS_ASSUME_NONNULL_END
