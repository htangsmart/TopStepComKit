//
//  TSNpkBleConnect.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2025/7/25.
//

#import "TSNpkKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Manages NPK device connections and keeps AI watch face state tied to the authenticated device.
 * @chinese 管理 NPK 设备连接，确保 AI 表盘状态与已认证的设备保持一致。
 */
@interface TSNpkBleConnect : TSNpkKitBase<TSBleConnectInterface>

@end

NS_ASSUME_NONNULL_END
