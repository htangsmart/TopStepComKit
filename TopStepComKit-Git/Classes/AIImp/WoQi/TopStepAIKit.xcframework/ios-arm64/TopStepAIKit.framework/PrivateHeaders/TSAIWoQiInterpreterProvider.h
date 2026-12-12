#import "TSAIInterpreterProvider+Internal.h"

@class TSAIWoQiRuntime;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief WoQi phone-microphone interpretation with native headphone playback
 * @chinese WoQi 手机麦克风与原生耳机播放的同传接入
 */
@interface TSAIWoQiInterpreterProvider : NSObject <TSAINativeInterpreterProvider>

/**
 * @brief Bind to the shared WoQi runtime
 * @chinese 绑定共享的 WoQi Runtime
 * @param runtime
 * EN: Runtime coordinating all WoQi business activities.
 * CN: 协调全部 WoQi 业务活动的 Runtime。
 * @return
 * EN: A native interpretation provider.
 * CN: 原生同传 Provider。
 */
- (instancetype)initWithRuntime:(TSAIWoQiRuntime *)runtime NS_DESIGNATED_INITIALIZER;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
