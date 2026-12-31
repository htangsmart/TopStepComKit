#import <Foundation/Foundation.h>
#import "TSAIHistoryProvider.h"
@class TSAIWoQiRuntime;
NS_ASSUME_NONNULL_BEGIN
/**
 * @brief Chat history observed through public WoQi callbacks
 * @chinese 通过 WoQi 公开回调观察的聊天历史
 */
@interface TSAIWoQiHistoryProvider : NSObject <TSAIHistoryProvider>
/**
 * @brief Observe history belonging to one Runtime
 * @chinese 观察一个 Runtime 所属的历史
 * @param runtime EN: Shared vendor Runtime. CN: 共享厂商 Runtime。
 * @return EN: A capability instance. CN: 能力实例。
 */
- (instancetype)initWithRuntime:(TSAIWoQiRuntime *)runtime;
@end
NS_ASSUME_NONNULL_END
