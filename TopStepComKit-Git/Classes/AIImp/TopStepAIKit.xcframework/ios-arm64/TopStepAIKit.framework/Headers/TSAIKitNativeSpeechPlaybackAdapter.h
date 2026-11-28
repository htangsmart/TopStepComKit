#import <Foundation/Foundation.h>
#import "TSAINativeSpeechPlaybackInterface.h"

@class TSAIContext;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Context-scoped native speech playback facade
 * @chinese Context作用域内的原生播报门面
 */
@interface TSAIKitNativeSpeechPlaybackAdapter : NSObject <TSAINativeSpeechPlaybackInterface>
/**
 * @brief Bind a stable native playback capability
 * @chinese 绑定稳定的原生播报能力
 * @param context
 * EN: Owning Context.
 * CN: 所属Context。
 * @param provider
 * EN: Native playback implementation.
 * CN: 原生播报实现。
 * @return
 * EN: A facade that checks activation and authorization before every start.
 * CN: 每次启动前校验激活和授权的门面。
 */
- (instancetype)initWithContext:(TSAIContext *)context provider:(id<TSAINativeSpeechPlaybackProvider>)provider;
@end

NS_ASSUME_NONNULL_END
