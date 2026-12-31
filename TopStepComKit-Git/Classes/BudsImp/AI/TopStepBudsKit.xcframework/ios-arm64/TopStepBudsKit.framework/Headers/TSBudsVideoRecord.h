//
//  TSBudsVideoRecord.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Buds camera commands and connection-scoped delivery of instant and AI photos.
 * @chinese Buds 相机命令及连接内即时照片和 AI 图片交付。
 *
 * @discussion
 * [EN]: Duration-setting and photo command callbacks are delivered once on the main queue,
 *       with a 15-second timeout.
 *       Instant and AI captures wait up to 30 seconds for image delivery after acceptance.
 *       An uncertain transfer blocks further requests on its image channel until reconnection.
 *       Core does not provide a capture identifier: local receipt ownership rejects
 *       already queued old images, but cannot identify every old image first received
 *       after a later request starts in the same connection.
 * [CN]: 时长设置和拍照命令回调在主队列交付一次，超时预算 15 秒。命令成功后，即时照片和 AI 图片最多等待 30 秒。
 *       传输结果无法确认时，同一图片通道在重新连接后恢复请求。
 *       Core 没有图片请求编号；本地接收归属可拒绝已经排队的旧图，
 *       但不能识别同连接后续请求开始后才首次到达的所有旧图。
 */
@interface TSBudsVideoRecord : TSBudsKitBase<TSVideoRecordInterface>

/**
 * @brief Check whether the current stream receiver can accept a new device recording.
 * @chinese 检查本连接的录像接收方是否已绑定且没有在途录像。仅在主线程调用。
 * @return YES when the first packet can be received / 可接收新录像首包时返回 YES。
 */
- (BOOL)canReceiveDeviceRecordingStream;

/**
 * @brief Capture the local AI photo owner when a Core event is received.
 * @chinese 在接收 Core 事件时捕获本地 AI 拍照归属。
 *
 * @param device
 * EN: Source device from the Core callback. Safe to call from any queue.
 * CN: Core 回调携带的来源设备，可在任意队列调用。
 *
 * @return
 * EN: Registered local request identifier, or nil without an active request.
 *     This value is not a vendor-provided capture identifier.
 * CN: 已登记的本地请求标识；没有活动请求时为 nil。此值不是厂商图片请求编号。
 */
+ (nullable NSUUID *)photoRequestIdentifierForDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Capture the local owner of an instant-photo callback before routing it.
 * @chinese 在转发即时照片回调前获取本地接收请求的标识。
 *
 * @param device
 * EN: Source device reported by the SDK. May be called from any queue.
 * CN: SDK 上报的来源设备，可在任意队列调用。
 *
 * @return
 * EN: Local identifier for the first result of a pending instant capture. Returns nil if absent or already queued.
 * CN: 当前即时拍照首次回图的本地标识。没有待回传请求或成片已入队时返回 nil。
 */
+ (nullable NSUUID *)instantPhotoRequestIdentifierForDevice:(id<AIBudsDeviceConvertible>)device;

@end

NS_ASSUME_NONNULL_END
