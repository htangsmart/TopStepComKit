#import "TSAISessionOrchestrator.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Shared retirement diagnostics for device session owners.
 * @chinese 设备会话持有方共用的旧请求退役诊断。
 */
@interface TSAISessionOrchestrator ()

/**
 * @brief Describe the displaced device request without touching the current reservation.
 * @chinese 为被新请求替换的旧设备请求构造错误，不读写当前占位。
 * @param request EN: Displaced request. CN: 被替换的旧请求。
 * @param replacesBusiness EN: YES for a retained business, NO for a question. CN: YES 表示保留业务，NO 表示问答。
 * @return EN: Cancellation with the original identity and replacement phase. CN: 带旧请求标识和替换阶段的取消错误。
 */
- (NSError *)replacementErrorForRequest:(TSAIStartRequest *)request
                     replacesBusiness:(BOOL)replacesBusiness;

@end

NS_ASSUME_NONNULL_END
