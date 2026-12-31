#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief A single subscription that survives temporary reconnections to the same watch and stays with the original binding.
 * @chinese 单项订阅凭据，同一手表短时重连时保留，不随账号或平台切换而迁移。
 */
@protocol TSAIWatchFaceObservation <NSObject>

/**
 * @brief Stop receiving updates for this subscription.
 * @chinese 停止当前订阅的更新。
 *
 * @discussion
 * [EN]: This operation is thread-safe and idempotent. It suppresses pending callbacks and lets running callbacks
 *     finish. It leaves the device task and other observers unchanged and sends no invalidation callback.
 *     Releasing the token has the same effect.
 * [CN]: 此操作线程安全，可重复调用。尚未开始的回调会被屏蔽，正在执行的回调可正常返回。注销不触发失效回调，不停止设备任务，也不影响其他观察者。释放凭据具有相同效果。
 */
- (void)invalidate;
@end

NS_ASSUME_NONNULL_END
