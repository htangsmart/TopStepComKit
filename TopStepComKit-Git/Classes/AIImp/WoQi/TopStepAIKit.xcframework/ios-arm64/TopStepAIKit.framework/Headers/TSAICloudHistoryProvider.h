#import "TSAICloudHistoryInterface.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Internal cloud-record capability scoped to one Context
 * @chinese 仅属于一个Context的内部云记录能力
 */
@protocol TSAICloudHistoryProvider <TSAICloudHistoryInterface>
/**
 * @brief Cancel operations owned by this capability
 * @chinese 取消当前能力持有的操作
 */
- (void)cancelAllTasks;
@end

NS_ASSUME_NONNULL_END
