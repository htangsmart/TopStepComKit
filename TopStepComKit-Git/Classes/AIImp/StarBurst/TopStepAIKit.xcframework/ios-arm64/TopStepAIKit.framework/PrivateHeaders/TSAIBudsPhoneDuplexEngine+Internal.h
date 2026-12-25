//
//  TSAIBudsPhoneDuplexEngine+Internal.h
//  TopStepAIKit
//

#import "TSAIBudsSystemAudioDriver+Private.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief A phone microphone graph with optional simultaneous reply playback.
 * @chinese 手机麦音频图，按住说话只采集，畅聊同时采集与播放。
 */
@interface TSAIBudsPhoneDuplexEngine : NSObject <TSAIBudsDuplexAudioEngine>

/**
 * @brief Whether the accepted input preference is waiting for the active route to change.
 * @chinese 系统已接受首选输入，正在等待实际端口切换。
 *
 * @discussion
 * [EN]: Retry start on this instance after a route notification, or stop to cancel.
 * [CN]: 在路由通知后对同一实例再次调用启动，或通过停止取消。
 *
 * @note
 * [EN]: No audio graph exists during this wait.
 * [CN]: 等待期间尚未建立音频图。
 */
@property (nonatomic, assign, readonly) BOOL waitingForPreferredInput;

/**
 * @brief Create a stopped engine for the resolved chat output.
 * @chinese 为畅聊已解析的输出路由创建待启动引擎。
 *
 * @param outputChannel
 * EN: A2DP or system default.
 * CN: A2DP 或跟随系统。
 *
 * @return
 * EN: A stopped duplex engine.
 * CN: 尚未启动的双工引擎。
 */
- (instancetype)initWithOutputChannel:(TSAIAudioOutputChannel)outputChannel;
/**
 * @brief Bind the graph to its driver's execution path.
 * @chinese 将图绑定到对应驱动的执行路径。
 *
 * @param outputChannel A2DP or system default. A2DP 或跟随系统。
 * @param synchronousFallback Use the legacy phone-chat queue. 使用手机麦畅聊的同步兼容队列。
 * @return A stopped engine. 尚未启动的双工引擎。
 */
- (instancetype)initWithOutputChannel:(TSAIAudioOutputChannel)outputChannel
                  synchronousFallback:(BOOL)synchronousFallback;

/**
 * @brief Fix the graph's role before accessing any audio nodes.
 * @chinese 在访问音频节点之前确定本轮采集图是否需要同时播放。
 * @param outputChannel EN: Requested reply route. CN: 本轮请求的回复路由。
 * @param synchronousFallback EN: Use the legacy queue. CN: 使用同步兼容队列。
 * @param captureOnly EN: Omit voice processing and playback. CN: 仅采集，不配置语音处理和播放器。
 * @return EN: A stopped engine. CN: 待启动的引擎。
 */
- (instancetype)initWithOutputChannel:(TSAIAudioOutputChannel)outputChannel
                  synchronousFallback:(BOOL)synchronousFallback
                          captureOnly:(BOOL)captureOnly NS_DESIGNATED_INITIALIZER;

/**
 * @brief Queue shared by synchronous phone-chat drivers and their graphs.
 * @chinese 手机麦畅聊同步驱动与音频图共用的串行队列。
 * @return The fallback queue. 同步兼容队列。
 */
+ (dispatch_queue_t)fallbackQueue;

/**
 * @brief Complete an operation inline or synchronously on the fallback queue.
 * @chinese 在同步兼容队列内直接执行，在外部同步等待本次操作完成。
 * @param work Work belonging to the synchronous driver. 同步驱动的操作。
 */
+ (void)performFallbackSync:(dispatch_block_t)work;
- (instancetype)init NS_UNAVAILABLE;
@end

NS_ASSUME_NONNULL_END
