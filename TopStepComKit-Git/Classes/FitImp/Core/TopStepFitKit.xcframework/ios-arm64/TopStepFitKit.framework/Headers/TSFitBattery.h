//
//  TSFitBattery.h
//  TopStepFitKit
//
//  Created by 磐石 on 2025/2/20.
//

#import "TSFitKitBase.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSFitBattery : TSFitKitBase<TSBatteryInterface>

/** @brief Fit link generation. @chinese 连接和断连事件更新代次，复合任务用来识别同设备重连。
 * @return Current generation. 当前连接代次。
 */
+ (NSUInteger)connectionGeneration;
/** @brief Reads the original connection before sending.
 * @chinese 需要检查时主动取原始读数，0% 有效，等于门槛允许发送。
 * @param minimum Inclusive minimum or nil. 门槛；nil 表示沿用无需读电的流程。
 * @param purpose Transfer purpose. 用途。
 * @param domain Error domain. 业务错误域。
 * @param completion Read or validation result. 读取或校验结果。
 */
+ (void)checkMinimum:(nullable NSNumber *)minimum purpose:(TSFileTransferPurpose)purpose domain:(NSString *)domain
          completion:(void (^)(NSError * _Nullable error))completion;
@end

NS_ASSUME_NONNULL_END
