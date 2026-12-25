//
//  TSAIKitSpeechAdapter+Internal.h
//  TopStepAIKit
//
//  Created by Claude on 2026/10/16.
//

#import "TSAIKitSpeechAdapter.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSAIKitSpeechAdapter (Internal)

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
