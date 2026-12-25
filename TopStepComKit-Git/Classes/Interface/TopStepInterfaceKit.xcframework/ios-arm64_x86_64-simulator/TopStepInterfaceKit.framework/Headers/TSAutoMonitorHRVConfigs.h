#import "TSAutoMonitorConfigs.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief HRV monitoring schedule and device display setting.
 * @chinese HRV 监测计划及设备显示设置。
 */
@interface TSAutoMonitorHRVConfigs : TSAutoMonitorConfigs
/**
 * @brief Device visibility. A nil write preserves the current setting.
 * @chinese 表端 HRV 是否可见；写入 nil 时保留设备当前值。
 */
@property (nonatomic, copy, nullable) NSNumber *visible;
@end

NS_ASSUME_NONNULL_END
