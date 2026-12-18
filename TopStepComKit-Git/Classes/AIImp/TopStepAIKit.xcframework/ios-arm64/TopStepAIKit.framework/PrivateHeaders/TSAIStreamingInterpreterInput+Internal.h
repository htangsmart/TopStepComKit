#import <Foundation/Foundation.h>

@class TSAIInterpreterConfig;
@class TSAIInterpreterAudioSession;
@protocol TSAIExternalPCMInterpreterProvider;

NS_ASSUME_NONNULL_BEGIN

/** @brief Ordered, bounded input for one continuous interpreter.
 * @chinese 单场连续同传的有序输入与尾包屏障。 */
@interface TSAIStreamingInterpreterInput : NSObject

/** @brief Task snapshot. @chinese 任务配置副本。 */
@property (nonatomic, strong, readonly) TSAIInterpreterConfig *config;
/** @brief Dedicated audio graph. @chinese 专属音频会话。 */
@property (nonatomic, strong, readonly) TSAIInterpreterAudioSession *audioSession;
/** @brief Exact provider task. @chinese 本轮厂商任务标识。 */
@property (nonatomic, copy, nullable) NSString *providerIdentifier;
/** @brief Main queue failure notification. @chinese 主队列上报输入失败。 */
@property (nonatomic, copy, nullable) void (^failure)(NSError *error);
/** @brief Validate the activation before delivery. @chinese 交付前核验本轮身份。 */
@property (nonatomic, copy, nullable) BOOL (^isCurrent)(void);
/** @brief Reject live frames while explicitly paused. @chinese 仅真暂停时拒绝实时帧。 */
@property (atomic, assign, getter=isPaused) BOOL paused;
/** @brief Monotonic device input deadline. @chinese 首次停止起算的关麦截止时间。 */
@property (atomic, assign) NSTimeInterval closeDeadline;
/** @brief Whether capture was confirmed. @chinese 采集和输出均已确认。 */
@property (nonatomic, assign, readonly) BOOL ready;

/** @brief Initialize one bounded input. @chinese 初始化本轮输入。
 * @param config Frozen configuration. 本轮配置。
 * @param audioSession Task audio graph. 专属录放会话。
 * @param provider External input consumer. 识别接收方。
 * @return Task-scoped stream. 仅本轮有效的输入。 */
- (instancetype)initWithConfig:(TSAIInterpreterConfig *)config
                  audioSession:(TSAIInterpreterAudioSession *)audioSession
                      provider:(id<TSAIExternalPCMInterpreterProvider>)provider;

/** @brief Session monotonic time. @chinese 本场统一使用的单调时钟。
 * @return Elapsed seconds. 单调时间秒数。 */
- (NSTimeInterval)currentTime;
/** @brief Deliver a deadline callback on the main queue. @chinese 在主队列按统一截止时间回调。
 * @param deadline Absolute session time. 本场单调截止时间。
 * @param handler Action to execute. 到期处理。 */
- (void)scheduleDeadline:(NSTimeInterval)deadline handler:(dispatch_block_t)handler;

/** @brief Reserve capacity before crossing queues. @chinese 切换队列前预留容量。
 * @param data Mono PCM, 16 kHz. 单声道 16 kHz 音频。 */
- (void)offerPCM:(NSData *)data;
/** @brief Release buffered frames on the main queue. @chinese 在主队列放行首包。 */
- (void)confirmReady;
/** @brief Monitor confirmed Opus frames for interruptions.
 * @chinese 在确认设备开麦后监控上行中断。 */
- (void)watchDeviceInput;
/** @brief Drain admitted frames before EOF. @chinese 排空准入帧后发送结束标志。 */
- (void)finish;
/** @brief Drop queued frames without EOF. @chinese 失效后废弃剩余帧，不再发送结束标志。 */
- (void)discard;
@end

NS_ASSUME_NONNULL_END
