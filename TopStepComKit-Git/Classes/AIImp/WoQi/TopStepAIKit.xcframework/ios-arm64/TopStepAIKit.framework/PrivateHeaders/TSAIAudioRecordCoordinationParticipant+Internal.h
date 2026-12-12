#import "TSAIAudioRecordProvider.h"
#import "TSAIAudioRecordInputReadiness+Internal.h"

NS_ASSUME_NONNULL_BEGIN
/// 支持单次设备协同输入就绪标记的本地录音 Provider；旧入口保持原有计时。
@protocol TSAIAudioRecordCoordinationParticipant <NSObject>
- (void)startAIAudioRecordingWithConfig:(nullable TSAIAudioRecordConfig *)config
                       inputReadiness:(nullable TSAIAudioRecordInputReadiness *)inputReadiness
                      startCompletion:(TSAICompletionBlock)startCompletion
                  didReceiveAudioData:(nullable TSAudioRecordDataReceivedBlock)didReceiveAudioData
              didReceiveSessionResult:(nullable TSAIAudioRecordSessionResultHandler)didReceiveSessionResult
                        finishHandler:(nullable TSAudioRecordFinishHandler)finishHandler;
@optional
/** @brief Close capture with its original reason and error.
 *  @chinese 保留原始原因和错误结束采集。
 *  @param reason Capture stop reason / 采集停止原因
 *  @param error Original capture failure / 原始采集错误
 *  @param completion Stop command completion / 停止指令完成回调 */
- (void)stopAIAudioRecordingWithReason:(TSAudioRecordStopReason)reason
                                 error:(nullable NSError *)error
                            completion:(TSAICompletionBlock)completion;
@end
NS_ASSUME_NONNULL_END
