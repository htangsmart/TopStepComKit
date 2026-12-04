#import "TSAIMultimodalInterface.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Provider of explicit multimodal understanding
 * @chinese 显式多模态理解的Provider
 */
@protocol TSAIMultimodalProvider <TSAIMultimodalInterface>
/**
 * @brief Whether the configured implementation provides this service
 * @chinese 配置的实现是否提供该服务
 * @return
 * EN: Static implementation support, independent of runtime authorization.
 * CN: 静态实现支持，不依赖运行时授权。
 */
- (BOOL)isSupport;
/**
 * @brief Cancel operations owned by this capability
 * @chinese 取消当前能力持有的任务
 */
- (void)cancelAllTasks;
@end

NS_ASSUME_NONNULL_END
