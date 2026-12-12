#import "TSAIMeetingCreationInterface.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Context-scoped creation capability separate from full meeting minutes
 * @chinese 与完整会议纪要独立的Context创建能力
 */
@protocol TSAIMeetingCreationProvider <TSAIMeetingCreationInterface>
/**
 * @brief Logically cancel only this capability's operations
 * @chinese 仅逻辑取消当前能力持有的任务
 */
- (void)cancelAllTasks;
@end

NS_ASSUME_NONNULL_END
