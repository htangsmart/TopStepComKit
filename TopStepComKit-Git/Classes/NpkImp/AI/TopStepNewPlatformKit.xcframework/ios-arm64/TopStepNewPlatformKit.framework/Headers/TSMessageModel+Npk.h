//
//  TSMessageModel+Npk.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2025/9/2.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <TopStepBleMetaKit/TopStepBleMetaKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSMessageModel (Npk)

/// TSMessageModel数组 -> TSMetaNotificationModel
+ (nullable TSMetaNotificationModel *)tsMetaNotificationModelWithMessages:(nullable NSArray<TSMessageModel *> *)messages;

/// TSMetaNotificationModel -> TSMessageModel数组
+ (NSArray<TSMessageModel *> *)modelsWithTSMetaNotificationModel:(nullable TSMetaNotificationModel *)notificationModel;

/**
 * @brief Enumerate known application notification types in bit order.
 * @chinese 按位序遍历已知的应用通知类型。
 * @param flags Notification bitmap. Missing bits are off. 通知位图，缺失位按关闭处理。
 * @param block Receives the bit index, type and state. 接收位号、通知类型及其开关状态。
 */
+ (void)enumerateNpkNotificationFlags:(NSData *)flags
                          usingBlock:(void (^)(NSUInteger bit, TSMessageType type, BOOL enabled))block;

@end

NS_ASSUME_NONNULL_END
