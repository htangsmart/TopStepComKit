//
//  TSAIKitSpeechAdapter+Internal.h
//  TopStepAIKit
//
//  Created by Claude on 2026/10/16.
//

#import "TSAIKitSpeechAdapter.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Device chat transport reserved by a single speech recognition task.
 *  @chinese 单个设备麦识别任务占用的设备对话通道。
 */
@interface TSAIDeviceMicCapture : NSObject

/** @brief Exact device request identifier. @chinese 本次设备请求标识。 */
@property (nonatomic, copy, readonly) NSString *requestIdentifier;

/** @brief Deliver decoded audio to the bound recognizer.
 *  @chinese 只向绑定的识别任务交付已解码的音频。
 *  @param pcmData EN: PCM bytes. CN: 音频数据。
 */
- (void)receivePCM:(nullable NSData *)pcmData;

/** @brief Finish input, or cancel it on interruption.
 *  @chinese 正常结束时保留识别结果，中断时取消。
 *  @param error EN: Interruption error, or nil to finish normally. CN: 中断错误，正常结束传 nil。
 */
- (void)endInputWithError:(nullable NSError *)error;

@end

@interface TSAIKitSpeechAdapter (Internal)

/** @brief Current device microphone owner, if any. @chinese 当前独占设备麦的识别任务。 */
@property (atomic, strong, readonly, nullable) TSAIDeviceMicCapture *deviceMicCapture;

/**
 * @brief Check the optional PCM entry point on the bound speech provider.
 * @chinese 检查构造时绑定的语音厂商是否提供一次性 PCM 识别。
 * @param checkAvailability EN: Query runtime capability after authorization. CN: 鉴权后再查询动态能力。
 * @return EN: YES if the provider can handle this request. CN: 厂商可处理请求时返回 YES。
 */
- (BOOL)tsai_supportsPCMRecognitionCheckingAvailability:(BOOL)checkAvailability;

/**
 * @brief Cancel every microphone recognition task (Context deactivation)
 * @chinese 取消所有麦克风识别任务（Context 停用时调用）
 */
- (void)tsai_cancelAllMicrophoneTasks;

@end

NS_ASSUME_NONNULL_END
