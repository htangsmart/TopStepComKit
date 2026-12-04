#import <Foundation/Foundation.h>

#import "TSAIContractDefines.h"
#import "TSAINativeSpeechPlaybackModels.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Native speech playback observation delivered on the main thread
 * @chinese 主线程交付的原生播报观测
 *
 * @param event
 * EN: State belonging to the exact task.
 * CN: 精确任务所属的状态。
 */
typedef void (^TSAINativeSpeechPlaybackEventBlock)(TSAINativeSpeechPlaybackEvent *event);
/**
 * @brief Exactly-once terminal callback delivered on the main thread
 * @chinese 主线程精确一次交付的终态回调
 *
 * @param report
 * EN: Terminal report; optional playback file observations remain explicitly provisional.
 * CN: 终态报告；可选播报文件观测显式保留待验证状态。
 *
 * @param error
 * EN: Safe error for rejection, failure or cancellation; nil after normal finish or stop.
 * CN: 拒绝、失败或取消的安全错误；正常结束或主动停止时为 nil。
 */
typedef void (^TSAINativeSpeechPlaybackCompletionBlock)(TSAINativeSpeechPlaybackReport *report,
                                                       NSError * _Nullable error);
/**
 * @brief Provider-owned native speech playback
 * @chinese 由 Provider 持有的原生语音播报
 */
@protocol TSAINativeSpeechPlaybackInterface <NSObject>
/**
 * @brief Whether native speech playback is available
 * @chinese 是否具备原生语音播报能力
 *
 * @return
 * EN: YES when this Provider has an installed native playback implementation.
 * CN: 已安装原生播报实现时返回 YES。
 */
- (BOOL)isNativeSpeechPlaybackSupported;
/**
 * @brief Start speech synthesis and native playback
 * @chinese 启动语音合成及原生播报
 *
 * @param text
 * EN: Nonempty text.
 * CN: 非空播报文本。
 *
 * @param config
 * EN: Configuration copied before asynchronous work; outputFileName requests playback-associated file output.
 * CN: 在异步执行前复制的配置；outputFileName请求播报附带的文件输出。
 *
 * @param onEvent
 * EN: Optional main-thread observations.
 * CN: 可选的主线程状态观测。
 *
 * @param completion
 * EN: Main-thread callback invoked exactly once, including rejection or cancellation.
 * CN: 主线程精确一次回调，包含拒绝和取消。
 *
 * @return
 * EN: Stable client task identifier returned before callbacks.
 * CN: 在回调前同步返回的稳定客户端任务标识。
 */
- (NSString *)startNativeSpeechPlaybackWithText:(NSString *)text
                                         config:(TSAINativeSpeechPlaybackConfig *)config
                                        onEvent:(nullable TSAINativeSpeechPlaybackEventBlock)onEvent
                                     completion:(nullable TSAINativeSpeechPlaybackCompletionBlock)completion;
/**
 * @brief Pause one exact task
 * @chinese 暂停精确匹配的任务
 *
 * @param taskId
 * EN: Owning task identifier.
 * CN: 所属任务标识。
 *
 * @param completion
 * EN: Main-thread result for accepting the operation.
 * CN: 主线程交付操作受理结果。
 */
- (void)pauseNativeSpeechPlaybackWithTaskId:(NSString *)taskId completion:(nullable TSAICompletionBlock)completion;
/**
 * @brief Resume one exact task
 * @chinese 恢复精确匹配的任务
 *
 * @param taskId
 * EN: Owning task identifier.
 * CN: 所属任务标识。
 *
 * @param completion
 * EN: Main-thread result for accepting the operation.
 * CN: 主线程交付操作受理结果。
 */
- (void)resumeNativeSpeechPlaybackWithTaskId:(NSString *)taskId completion:(nullable TSAICompletionBlock)completion;
/**
 * @brief Stop only the matching task
 * @chinese 仅停止匹配任务
 *
 * @param taskId
 * EN: Owning identifier; stale identifiers have no effect.
 * CN: 所属标识；旧标识无副作用。
 */
- (void)stopNativeSpeechPlaybackWithTaskId:(NSString *)taskId;
@end

/**
 * @brief Native playback service implemented by a Provider leaf
 * @chinese Provider 叶子实现的原生播报服务
 */
@protocol TSAINativeSpeechPlaybackProvider <TSAINativeSpeechPlaybackInterface>
/**
 * @brief Cancel owned tasks during Context teardown
 * @chinese Context 结束时取消本服务持有的任务
 */
- (void)cancelAllTasks;
@end

NS_ASSUME_NONNULL_END
