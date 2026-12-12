#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Authoritative final text for a supplied multimodal conversation
 * @chinese 显式多模态会话的权威最终文字
 */
@interface TSAIMultimodalResult : NSObject
/**
 * @brief Client task identifier
 * @chinese 客户端任务标识
 * @discussion
 * [EN]: Matches the value returned synchronously by submission.
 * [CN]: 与提交时同步返回的标识一致。
 * @note
 * [EN]: Defaults to an empty string before Provider population.
 * [CN]: Provider填充前默认为空串。
 */
@property (nonatomic, copy) NSString *taskId;
/**
 * @brief Complete generated response
 * @chinese 完整生成回复
 * @discussion
 * [EN]: Final text, never an audio payload or generated image.
 * [CN]: 最终文字，不是音频或生成的图片。
 * @note
 * [EN]: Defaults to an empty string before Provider population.
 * [CN]: Provider填充前默认为空串。
 */
@property (nonatomic, copy) NSString *text;
@end

NS_ASSUME_NONNULL_END
