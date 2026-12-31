#import "TSNpkComDataStorage.h"
#import <TopStepInterfaceKit/TSAIWatchFaceStore.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Routes NPK watch face actions to the original speech request.
 * @chinese 将 NPK 表盘操作交给发起本轮业务的语音请求处理。
 */
@protocol TSNpkWatchFaceRouting <TSAIWatchFaceRouting>

/**
 * @brief Asynchronously end only the request associated with the retired binding.
 * @chinese 异步结束已失效绑定下的原请求，不影响随后创建的业务。
 *
 * @param scopeID
 * EN: Identifier of the retired watch face binding.
 * CN: 已失效的表盘绑定标识。
 */
- (void)retireWatchFaceScopeID:(NSString *)scopeID;
@end

/**
 * @brief Shares AI watch face state and subscriptions across NPK dial instances.
 * @chinese 在多个 NPK 表盘实例间共享 AI 表盘状态和订阅。
 */
@interface TSNpkComDataStorage (AIWatchFace) <TSAIWatchFaceScopeLifecycle>

/**
 * @brief Shared store for the current AI watch face binding.
 * @chinese 当前 AI 表盘绑定使用的共享状态存储。
 */
@property (nonatomic, strong, readonly) TSAIWatchFaceStore *watchFaceStore;
@end

NS_ASSUME_NONNULL_END
