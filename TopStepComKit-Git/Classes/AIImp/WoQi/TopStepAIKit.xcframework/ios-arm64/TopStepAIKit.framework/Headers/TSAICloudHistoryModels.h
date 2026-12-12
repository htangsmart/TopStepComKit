#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Cloud date-query category
 * @chinese 云日期查询类别
 */
typedef NS_ENUM(NSInteger, TSAICloudHistoryCategory) {
    TSAICloudHistoryCategoryTranslation = 0,
    TSAICloudHistoryCategoryConversation,
    TSAICloudHistoryCategoryAssistant,
};

/**
 * @brief Kind of a cloud record
 * @chinese 云记录种类
 */
typedef NS_ENUM(NSInteger, TSAICloudHistoryRecordKind) {
    TSAICloudHistoryRecordKindSession = 0,
    TSAICloudHistoryRecordKindEntry,
};

/**
 * @brief Cloud session page query
 * @chinese 云会话分页查询
 */
@interface TSAICloudHistoryPageQuery : NSObject <NSCopying>
/**
 * @brief One-based page number
 * @chinese 从一开始的页码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to 1.
 * [CN]: 默认1。
 */
@property (nonatomic, assign) NSInteger pageNumber;
/**
 * @brief Requested page size
 * @chinese 请求分页大小
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to 20; must be positive.
 * [CN]: 默认20，必须为正。
 */
@property (nonatomic, assign) NSInteger pageSize;
/**
 * @brief Inclusive start date
 * @chinese 包含的开始日期
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional yyyy-MM-dd; no timezone is inferred.
 * [CN]: 可空yyyy-MM-dd，不推断时区。
 */
@property (nonatomic, copy, nullable) NSString *startDateString;
/**
 * @brief Inclusive end date
 * @chinese 包含的结束日期
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional yyyy-MM-dd; no timezone is inferred.
 * [CN]: 可空yyyy-MM-dd，不推断时区。
 */
@property (nonatomic, copy, nullable) NSString *endDateString;
@end

/**
 * @brief Cloud entry page query
 * @chinese 云条目分页查询
 */
@interface TSAICloudHistoryEntryQuery : NSObject <NSCopying>
/**
 * @brief Server session record identifier
 * @chinese 服务端会话记录标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Must be a real server ID, not a client task ID.
 * [CN]: 必须为真实服务端ID，不是客户端任务ID。
 */
@property (nonatomic, copy) NSString *sessionRecordIdentifier;
/**
 * @brief One-based page number
 * @chinese 从一开始的页码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to 1.
 * [CN]: 默认1。
 */
@property (nonatomic, assign) NSInteger pageNumber;
/**
 * @brief Requested page size
 * @chinese 请求分页大小
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to 20; must be positive.
 * [CN]: 默认20，必须为正。
 */
@property (nonatomic, assign) NSInteger pageSize;
@end

/**
 * @brief Dates with cloud records
 * @chinese 存在云记录的日期查询
 */
@interface TSAICloudHistoryDateQuery : NSObject <NSCopying>
/**
 * @brief Record category
 * @chinese 记录类别
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to Translation and applies only to date queries.
 * [CN]: 默认翻译，仅作用于日期查询。
 */
@property (nonatomic, assign) TSAICloudHistoryCategory category;
/**
 * @brief Filter dates lacking a meeting summary
 * @chinese 筛选未生成会议纪要的单元日期
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to NO; this does not retrieve a summary.
 * [CN]: 默认NO，不表示获取纪要正文。
 */
@property (nonatomic, assign) BOOL onlyWithoutMeetingSummary;
/**
 * @brief Inclusive start date
 * @chinese 包含的开始日期
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional yyyy-MM-dd.
 * [CN]: 可空yyyy-MM-dd。
 */
@property (nonatomic, copy, nullable) NSString *startDateString;
/**
 * @brief Inclusive end date
 * @chinese 包含的结束日期
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional yyyy-MM-dd.
 * [CN]: 可空yyyy-MM-dd。
 */
@property (nonatomic, copy, nullable) NSString *endDateString;
@end

