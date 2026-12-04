#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

FOUNDATION_EXPORT NSUInteger const TSAIMultimodalMaximumImageCount;
FOUNDATION_EXPORT NSUInteger const TSAIMultimodalMaximumImageBytes;
FOUNDATION_EXPORT NSUInteger const TSAIMultimodalMaximumTotalImageBytes;

/**
 * @brief Explicit role of a message in a supplied conversation
 * @chinese 显式传入的会话消息角色
 */
typedef NS_ENUM(NSInteger, TSAIMultimodalMessageRole) {
    TSAIMultimodalMessageRoleUnknown = 0,
    TSAIMultimodalMessageRoleUser,
    TSAIMultimodalMessageRoleAssistant,
    TSAIMultimodalMessageRoleSystem,
};

/**
 * @brief An owned PNG or JPEG attachment without URL or file IO
 * @chinese 不包含 URL 或文件读取的 PNG/JPEG 附件
 */
@interface TSAIMultimodalImageAttachment : NSObject <NSCopying>
/**
 * @brief Encoded image bytes
 * @chinese 编码后的图片字节
 * @discussion
 * [EN]: Must have the declared PNG or JPEG signature.
 * [CN]: 必须具有声明格式的 PNG 或 JPEG 文件签名。
 * @note
 * [EN]: Defaults to nil; provide exactly one of imageData and base64String.
 * [CN]: 默认nil；与base64String必须且只能设置一个。
 */
@property (nonatomic, copy, nullable) NSData *imageData;
/**
 * @brief Raw Base64 image data
 * @chinese 原始 Base64 图片数据
 * @discussion
 * [EN]: Standard Base64 without a data-URL prefix or ignored characters.
 * [CN]: 使用标准Base64，不带data-URL前缀，不忽略非法字符。
 * @note
 * [EN]: Defaults to nil; bounded before decoding.
 * [CN]: 默认nil，解码前执行大小限制。
 */
@property (nonatomic, copy, nullable) NSString *base64String;
/**
 * @brief Declared media type
 * @chinese 声明的媒体类型
 * @discussion
 * [EN]: image/png and image/jpeg are accepted.
 * [CN]: 只接受image/png和image/jpeg。
 * @note
 * [EN]: Defaults to an empty string; callers must set it explicitly.
 * [CN]: 默认空串，调用方必须显式指定。
 */
@property (nonatomic, copy) NSString *mimeType;
/**
 * @brief Validate and obtain owned encoded image bytes
 * @chinese 校验并获取编码图片字节
 * @param error
 * EN: Receives an input or local safety-budget error.
 * CN: 返回输入或本地安全预算错误。
 * @return
 * EN: Validated bytes, or nil. No image decoding, URL access or file IO occurs.
 * CN: 校验后的字节，失败为nil；不解码位图、不访问URL或文件。
 */
- (nullable NSData *)validatedImageDataWithError:(NSError *_Nullable *_Nullable)error;
@end

/**
 * @brief One explicit message and its owned image attachments
 * @chinese 一条显式消息及其持有的图片附件
 */
@interface TSAIMultimodalMessage : NSObject <NSCopying>
/**
 * @brief Explicit conversation role
 * @chinese 显式会话角色
 * @discussion
 * [EN]: User, assistant and system text are supported.
 * [CN]: 支持用户、助手和系统文字消息。
 * @note
 * [EN]: Defaults to Unknown and must be set before submission.
 * [CN]: 默认Unknown，提交前须指定。
 */
@property (nonatomic, assign) TSAIMultimodalMessageRole role;
/**
 * @brief Message text
 * @chinese 消息文字
 * @discussion
 * [EN]: May be empty only when a user message contains images.
 * [CN]: 仅带图片的用户消息可为空。
 * @note
 * [EN]: Defaults to an empty string.
 * [CN]: 默认空串。
 */
@property (nonatomic, copy) NSString *text;
/**
 * @brief Encoded image attachments
 * @chinese 编码图片附件
 * @discussion
 * [EN]: Images are accepted on user messages only.
 * [CN]: 仅用户消息允许图片。
 * @note
 * [EN]: Defaults to an empty array; copied per request.
 * [CN]: 默认空数组，每请求复制。
 */
@property (nonatomic, copy) NSArray<TSAIMultimodalImageAttachment *> *images;
@end

/**
 * @brief Explicit single-turn or multi-turn multimodal input
 * @chinese 显式单轮或多轮多模态输入
 */
@interface TSAIMultimodalRequest : NSObject <NSCopying>
/**
 * @brief Complete supplied conversation
 * @chinese 完整传入会话
 * @discussion
 * [EN]: No hidden conversation history is added by the facade.
 * [CN]: 门面不隐式添加会话历史。
 * @note
 * [EN]: Defaults to an empty array. At least one user message is required.
 * [CN]: 默认空数组，至少包含一条用户消息。
 */
@property (nonatomic, copy) NSArray<TSAIMultimodalMessage *> *messages;
/**
 * @brief Optional provider model selection
 * @chinese 可选模型选择
 * @discussion
 * [EN]: The Provider validates an explicit supported mapping.
 * [CN]: Provider校验显式支持的映射。
 * @note
 * [EN]: Nil uses the activated Provider configuration; empty or unknown values fail.
 * [CN]: nil使用激活配置，空值或未知值失败。
 */
@property (nonatomic, copy, nullable) NSString *modelName;
/**
 * @brief Optional response language
 * @chinese 可选回复语言
 * @discussion
 * [EN]: Validated against the selected Provider's language catalog.
 * [CN]: 按所选Provider的语种目录校验。
 * @note
 * [EN]: Nil uses the activated Provider configuration.
 * [CN]: nil使用激活配置。
 */
@property (nonatomic, copy, nullable) NSString *language;
/**
 * @brief Validate owned message input and local image budgets
 * @chinese 校验消息输入和本地图片预算
 * @return
 * EN: Error, or nil. The local budgets are three images, 5 MiB each and 15 MiB total,
 *     not a claim about every vendor model's maximum.
 * CN: 错误，合法为nil；本地预算为3图、每图5MiB、合计15MiB，不代表所有厂商模型上限。
 */
- (nullable NSError *)validationError;
@end

NS_ASSUME_NONNULL_END
