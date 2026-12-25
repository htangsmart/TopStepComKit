#import <Foundation/Foundation.h>

@protocol AIBudsAIAudioRecordingServiceAPI;

NS_ASSUME_NONNULL_BEGIN

/** @brief A single push-to-talk transcription using external PCM.
 *  @chinese 一次按住说话的外部 PCM 转写，所有回调异步投递到指定串行队列。
 */
@interface TSAIBudsChatTranscription : NSObject

/** @brief Called once when the local session supports external PCM.
 *  @chinese 本地会话支持外部送音后通知一次，此时不保证云端可写。
 */
@property (nonatomic, copy, nullable) dispatch_block_t onStarted;

/** @brief Called once after binding the session and confirming service connectivity.
 *  @chinese 外部会话已绑定且本轮服务已确认连接时通知一次，实际首帧由宿主确认。
 */
@property (nonatomic, copy, nullable) dispatch_block_t onReady;

/** @brief A revised snapshot of all sentences.
 *  @chinese 全部句子的累计字幕，可能再次修订。
 */
@property (nonatomic, copy, nullable) void (^onTranscript)(NSString *text);

/** @brief A released final question, empty input (both nil), or a failure.
 *  @chinese 归还资源后返回完整问题，无输入时均为空。超时只报告失败，实际占用继续隔离。
 */
@property (nonatomic, copy, nullable) void (^onFinish)(NSString * _Nullable text, NSError * _Nullable error);

/** @brief Bind one vendor service for the entire attempt.
 *  @chinese 固定本次尝试使用的厂商服务。
 *  @param service EN: External recording service. CN: 外部录音转写服务。
 *  @param callbackQueue EN: Serial delivery queue. CN: 回调串行队列。
 *  @return EN: A new attempt. CN: 新转写实例。
 */
- (instancetype)initWithService:(nullable id<AIBudsAIAudioRecordingServiceAPI>)service
                  callbackQueue:(dispatch_queue_t)callbackQueue NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/** @brief Acquire recognition and schedule startup.
 *  @chinese 获取识别资源并安排启动，未受理时不再回调。
 *  @param languageHint EN: BCP-47 language. CN: 原始语言标识。
 *  @param error EN: Immediate rejection. CN: 同步拒绝原因。
 *  @return EN: Whether accepted. CN: 是否受理。
 */
- (BOOL)startWithLanguageHint:(nullable NSString *)languageHint error:(NSError * _Nullable * _Nullable)error;

/** @brief Append the next mono 16 kHz Int16LE buffer.
 *  @chinese 顺序追加下一帧单声道音频。
 *  @param data EN: PCM bytes. CN: 音频字节。
 *  @return EN: Whether accepted. CN: 是否接纳。
 */
- (BOOL)appendPCM:(NSData *)data;

/** @brief Append audio and return the original failure if input was rejected.
 *  @chinese 追加音频，若被拒绝则同步返回导致输入关闭的首个错误。
 *  @param data EN: PCM bytes. CN: 音频字节。
 *  @param error EN: First failure, if any. CN: 首个错误，无错误时为空。
 *  @return EN: Whether accepted. CN: 是否接纳。
 */
- (BOOL)appendPCM:(NSData *)data error:(NSError * _Nullable * _Nullable)error;

/** @brief Append a buffer with an explicit sample offset.
 *  @chinese 校验样本连续性并追加音频。
 *  @param data EN: PCM bytes. CN: 音频字节。
 *  @param sampleOffset EN: First sample index. CN: 起始样本序号。
 *  @return EN: Whether accepted. CN: 是否接纳。
 */
- (BOOL)appendPCM:(NSData *)data sampleOffset:(NSUInteger)sampleOffset;

/** @brief Drain all accepted samples and finalize.
 *  @chinese 排完已接纳音频并等待转写结束。
 */
- (void)finish;

/** @brief Finalize at the exact exclusive sample boundary.
 *  @chinese 校验样本截止位置后等待转写结束。
 *  @param sampleOffset EN: First excluded sample. CN: 截止位置后首个样本序号。
 */
- (void)finishAtSampleOffset:(NSUInteger)sampleOffset;

/** @brief Drop unsent audio and cancel this attempt only.
 *  @chinese 丢弃未送音频，仅取消本次尝试。
 */
- (void)cancel;

@end

NS_ASSUME_NONNULL_END
