#import "TSAIRecordProcessingModels.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Decode recording results without executing vendor content.
 * @chinese 直接解析录音后处理结果，不加载或执行厂商页面。
 */
@interface TSAIRecordResultCodec : NSObject

/**
 * @brief Parse the summary body, Markdown sections and action items.
 * @chinese 提取摘要正文、Markdown 分节和待办事项。
 * @param markdown Original summary. 原始摘要。
 * @param templateType Template used for generation. 实际使用的模板。
 * @param error Invalid result error. 结果无效时返回的错误。
 * @return Structured summary or nil. 结构化摘要，失败时为空。
 */
+ (nullable TSAIStructuredSummary *)summaryFromMarkdown:(nullable NSString *)markdown
                                           templateType:(TSAIRecordSummaryTemplate)templateType
                                                  error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Decode a Markdown outline or a serialized node tree.
 * @chinese 将 Markdown 大纲或序列化节点树解析为思维导图。
 * @param markdown Outline returned by the service. 服务返回的大纲。
 * @param error Invalid result error. 结果无效时返回的错误。
 * @return Mind map root or nil. 导图根节点，失败时为空。
 */
+ (nullable TSAIMindMapNode *)mindMapFromMarkdown:(nullable NSString *)markdown
                                            error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Extract the JSON tree embedded in a mind map page.
 * @chinese 从思维导图页面中提取内嵌 JSON 节点树。
 * @param html Mind map HTML. 导图 HTML 源码。
 * @param error Invalid result error. 结果无效时返回的错误。
 * @return Mind map root or nil. 导图根节点，失败时为空。
 */
+ (nullable TSAIMindMapNode *)mindMapFromHTML:(nullable NSString *)html
                                        error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
