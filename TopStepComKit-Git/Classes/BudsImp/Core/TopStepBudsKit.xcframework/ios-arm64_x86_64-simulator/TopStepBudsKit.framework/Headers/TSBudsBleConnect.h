//
//  TSBudsBleConnect.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/24.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSBudsBleConnect : TSBudsKitBase<TSBleConnectInterface, AIBudsSDKDelegate>

/**
 * @brief Disconnect and forget the current Buds device in the SDK.
 * @chinese 断开当前 Buds 设备并删除 SDK 中的设备记录。
 *
 * @param completion
 * EN: Called once on the main queue after the SDK's in-memory device record is removed.
 * CN: SDK 内存设备记录移除后在主队列回调一次；未移除则返回失败。
 *
 * @discussion
 * [EN]: Uses AIBuds unpair, including offline devices. Success does not confirm a firmware reset,
 *       persistent disk flush, physical disconnection, or removal of the iOS Bluetooth pairing.
 * [CN]: 调用 AIBuds unpair，支持离线设备。成功不代表恢复出厂、磁盘写入完成、
 *       物理断连完成或 iOS 系统蓝牙配对已移除。
 */
- (void)unbindPeripheralCompletion:(nullable TSCompletionBlock)completion;

/**
 * @brief Identifier of the current connection session.
 * @chinese 当前连接会话标识。
 * @discussion
 * [EN]: Used by the runtime to reject queued events from a previous session.
 * [CN]: 运行时用于过滤排队期间已经失效的旧会话事件。
 * @note
 * [EN]: Nil when no target has been selected; this is not an SDK attempt ID.
 * [CN]: 尚未选择目标时为空；此值不能替代 SDK 的连接尝试编号。
 */
@property (atomic, copy, readonly, nullable) NSString *sessionIdentifier;

/**
 * @brief Monotonic connection observation generation.
 * @chinese 单调递增的连接观测代次。
 * @discussion
 * [EN]: Changes when the ready snapshot is invalidated or a new ready cycle starts.
 * [CN]: 就绪快照失效或开始新的就绪周期时递增。
 * @note
 * [EN]: Zero before the first connection; not a firmware sequence number.
 * [CN]: 首次连接前为零，不代表固件数据包序号。
 */
@property (atomic, assign, readonly) NSUInteger connectionEpoch;

/**
 * @brief Check whether a device event belongs to the active session.
 * @chinese 检查设备事件是否属于当前有效会话。
 *
 * @param device
 * EN: Source device of the event.
 * CN: 事件的来源设备。
 *
 * @return
 * EN: YES when the event can be forwarded. Call on the main queue.
 * CN: 可以转发时返回 YES，须在主队列调用。
 */
- (BOOL)acceptsEventsFromDevice:(nullable id<AIBudsDeviceConvertible>)device;

/**
 * @brief Reconcile connection availability after a system Bluetooth change.
 * @chinese 系统蓝牙状态变化后同步连接可用性。
 *
 * @param state
 * EN: Current system Bluetooth state.
 * CN: 当前系统蓝牙状态。
 */
- (void)handleBluetoothState:(CBManagerState)state;

@end

NS_ASSUME_NONNULL_END
