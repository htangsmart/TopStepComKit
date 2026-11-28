#import <Foundation/Foundation.h>
#import "TSAIMultimodalRequest.h"
#import "TSAIMultimodalResult.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Observe a task-bound structured intent without executing a command
 * @chinese 观察绑定任务的结构化意图，不执行设备命令
 * @param taskId
 * EN: Client identifier of the source operation.
 * CN: 来源操作的客户端标识。
 * @param intent
 * EN: Non-empty intent identifier supplied by the service.
 * CN: 服务提供的非空意图标识。
 * @param parameters
 * EN: Complete JSON parameters, including unknown keys and nested values.
 * CN: 完整JSON参数，保留未知字段和嵌套值。
 */
typedef void (^TSAIMultimodalIntentBlock)(NSString *taskId, NSString *intent,
                                         NSDictionary<NSString *, id> *parameters);
/**
 * @brief Authoritative final completion for one multimodal task
 * @chinese 单次多模态任务的权威最终完成
 * @param result
 * EN: Final text on success; nil on failure or cancellation.
 * CN: 成功时为最终文字，失败或取消时为nil。
 * @param error
 * EN: Failure or cancellation; nil on success.
 * CN: 失败或取消原因，成功时为nil。
 */
typedef void (^TSAIMultimodalCompletionBlock)(TSAIMultimodalResult *_Nullable result,
                                             NSError *_Nullable error);

/**
 * @brief Text and owned-image understanding with explicitly supplied context
 * @chinese 使用显式上下文的文字和自有图片理解
 */
@protocol TSAIMultimodalInterface <NSObject>
/**
 * @brief Submit a single-turn or explicit multi-turn conversation
 * @chinese 提交单轮或显式多轮会话
 * @param request
 * EN: Owned text/PNG/JPEG input. URL and file reads belong to the host.
 * CN: 自有文字/PNG/JPEG输入，URL和文件读取由宿主负责。
 * @param onIntent
 * EN: Optional ordered main-thread notification; never executes or acknowledges tools.
 * CN: 可选的主线程有序通知，不执行或确认工具操作。
 * @param completion
 * EN: Main-thread, exactly once on success, failure or logical cancellation.
 * CN: 成功、失败或逻辑取消时，在主线程恰好调用一次。
 * @return
 * EN: Stable client task identifier. This interface delivers final text only.
 * CN: 稳定客户端任务标识；当前接口仅交付最终文字。
 */
- (NSString *)understandWithRequest:(TSAIMultimodalRequest *)request
                          onIntent:(nullable TSAIMultimodalIntentBlock)onIntent
                        completion:(nullable TSAIMultimodalCompletionBlock)completion;
/**
 * @brief Cancel only the matching multimodal operation
 * @chinese 仅取消匹配的多模态任务
 * @param taskId
 * EN: Submission identifier; completed or unknown identifiers are no-ops.
 * CN: 提交时的标识，已完成或未知标识无副作用。
 */
- (void)cancelMultimodalWithTaskId:(NSString *)taskId;
@end

NS_ASSUME_NONNULL_END
