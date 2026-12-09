#import <Foundation/Foundation.h>
#import "TSLoggerDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Receives SDK runtime logs at or above the configured minimum level.
 * @chinese 接收达到最低级别的 SDK 运行日志。
 */
@protocol TSLogDelegate <NSObject>

/**
 * @brief Delivers one message asynchronously on the SDK's serial log delivery queue.
 * @chinese 在 SDK 专用串行队列上异步交付一条日志。
 * @param message Formatted text after identifier redaction, without console prefixes.
 *                已展开格式参数并按现有规则遮蔽标识符的正文，不含控制台前缀。
 * @param level SDK log severity. SDK 日志级别。
 * @param category SDK log category. SDK 日志分类。
 * @param timestamp Time the SDK recorded the message. SDK 记录该日志的时刻。
 * @discussion
 * [EN]: Forward the fields to your logger promptly. Synchronous calls to SDK
 *       logging from this callback are discarded to prevent recursion.
 * [CN]: 将这四个字段交给 App 的日志组件后尽快返回。回调内同步写入的 SDK 日志会被丢弃，以免递归。
 */
- (void)didReceiveLogMessage:(NSString *)message
                       level:(TopStepLogLevel)level
                    category:(TSLogCategory)category
                   timestamp:(NSDate *)timestamp;

@end

NS_ASSUME_NONNULL_END
