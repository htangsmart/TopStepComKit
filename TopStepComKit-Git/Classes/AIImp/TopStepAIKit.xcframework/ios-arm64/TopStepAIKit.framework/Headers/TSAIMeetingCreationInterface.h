#import <Foundation/Foundation.h>
#import "TSAIMeetingCreationModels.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Upload progress delivered on the main thread
 * @chinese 主线程上传进度
 * @param progress
 * EN: Client-correlated byte counts, not summary completion.
 * CN: 关联客户端任务的字节数，不代表纪要完成。
 */
typedef void (^TSAIMeetingCreationProgressBlock)(TSAIMeetingCreationProgress *progress);
/**
 * @brief One-shot meeting creation completion on the main thread
 * @chinese 主线程恰好一次的会议创建完成回调
 * @param result
 * EN: Created meeting ID on success; not structured meeting minutes.
 * CN: 成功时返回会议ID，不是结构化会议纪要。
 * @param error
 * EN: Failure or local cancellation; timeout does not undo server work.
 * CN: 失败或本地取消，超时不撤销服务端任务。
 */
typedef void (^TSAIMeetingCreationCompletion)(TSAIMeetingCreationResult *_Nullable result, NSError *_Nullable error);
/**
 * @brief Create meetings from existing input without claiming resumable summaries
 * @chinese 由已有输入创建会议，不冒充可恢复的完整纪要
 */
@protocol TSAIMeetingCreationInterface <NSObject>
/**
 * @brief Whether this capability is available to the current Context
 * @chinese 当前Context是否可使用该能力
 * @discussion
 * [EN]: The facade includes Context authorization.
 * [CN]: 门面包含Context鉴权。
 * @note
 * [EN]: A particular request can still be rejected as busy or invalid.
 * [CN]: 具体请求仍可能因忙或参数错误被拒绝。
 */
@property (nonatomic, assign, readonly) BOOL isSupported;
/**
 * @brief Create from one copied file or structured transcript request
 * @chinese 由复制的文件或结构化转写请求创建会议
 * @param request
 * EN: Mutually exclusive local file or speaker/text segments.
 * CN: 互斥的本地文件或说话者/文本分段。
 * @param progress
 * EN: Optional main-thread upload byte updates.
 * CN: 可空的主线程上传字节更新。
 * @param completion
 * EN: Exactly once on main, including rejection, timeout and cancellation.
 * CN: 包括拒绝、超时和取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID returned before callbacks, including rejected requests.
 * CN: 在回调前返回客户端UUID，拒绝的请求也有标识。
 */
- (NSString *)createMeetingWithRequest:(TSAIMeetingCreationRequest *)request
                              progress:(nullable TSAIMeetingCreationProgressBlock)progress
                            completion:(TSAIMeetingCreationCompletion)completion;
/**
 * @brief Logically cancel one matching local creation operation
 * @chinese 逻辑取消匹配的本地创建任务
 * @param taskId
 * EN: Previously returned client UUID; unknown or terminal IDs are no-ops.
 * CN: 先前返回的客户端UUID，未知或已结束标识无副作用。
 * @discussion
 * [EN]: SDK upload may continue reading the private copy. Cancellation is not server cancellation or permission to delete that copy.
 * [CN]: SDK上传可能继续读取私有副本，取消不等于取消服务端任务，也不表示可删除副本。
 */
- (void)cancelMeetingCreationWithTaskId:(NSString *)taskId;
@end

NS_ASSUME_NONNULL_END
