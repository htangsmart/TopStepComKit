#import <Foundation/Foundation.h>
#import "TSAIAssistantDefines.h"

@class TSAIChatConfig;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief SDK-independent state for one chat task
 * @chinese 单个聊天任务的独立状态
 */
@interface TSAIWoQiChatSession : NSObject

/**
 * @brief Frozen configuration
 * @chinese 冻结后的会话配置
 * @discussion
 * [EN]: Captured before asynchronous startup.
 * [CN]: 异步启动前保存。
 * @note
 * [EN]: Assigned by the capability provider.
 * [CN]: 由能力 Provider 设置。
 */
@property (nonatomic, copy) TSAIChatConfig *configuration;

/**
 * @brief Content receiver
 * @chinese 内容接收回调
 * @discussion
 * [EN]: Delivered on the main thread.
 * [CN]: 主线程回调。
 * @note
 * [EN]: Optional.
 * [CN]: 可空。
 */
@property (nonatomic, copy, nullable) TSAIChatContentBlock onContent;

/**
 * @brief Event receiver
 * @chinese 事件接收回调
 * @discussion
 * [EN]: Delivered on the main thread.
 * [CN]: 主线程回调。
 * @note
 * [EN]: Optional.
 * [CN]: 可空。
 */
@property (nonatomic, copy, nullable) TSAIChatEventBlock onEvent;

/**
 * @brief Terminal receiver
 * @chinese 任务终态回调
 * @discussion
 * [EN]: Protected by the one-shot terminal claim.
 * [CN]: 受单次终态闸门保护。
 * @note
 * [EN]: Optional.
 * [CN]: 可空。
 */
@property (nonatomic, copy, nullable) TSAIChatCompletionBlock completion;

/**
 * @brief Client task identifier
 * @chinese 客户端任务标识
 * @discussion
 * [EN]: Created before calling the vendor.
 * [CN]: 调用厂商前创建。
 * @note
 * [EN]: Immutable for this session.
 * [CN]: 会话内保持不变。
 */
@property (nonatomic, copy, readonly) NSString *taskIdentifier;

/**
 * @brief Session creation time
 * @chinese 会话创建时间
 * @discussion
 * [EN]: Used for the final report.
 * [CN]: 用于生成最终报告。
 * @note
 * [EN]: Set at construction.
 * [CN]: 构造时设置。
 */
@property (nonatomic, copy, readonly) NSDate *startTime;

/**
 * @brief Current zero-based round index
 * @chinese 当前从零开始的轮次序号
 * @discussion
 * [EN]: Changes when a distinct question is received.
 * [CN]: 收到不同提问时变化。
 * @note
 * [EN]: Initially zero.
 * [CN]: 初始为零。
 */
@property (nonatomic, assign, readonly) NSInteger roundIndex;

/** @brief Observed ASR or database identifier for the current question. @chinese 当前问题已有的实时识别标识或数据库记录标识。 */
@property (nonatomic, copy, readonly, nullable) NSString *currentQuestionIdentifier;
/** @brief Most recent accepted question text. @chinese 当前轮已接收的问题文本。 */
@property (nonatomic, copy, readonly, nullable) NSString *questionText;

/**
 * @brief Number of completed rounds
 * @chinese 已完成轮数
 * @discussion
 * [EN]: Counts only rounds with final text and playback end.
 * [CN]: 仅统计文本定稿且播放结束的轮次。
 * @note
 * [EN]: Initially zero.
 * [CN]: 初始为零。
 */
@property (nonatomic, assign, readonly) NSInteger completedRoundCount;

/**
 * @brief Whether the current answer text is final
 * @chinese 当前回答文本是否定稿
 * @discussion
 * [EN]: Set only from the vendor final marker.
 * [CN]: 仅根据厂商最终标志设置。
 * @note
 * [EN]: Reset for each question.
 * [CN]: 每个新提问重置。
 */
@property (nonatomic, assign) BOOL answerFinal;

/**
 * @brief Whether playback of this round actually started
 * @chinese 本轮播放是否真正开始
 * @discussion
 * [EN]: Set from the actual playback callback.
 * [CN]: 由实际播放回调设置。
 * @note
 * [EN]: Text arrival does not imply playback start.
 * [CN]: 文本到达不代表开始播放。
 */
@property (nonatomic, assign) BOOL playbackStarted;

/**
 * @brief Whether playback of this round ended
 * @chinese 本轮播放是否结束
 * @discussion
 * [EN]: Does not identify an untagged late vendor callback.
 * [CN]: 无法识别厂商不带标识的迟到回调。
 * @note
 * [EN]: Never inferred from a temporarily idle player.
 * [CN]: 不根据播放器暂时空闲推断。
 */
@property (nonatomic, assign) BOOL playbackEnded;

