//
//  TSNpkComKit.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2025/7/25.
//

#import "TSNpkKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Provides NPK services and releases active AI watch face bindings when the provider changes.
 * @chinese 提供 NPK 平台服务，并在切换平台时释放当前 AI 表盘绑定。
 */
@interface TSNpkComKit : TSNpkKitBase<TSComKitInterface>

@end

NS_ASSUME_NONNULL_END
