#import <Foundation/Foundation.h>
#import "TSAIContractDefines.h"
#import "TSAICloudHistoryModels.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief One-shot cloud page callback on the main thread
 * @chinese 主线程恰好一次的云分页回调
 * @param page
 * EN: Validated page, or nil on error.
 * CN: 已校验的分页，失败时为空。
 * @param error
 * EN: Transport, service, schema or cancellation failure.
 * CN: 传输、服务、结构或取消错误。
 */
typedef void (^TSAICloudHistoryPageCompletion)(TSAICloudHistoryPage *_Nullable page, NSError *_Nullable error);

/**
 * @brief One-shot cloud date callback on the main thread
 * @chinese 主线程恰好一次的云日期回调
 * @param dates
 * EN: Validated yyyy-MM-dd strings, or nil on error.
 * CN: 已校验的yyyy-MM-dd字符串，失败时为空。
 * @param error
 * EN: Failure details; an empty successful array is distinct from an error.
 * CN: 失败信息，成功空数组与失败明确区分。
 */
typedef void (^TSAICloudHistoryDateCompletion)(NSArray<NSString *> *_Nullable dates, NSError *_Nullable error);

/**
 * @brief Cloud records separate from local history and audio playback
 * @chinese 与本地历史及音频回放独立的云记录
 * @discussion
 * [EN]: Every operation returns a client UUID before its one-shot main-thread completion. Mutations are never retried automatically.
 * [CN]: 每次操作先返回客户端UUID，再在主线程恰好一次完成；写操作不自动重试。
 */
@protocol TSAICloudHistoryInterface <NSObject>

/**
 * @brief Whether this capability is available to the current Context
 * @chinese 当前Context是否可使用该能力
 * @discussion
 * [EN]: The facade includes Context authorization; no firmware audio capability is implied.
 * [CN]: 门面包含Context鉴权，不表示固件音频能力。
 * @note
 * [EN]: A particular operation can still fail validation or authorization.
 * [CN]: 具体操作仍可能因参数或权限失败。
 */
@property (nonatomic, assign, readonly) BOOL isSupported;

/**
 * @brief Fetch one page of cloud sessions
 * @chinese 获取一页云会话
 * @param query
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)fetchSessionsWithQuery:(TSAICloudHistoryPageQuery *)query completion:(TSAICloudHistoryPageCompletion)completion;

/**
 * @brief Fetch one page of entries in a real server session
 * @chinese 获取真实服务端会话的一页条目
 * @param query
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)fetchEntriesWithQuery:(TSAICloudHistoryEntryQuery *)query completion:(TSAICloudHistoryPageCompletion)completion;

/**
 * @brief Fetch dates containing records in the requested category
 * @chinese 获取指定类别存在记录的日期
 * @param query
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)fetchRecordDatesWithQuery:(TSAICloudHistoryDateQuery *)query completion:(TSAICloudHistoryDateCompletion)completion;

/**
 * @brief Append explicit host-owned entries without SDK double writing
 * @chinese 新增宿主明确持有的条目且不与SDK双写
 * @param request
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)appendEntriesWithRequest:(TSAICloudHistoryAppendRequest *)request completion:(TSAICompletionBlock)completion;

/**
 * @brief Rename one real cloud session record
 * @chinese 重命名真实云会话记录
 * @param request
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)renameSessionWithRequest:(TSAICloudHistoryRenameRequest *)request completion:(TSAICompletionBlock)completion;

/**
 * @brief Delete selected cloud sessions by their real server IDs
 * @chinese 按真实服务端ID删除选中的云会话
 * @param identifiers
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)deleteSessionsWithIdentifiers:(NSArray<NSString *> *)identifiers completion:(TSAICompletionBlock)completion;

/**
 * @brief Delete selected entries by their real server IDs
 * @chinese 按真实服务端ID删除选中的云条目
 * @param identifiers
 * EN: Copied input; only the documented endpoint scope is requested.
 * CN: 复制输入，仅请求端点明确支持的范围。
 * @param completion
 * EN: Exactly once on the main thread, including rejection and cancellation.
 * CN: 包括拒绝与取消在内，主线程恰好一次。
 * @return
 * EN: Client UUID; never a server record ID.
 * CN: 客户端UUID，不是服务端记录ID。
 */
- (NSString *)deleteEntriesWithIdentifiers:(NSArray<NSString *> *)identifiers completion:(TSAICompletionBlock)completion;

/**
 * @brief Cancel one matching local operation
 * @chinese 取消匹配的本地操作
 * @param taskId
 * EN: Previously returned client UUID. Unknown or completed IDs are no-ops.
 * CN: 先前返回的客户端UUID；未知或已结束标识无副作用。
 * @discussion
 * [EN]: Cancellation does not undo a mutation already accepted by the server.
 * [CN]: 取消不会撤销服务端已经接受的写操作。
 */
- (void)cancelCloudHistoryWithTaskId:(NSString *)taskId;

@end

NS_ASSUME_NONNULL_END
