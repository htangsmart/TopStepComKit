//
//  TSAIBudsAudioRecordProvider.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/27.
//

#import <Foundation/Foundation.h>
#import "TSAIAudioRecordProvider.h"

NS_ASSUME_NONNULL_BEGIN

@class TSAIAudioRecordInputReadiness;

/**
 * @brief AIBuds implementation of AI audio recording
 * @chinese AIBuds AI 录音能力实现
 */
@interface TSAIBudsAudioRecordProvider : NSObject <TSAIAudioRecordProvider>

/** @brief Allow recordings on the new device connection.
 * @chinese 新设备连接建立后允许登记本轮录音。
 */
- (void)handleRecordingDeviceConnected;

/** @brief Reevaluate recording authorization @chinese 鉴权变化时重新评估当前录音转写 */
- (void)notifyTranscriptionAuthorizationChanged;

/**
 * @brief Apply an external recording interruption to the original input.
 * @chinese 处理原输入的外部录音中断。
 *
 * @param reason
 * EN: Interrupt reason
 * CN: 中断原因
 * @param error EN: Original device error, if present. CN: 原设备错误，可为空。
 */
- (void)handleDeviceAudioRecordingInterruptionWithReason:(TSAIAudioRecordInterruptReason)reason
                                                  error:(nullable NSError *)error;

/**
 * @brief Deliver PCM to the matching recording input.
 * @chinese 仅向匹配本次录音凭据的输入交付 PCM。
 *
 * @param opusData
 * EN: Opus data
 * CN: Opus 数据
 *
 * @param pcmData
 * EN: PCM data
 * CN: PCM 数据
 * @param inputReadiness EN: Original managed input credential. CN: 受管录音的原输入凭据。
 */
- (void)handleDeviceAudioRecordingDataWithOpusData:(nullable NSData *)opusData
                                            pcmData:(nullable NSData *)pcmData
                                     inputReadiness:(nullable TSAIAudioRecordInputReadiness *)inputReadiness;

@end

NS_ASSUME_NONNULL_END