/**
 * @brief One cloud record to append
 * @chinese 一条待新增云记录
 */
@interface TSAICloudHistoryEntryInput : NSObject <NSCopying>
/**
 * @brief Source language code
 * @chinese 源语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional; the service contract decides accepted codes.
 * [CN]: 可空，合法编码依服务契约。
 */
@property (nonatomic, copy, nullable) NSString *sourceLanguageCode;
/**
 * @brief Target language code
 * @chinese 目标语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Optional; no language is guessed.
 * [CN]: 可空，不猜测语言。
 */
@property (nonatomic, copy, nullable) NSString *targetLanguageCode;
/**
 * @brief Original text
 * @chinese 原文
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required nonempty text.
 * [CN]: 必须为非空文本。
 */
@property (nonatomic, copy) NSString *sourceText;
/**
 * @brief Translated text
 * @chinese 译文
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required nonempty text.
 * [CN]: 必须为非空文本。
 */
@property (nonatomic, copy) NSString *translatedText;
/**
 * @brief Speaker identifier
 * @chinese 说话者标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required opaque value supplied by the host.
 * [CN]: 宿主提供的非空不透明标识。
 */
@property (nonatomic, copy) NSString *speakerIdentifier;
/**
 * @brief Original spoken time string
 * @chinese 原始说话时间字符串
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required yyyy-MM-dd HH:mm:ss; timezone remains explicit host policy.
 * [CN]: 必须为yyyy-MM-dd HH:mm:ss，时区由宿主明确管理。
 */
@property (nonatomic, copy) NSString *spokenTimeText;
@end

/**
 * @brief Append records to a cloud session
 * @chinese 向云会话新增记录
 */
@interface TSAICloudHistoryAppendRequest : NSObject <NSCopying>
/**
 * @brief Primary language code
 * @chinese 主要语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required; no default is inferred.
 * [CN]: 必填，不推断默认值。
 */
@property (nonatomic, copy) NSString *primaryLanguageCode;
/**
 * @brief Secondary language code
 * @chinese 另一语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required; no default is inferred.
 * [CN]: 必填，不推断默认值。
 */
@property (nonatomic, copy) NSString *secondaryLanguageCode;
/**
 * @brief Host session correlation identifier
 * @chinese 宿主会话关联标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required unique value; uniqueness is not server idempotency.
 * [CN]: 必须唯一，但不代表服务端幂等。
 */
@property (nonatomic, copy) NSString *sessionIdentifier;
/**
 * @brief Primary speaker identifier
 * @chinese 主要说话者标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required opaque host value.
 * [CN]: 宿主提供的非空不透明值。
 */
@property (nonatomic, copy) NSString *speakerIdentifier;
/**
 * @brief Entries to append
 * @chinese 待新增条目
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to empty; requests require at least one entry.
 * [CN]: 默认空，请求必须至少一项。
 */
@property (nonatomic, copy) NSArray<TSAICloudHistoryEntryInput *> *entries;
@end

/**
 * @brief Rename one cloud session
 * @chinese 重命名一个云会话
 */
@interface TSAICloudHistoryRenameRequest : NSObject <NSCopying>
/**
 * @brief Server session record identifier
 * @chinese 服务端会话记录标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required real server ID.
 * [CN]: 必填真实服务端ID。
 */
@property (nonatomic, copy) NSString *sessionRecordIdentifier;
/**
 * @brief New display name
 * @chinese 新的显示名称
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Required nonempty name.
 * [CN]: 必须非空。
 */
@property (nonatomic, copy) NSString *name;
@end

/**
 * @brief Neutral cloud session or entry snapshot
 * @chinese 中立云会话或条目快照
 */
@interface TSAICloudHistoryRecord : NSObject <NSCopying>
/**
 * @brief Record kind
 * @chinese 记录种类
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Assigned from the queried endpoint.
 * [CN]: 由查询端点决定。
 */
@property (nonatomic, assign) TSAICloudHistoryRecordKind kind;
/**
 * @brief Server record identifier
 * @chinese 服务端记录标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Nil when absent; never generated by the client.
 * [CN]: 服务未返回时为空，客户端不伪造。
 */