/**
 * @brief Whether playback was explicitly interrupted
 * @chinese 播放是否被明确打断
 * @discussion
 * [EN]: Interrupted playback never counts as normally completed.
 * [CN]: 中断播放不计为正常完整播放。
 * @note
 * [EN]: Reset only when a new question begins.
 * [CN]: 仅在新提问开始时重置。
 */
@property (nonatomic, assign) BOOL playbackInterrupted;

/**
 * @brief Whether this task stopped accepting input
 * @chinese 任务是否停止接受输入
 * @discussion
 * [EN]: Prevents appending audio after finishInput.
 * [CN]: 防止结束输入后继续送音频。
 * @note
 * [EN]: Reset when a continuous round completes.
 * [CN]: 多轮的本轮结束时重置。
 */
@property (nonatomic, assign) BOOL inputFinished;

/**
 * @brief Construct a session state
 * @chinese 创建会话状态
 * @param taskIdentifier
 * EN: Stable task identifier.
 * CN: 稳定的任务标识。
 * @return
 * EN: New session state.
 * CN: 新的会话状态。
 */
- (instancetype)initWithTaskIdentifier:(NSString *)taskIdentifier;

/**
 * @brief Observe a vendor question identifier
 * @chinese 接收厂商提问标识
 * @param questionIdentifier
 * EN: Vendor question identifier.
 * CN: 厂商提问标识。
 * @return
 * EN: YES for a distinct question.
 * CN: 新提问返回 YES。
 */
- (BOOL)observeQuestionIdentifier:(NSString *)questionIdentifier;

/**
 * @brief Associate a question callback with the current round
 * @chinese 将问题回调关联到当前轮，合并实时消息与数据库消息的标识
 * @param identifier
 * EN: Nonempty identifier from the callback source.
 * CN: 回调来源的非空标识。
 * @param source
 * EN: Stable source name: message or database.
 * CN: 固定来源名：message 或 database。
 * @return
 * EN: YES for the current round; NO for a retired or invalid identifier.
 * CN: 当前轮返回 YES；旧轮或无效标识返回 NO。
 */
- (BOOL)acceptQuestionIdentifier:(NSString *)identifier source:(NSString *)source;

/**
 * @brief Reject answer callbacks belonging to previous rounds
 * @chinese 拒绝已知属于旧轮的回答回调
 * @param identifier
 * EN: Message ID or database timestamp; empty IDs preserve the legacy stream.
 * CN: 消息 ID 或数据库时间戳；空值兼容旧实时回调。
 * @param source
 * EN: Stable callback source name.
 * CN: 固定的回调来源名。
 * @return
 * EN: YES if this answer can update the current round.
 * CN: 可以更新当前轮时返回 YES。
 */
- (BOOL)acceptAnswerIdentifier:(nullable NSString *)identifier source:(NSString *)source;

/**
 * @brief Deduplicate text and prevent partial updates after final delivery
 * @chinese 对文本去重，阻止最终结果被迟到的中间结果覆盖
 * @param text
 * EN: Cumulative question or answer text.
 * CN: 累计的问题或回答文本。
 * @param final
 * EN: Whether the vendor marked the text as final.
 * CN: 厂商是否确认文本定稿。
 * @param type
 * EN: Question or answer content type.
 * CN: 问题或回答内容类型。
 * @return
 * EN: YES if this update needs delivery.
 * CN: 需要交付该更新时返回 YES。
 */
- (BOOL)acceptText:(NSString *)text final:(BOOL)final type:(TSAIChatContentType)type;

/**
 * @brief Claim completion of the current round once
 * @chinese 仅一次认领当前轮完成
 * @return
 * EN: YES only when final text and playback end are both present.
 * CN: 文本定稿和播放结束均到达时返回 YES。
 */
- (BOOL)claimCompletedRound;

/**
 * @brief Claim terminal task delivery once
 * @chinese 仅一次认领任务终态通知
 * @return
 * EN: YES on the first claim.
 * CN: 首次认领返回 YES。
 */
- (BOOL)claimTerminalDelivery;

/**
 * @brief Split arbitrary PCM fragments into recommended 320-byte frames
 * @chinese 将任意 PCM 分片拼为建议的 320 字节帧
 * @param data
 * EN: PCM fragment, with no padding.
 * CN: 不补零的 PCM 分片。
 * @return
 * EN: Complete frames, retaining fewer than 320 bytes.
 * CN: 完整帧列表，保留不足 320 字节的尾部。
 */
- (NSArray<NSData *> *)consumePCMData:(NSData *)data;

/**
 * @brief Take remaining input without inventing samples
 * @chinese 取出剩余输入，不制造采样数据
 * @return
 * EN: Remaining bytes, possibly empty.
 * CN: 剩余字节，可为空。
 */
- (NSData *)takeRemainingPCMData;

@end

NS_ASSUME_NONNULL_END
