#import "TSAIRecordProcessingModels.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief One final summary or an error, on the main thread.
 * @chinese 主线程回调一次，返回摘要或错误。
 * @param summary Structured summary on success. 成功时的结构化摘要。
 * @param error Failure or cancellation. 失败或取消原因。
 */
typedef void (^TSAIStructuredSummaryCompletion)(TSAIStructuredSummary * _Nullable summary, NSError * _Nullable error);

/**
 * @brief One final mind map or an error, on the main thread.
 * @chinese 主线程回调一次，返回导图或错误。
 * @param root Root of the mind map on success. 成功时的导图根节点。
 * @param error Failure or cancellation. 失败或取消原因。
 */
typedef void (^TSAIMindMapCompletion)(TSAIMindMapNode * _Nullable root, NSError * _Nullable error);

/**
 * @brief Generate structured results from a transcript or bundled audio.
 * @chinese 使用录音原文或音频生成结构化结果。相同输入可以共享处理，调用方独立取消。
 */
@protocol TSAIRecordProcessingInterface <NSObject>
/** @brief Capabilities for this activation. @chinese 当前激活周期的录音后处理能力。 */
@property (nonatomic, strong, readonly) TSAIRecordProcessingCapabilities *capabilities;

/**
 * @brief Generate a structured summary.
 * @chinese 生成结构化摘要。
 * @param request Source, language and supported template. 原文或音频、语种及当前服务支持的模板。
 * @param completion Called once on the main thread. 主线程回调一次。
 * @return Local cancellation identifier. 本次请求的本地取消标识。
 */
- (NSString *)generateStructuredSummaryWithRequest:(TSAIRecordProcessingRequest *)request
                                       completion:(TSAIStructuredSummaryCompletion)completion;

/**
 * @brief Generate a mind map without a prior summary request.
 * @chinese 直接生成思维导图，无需先生成摘要。
 * @param request Source and language. 原文或音频及语种。
 * @param completion Called once on the main thread. 主线程回调一次。
 * @return Local cancellation identifier. 本次请求的本地取消标识。
 */
- (NSString *)generateMindMapWithRequest:(TSAIRecordProcessingRequest *)request
                              completion:(TSAIMindMapCompletion)completion;

/**
 * @brief Cancel only this request. Finished and unknown identifiers are ignored.
 * @chinese 仅取消本次请求，不影响共享结果的其他请求。已结束或未知标识无操作。
 * @param taskId Identifier returned at submission. 提交时返回的任务标识。
 */
- (void)cancelTaskWithId:(NSString *)taskId;
@end

NS_ASSUME_NONNULL_END
