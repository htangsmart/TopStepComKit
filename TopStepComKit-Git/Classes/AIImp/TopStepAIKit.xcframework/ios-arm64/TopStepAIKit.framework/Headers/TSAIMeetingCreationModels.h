#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Existing input accepted by meeting creation
 * @chinese 会议创建接受的已有输入
 */
typedef NS_ENUM(NSInteger, TSAIMeetingCreationInputType) {
    TSAIMeetingCreationInputTypeFile = 0,
    TSAIMeetingCreationInputTypeTranscript,
};

/**
 * @brief One existing transcript segment
 * @chinese 一段已有转写内容
 */
@interface TSAIMeetingTranscriptSegment : NSObject <NSCopying>
/**
 * @brief Speaker index
 * @chinese 说话者索引
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Nonnegative; defaults to 0, as documented by the SDK.
 * [CN]: 非负，默认0，按SDK文档编码。
 */
@property (nonatomic, assign) NSInteger speakerIndex;
/**
 * @brief Transcript text
 * @chinese 转写文本
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Required nonempty text; not a vendor JSON string.
 * [CN]: 必须非空，不是厂商JSON字符串。
 */
@property (nonatomic, copy) NSString *text;
@end

/**
 * @brief Create a meeting from a file or transcript segments
 * @chinese 由文件或转写分段创建会议
 */
@interface TSAIMeetingCreationRequest : NSObject <NSCopying>
/**
 * @brief Input kind
 * @chinese 输入种类
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Defaults to File; the two input forms are mutually exclusive.
 * [CN]: 默认文件，两类输入互斥。
 */
@property (nonatomic, assign) TSAIMeetingCreationInputType inputType;
/**
 * @brief Meeting title
 * @chinese 会议标题
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Required nonempty title.
 * [CN]: 必须非空。
 */
@property (nonatomic, copy) NSString *title;
/**
 * @brief Local source file URL
 * @chinese 本地源文件地址
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Required for File; keep readable until the operation has copied it.
 * [CN]: 文件输入时必填，操作复制完成前保持可读。
 */
@property (nonatomic, copy, nullable) NSURL *sourceFileURL;
/**
 * @brief Structured transcript segments
 * @chinese 结构化转写分段
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Required for Transcript; encoded as documented speaker/text JSON.
 * [CN]: 分段输入时必填，编码为文档的speaker/text JSON。
 */
@property (nonatomic, copy) NSArray<TSAIMeetingTranscriptSegment *> *transcriptSegments;
@end

/**
 * @brief Upload byte progress without fabricated processing percentage
 * @chinese 不伪造处理百分比的上传字节进度
 */
@interface TSAIMeetingCreationProgress : NSObject <NSCopying>
/**
 * @brief Client operation identifier
 * @chinese 客户端任务标识
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Never a server meeting ID.
 * [CN]: 不是服务端会议ID。
 */
@property (nonatomic, copy) NSString *taskId;
/**
 * @brief Observed uploaded bytes
 * @chinese 观察到的上传字节数
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Nonnegative and reported by the SDK.
 * [CN]: 由SDK报告的非负值。
 */
@property (nonatomic, assign) int64_t uploadedBytes;
/**
 * @brief Observed upload total
 * @chinese 观察到的上传总字节数
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Zero may mean unavailable; not service processing progress.
 * [CN]: 零可能表示未知，不代表服务端处理进度。
 */
@property (nonatomic, assign) int64_t totalBytes;
@end

/**
 * @brief Accepted meeting creation result without a completed summary
 * @chinese 不冒充纪要完成的会议创建结果
 */
@interface TSAIMeetingCreationResult : NSObject <NSCopying>
/**
 * @brief Client operation identifier
 * @chinese 客户端任务标识
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Matches the identifier returned by create.
 * [CN]: 与创建方法返回标识一致。
 */
@property (nonatomic, copy) NSString *taskId;
/**
 * @brief Actual server meeting identifier
 * @chinese 真实服务端会议标识
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Required on success; not a resumable upload file ID.
 * [CN]: 成功时必有，不是可恢复上传文件ID。
 */
@property (nonatomic, copy) NSString *meetingIdentifier;
/**
 * @brief Actual presentation URL when provided
 * @chinese 实际提供的展示地址
 *
 * @discussion
 * [EN]: Part of the copied request or result snapshot.
 * [CN]: 所属请求或结果快照的一部分。
 *
 * @note
 * [EN]: Nil unless the service supplies a documented URL; no host is guessed.
 * [CN]: 服务未提供明确地址时为空，不猜主机名。
 */
@property (nonatomic, copy, nullable) NSURL *presentationURL;
@end

NS_ASSUME_NONNULL_END
