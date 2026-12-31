#import "TSAIRecordProcessingInterface.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Transcript processing scoped to one activation. @chinese 单次激活周期内的转写后处理服务。 */
@protocol TSAIRecordProcessingProvider <TSAIRecordProcessingInterface>
/** @brief Cancel subscribers and discard cached results. @chinese 取消所有请求并清空结果缓存。 */
- (void)cancelAllTasks;
@end

NS_ASSUME_NONNULL_END
