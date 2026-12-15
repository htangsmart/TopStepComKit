//
//  TSFitFirmwareUpgrade.h
//  TopStepFitKit
//
//  Created by 磐石 on 2025/2/17.
//

#import "TSFitKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Coordinates firmware transfers for Fit devices.
 * @chinese 管理 Fit 设备的固件升级。
 *
 * @discussion
 * [EN]: Reserves the connection during OTA or DFU and releases it after the transfer ends.
 *       Device readiness is evaluated separately after a restart.
 * [CN]: OTA 或 DFU 期间占用连接，传输结束后释放。设备重启后仍需独立判断业务是否就绪。
 */
@interface TSFitFirmwareUpgrade : TSFitKitBase<TSFirmwareUpgradeInterface>

@end

NS_ASSUME_NONNULL_END
