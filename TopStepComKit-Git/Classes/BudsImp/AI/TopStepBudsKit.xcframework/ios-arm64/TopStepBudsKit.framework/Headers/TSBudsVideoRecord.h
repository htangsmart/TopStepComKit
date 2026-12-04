//
//  TSBudsVideoRecord.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Buds camera commands and connection-scoped AI photo delivery.
 * @chinese Buds 相机命令及连接内 AI 图片交付。
 *
 * @discussion
 * [EN]: Duration-setting and photo command callbacks are delivered once on the main queue,
 *       with a 15-second timeout.
 *       AI results wait at most 30 seconds after a successful command response.
 *       An uncertain AI terminal blocks further AI captures until the connection changes.
 *       Core does not provide a capture identifier: local receipt ownership rejects
 *       already queued old images, but cannot identify every old image first received
 *       after a later request starts in the same connection.
 * [CN]: 时长设置和拍照命令回调在主队列交付一次，超时预算 15 秒；命令成功后 AI 图片最多等待 30 秒。
 *       AI 不确定终态会阻止同连接后续 AI 请求，连接变化后恢复。
 *       Core 没有图片请求编号；本地接收归属可拒绝已经排队的旧图，
 *       但不能识别同连接后续请求开始后才首次到达的所有旧图。
 */
@interface TSBudsVideoRecord : TSBudsKitBase<TSVideoRecordInterface>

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

@end

NS_ASSUME_NONNULL_END
