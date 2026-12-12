#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief One Volcengine SSE synthesis request @chinese 火山单次流式合成请求 */
@interface TSAIBudsVolcTTSStream : NSObject <NSURLSessionDataDelegate>

/** @brief Create a suspended synthesis request @chinese 创建待启动的合成请求
 * @param text Finalized translation / 定稿译文
 * @param language Translation language / 目标语种
 * @param options Authorized voice and API settings / 已授权的音色和服务配置
 * @param taskId Synthesis identifier / 合成任务标识
 * @param configuration Transport configuration / 网络会话配置
 * @param chunk Ordered raw PCM / 有序裸 PCM
 * @param completion Transport terminal result / 网络任务终态
 * @return Suspended task / 待启动任务
 */
+ (NSURLSessionDataTask *)taskWithText:(NSString *)text language:(NSString *)language
                               options:(NSDictionary *)options taskId:(NSString *)taskId
                         configuration:(NSURLSessionConfiguration *)configuration
                                 chunk:(void (^)(NSData *))chunk
                            completion:(void (^)(NSError * _Nullable))completion;
@end

NS_ASSUME_NONNULL_END
