//
//  TSAISpeechProvider+Internal.h
//  TopStepAIKit
//

#import "TSAISpeechProvider.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Feed one decoded mono 16 kHz Int16 frame to its original task.
 *  @chinese 将一帧已解码的 16 kHz 单声道 Int16 音频交给原识别任务。
 *  @param pcmData EN: PCM bytes. CN: PCM 数据。
 */
typedef void (^TSAIDeviceMicPCMInput)(NSData *pcmData);

/** @brief Signal that this recognizer can accept device input.
 *  @chinese 通知识别服务已就绪，此时才可向设备请求采集。
 *  @param taskId EN: Recognition task. CN: 识别任务标识。
 *  @param input EN: Task-bound PCM sink. CN: 仅本任务可用的音频入口。
 */
typedef void (^TSAIDeviceMicInputReadyBlock)(NSString *taskId, TSAIDeviceMicPCMInput input);

/** @brief Speech provider requiring externally supplied device PCM.
 *  @chinese 由宿主提供设备麦克风 PCM 的识别服务。
 */
@protocol TSAIDeviceMicPCMProvider <NSObject>

/**
 * @brief Start recognition and publish a single task-bound input when ready.
 * @chinese 启动识别，会话可写时仅交付一次该任务的音频入口。
 * @param config EN: Session configuration. CN: 会话配置快照。
 * @param onInputReady EN: Ready callback. CN: 可开始采集的回调。
 * @param onPartialResult EN: Partial transcript. CN: 中间识别结果。
 * @param completion EN: Terminal result. CN: 最终结果。
 * @return EN: Recognition task identifier. CN: 识别任务标识。
 */
- (NSString *)recognizeSpeechWithDeviceMicConfig:(TSAIASRDeviceMicConfig *)config
                                    onInputReady:(TSAIDeviceMicInputReadyBlock)onInputReady
                                 onPartialResult:(nullable TSAIASRPartialBlock)onPartialResult
                                      completion:(nullable TSAIASRDeviceMicCompletionBlock)completion;
@end

NS_ASSUME_NONNULL_END
