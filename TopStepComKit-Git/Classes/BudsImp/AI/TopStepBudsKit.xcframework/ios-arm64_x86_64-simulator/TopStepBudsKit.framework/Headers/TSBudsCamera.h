//
//  TSBudsCamera.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/5/12.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Camera bridge for AIBuds remote shutter
 * @chinese AIBuds 遥控快门相机桥接
 *
 * @discussion
 * EN: Bridges TSCameraInterface to AIBuds DeviceRemoteShutterAPI.
 *     Only enter/exit camera and device->App capture events are supported.
 *     Video preview / H264 encoding APIs are not supported by AIBuds.
 * CN: 将 TSCameraInterface 桥接到 AIBuds 的 DeviceRemoteShutterAPI。
 *     仅支持进入/退出相机以及设备 -> App 的拍照事件。
 *     视频预览 / H264 编码等接口在 AIBuds 中不支持。
 */
@interface TSBudsCamera : TSBudsKitBase <TSCameraInterface>

@end

NS_ASSUME_NONNULL_END
