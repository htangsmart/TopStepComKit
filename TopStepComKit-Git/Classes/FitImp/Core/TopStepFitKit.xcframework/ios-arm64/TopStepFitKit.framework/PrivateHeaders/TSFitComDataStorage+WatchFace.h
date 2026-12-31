#import "TSFitComDataStorage.h"
#import <TopStepInterfaceKit/TSAIWatchFaceStore.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Internal observation scope shared by the Fit dials.
 * @chinese Fit 表盘实例共享的内部观察范围。
 */
@interface TSFitComDataStorage (WatchFace)

/**
 * @brief Per-platform snapshot store.
 * @chinese 平台共用的快照存储。
 */
@property (nonatomic, strong, readonly) TSAIWatchFaceStore *watchFaceStore;

/**
 * @brief Close only the indicated connection.
 * @chinese 仅关闭指定代次的连接，隔离迟到的断连事件。
 *
 * @param connectionID
 * EN: Connection generation.
 * CN: 原连接代次。
 */
- (void)suspendWatchFaceConnection:(nullable NSString *)connectionID;

/**
 * @brief Retire the current scope and release the active business request.
 * @chinese 使当前范围及其在途请求失效。
 *
 * @param reason
 * EN: Invalidation reason.
 * CN: 失效原因。
 */
- (void)invalidateWatchFaceScopeWithReason:(TSAIWatchFaceInvalidationReason)reason;

@end

/**
 * @brief Notification carrying the retired connection ID.
 * @chinese 以旧连接代次为对象的回收通知。
 */
FOUNDATION_EXPORT NSNotificationName const TSFitWatchFaceConnectionRetiredNotification;

NS_ASSUME_NONNULL_END