@property (nonatomic, copy, nullable) NSString *recordIdentifier;
/**
 * @brief Parent session record identifier
 * @chinese 父会话记录标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: May be absent in a service row.
 * [CN]: 服务条目可能未提供。
 */
@property (nonatomic, copy, nullable) NSString *sessionRecordIdentifier;
/**
 * @brief Host correlation identifier echoed by the service
 * @chinese 服务回传的宿主关联标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Not a cloud record ID or an idempotency guarantee.
 * [CN]: 不是云记录ID，也不保证幂等。
 */
@property (nonatomic, copy, nullable) NSString *sessionIdentifier;
/**
 * @brief Session display name
 * @chinese 会话显示名称
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Nil when absent.
 * [CN]: 未提供时为空。
 */
@property (nonatomic, copy, nullable) NSString *name;
/**
 * @brief Linked meeting identifier
 * @chinese 关联会议标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: An identifier is not completed meeting content.
 * [CN]: 标识不代表已取得会议正文。
 */
@property (nonatomic, copy, nullable) NSString *meetingIdentifier;
/**
 * @brief Source or primary language code
 * @chinese 源语言或主要语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Preserves the endpoint value.
 * [CN]: 保留端点原值。
 */
@property (nonatomic, copy, nullable) NSString *sourceLanguageCode;
/**
 * @brief Target or secondary language code
 * @chinese 目标或另一语言编码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Preserves the endpoint value.
 * [CN]: 保留端点原值。
 */
@property (nonatomic, copy, nullable) NSString *targetLanguageCode;
/**
 * @brief Original text snapshot
 * @chinese 原文快照
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Nil when absent.
 * [CN]: 未提供时为空。
 */
@property (nonatomic, copy, nullable) NSString *sourceText;
/**
 * @brief Translation snapshot
 * @chinese 译文快照
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Nil when absent.
 * [CN]: 未提供时为空。
 */
@property (nonatomic, copy, nullable) NSString *translatedText;
/**
 * @brief Speaker identifier
 * @chinese 说话者标识
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: No role is guessed.
 * [CN]: 不推断角色。
 */
@property (nonatomic, copy, nullable) NSString *speakerIdentifier;
/**
 * @brief Unmodified service date-time string
 * @chinese 未转换的服务日期时间字符串
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Timezone is not inferred or converted to a timestamp.
 * [CN]: 不推断时区，也不猜测时间戳单位。
 */
@property (nonatomic, copy, nullable) NSString *recordTimeText;
@end

/**
 * @brief One cloud page with a preserved total
 * @chinese 保留总数的一页云记录
 */
@interface TSAICloudHistoryPage : NSObject <NSCopying>
/**
 * @brief Returned record snapshots
 * @chinese 返回的记录快照
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Defaults to empty; only validated successful responses produce a page.
 * [CN]: 默认空，仅通过校验的成功响应产生分页结果。
 */
@property (nonatomic, copy) NSArray<TSAICloudHistoryRecord *> *records;
/**
 * @brief Service-reported total
 * @chinese 服务报告的总数
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Nonnegative; not a snapshot-consistency guarantee.
 * [CN]: 非负，不保证跨页快照一致。
 */
@property (nonatomic, assign) NSInteger totalCount;
/**
 * @brief Requested page number
 * @chinese 请求页码
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Copied from the accepted request.
 * [CN]: 来自已接受请求。
 */
@property (nonatomic, assign) NSInteger pageNumber;
/**
 * @brief Requested page size
 * @chinese 请求分页大小
 *
 * @discussion
 * [EN]: Copied into the owning request or result snapshot.
 * [CN]: 保存于所属请求或结果快照。
 *
 * @note
 * [EN]: Copied from the accepted request; no hasMore is fabricated.
 * [CN]: 来自已接受请求，不伪造hasMore。
 */
@property (nonatomic, assign) NSInteger pageSize;
@end

NS_ASSUME_NONNULL_END
