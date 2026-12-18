//
//  TSBudsBattery.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/5/8.
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSBudsBattery : TSBudsKitBase<TSBatteryInterface>

/**
 * @brief Capture a battery report for the current subscription.
 * @chinese 将本次电量上报绑定到接收时的订阅。
 *
 * @param status
 * EN: Battery status from the SDK.
 * CN: SDK 上报的电量状态。
 *
 * @return
 * EN: A main-queue delivery block, or nil if there is no subscriber.
 * CN: 来源校验通过后在主队列执行的交付任务，未订阅时返回 nil。
 */
- (nullable dispatch_block_t)deliveryForBatteryStatus:(nullable AIBudsBatteryStatusModel *)status;

@end

NS_ASSUME_NONNULL_END
