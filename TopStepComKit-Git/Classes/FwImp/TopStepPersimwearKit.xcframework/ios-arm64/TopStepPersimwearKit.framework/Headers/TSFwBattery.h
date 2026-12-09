//
//  TSFwBattery.h
//  TopStepPersimwearKit
//
//  Created by 磐石 on 2025/3/11.
//

#import "TSFwKitBase.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSFwBattery : TSFwKitBase<TSBatteryInterface>

/** @brief Shared transfer reader. @chinese 发送业务共用一个读取器，并发预检合并为一次命令。
 * @return Battery reader. 电量读取器。
 */
+ (instancetype)transferReader;
/** @brief Checks a task's inclusive minimum. @chinese 先等设备回包，再按包含边界的门槛判断。
 * @param minimum Inclusive minimum or nil. 门槛，nil 表示跳过。
 * @param purpose Transfer purpose. 业务用途。
 * @param domain Error domain. 业务错误域。
 * @param lowCode Business low-battery code. 业务低电错误码。
 * @param completion Reading or policy result. 读取或校验结果。
 */
- (void)checkMinimum:(nullable NSNumber *)minimum purpose:(TSFileTransferPurpose)purpose domain:(NSString *)domain
             lowCode:(NSInteger)lowCode completion:(void (^)(NSError * _Nullable error))completion;
@end

NS_ASSUME_NONNULL_END
