//
//  TSAIAudioRecordProvider.h
//  TopStepAIKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSAIContractDefines.h"
#import "TSAudioRecordBlocks.h"
#import "TSAudioRecordDefines.h"
#import "TSAIAudioRecordSessionResult.h"

@class TSAIAudioRecordConfig;
@class TSAIAudioRecordInputReadiness;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Audio recording provider
 * @chinese 录音功能接口
 *
 * @discussion
 * [EN]: Provides local audio processing. The transaction service owns device requests and acknowledgements.
 * [CN]: Provider 负责本地音频处理，设备请求和应答归录音事务服务管理。
 */
@protocol TSAIAudioRecordProvider <NSObject>

/**
 * @brief Check whether AI audio recording is supported
 * @chinese 检查是否支持 AI 录音
 *
 * @return
 * EN: YES if the current platform and device support AI audio recording
 * CN: 当前平台与设备支持 AI 录音时返回 YES
 */
- (BOOL)isSupportAIAudioRecording;

/**
 * @brief Check whether call audio recording is supported
 * @chinese 检查是否支持通话录音
 *
 * @return
 * EN: YES if the current platform and device support call-scene audio recording
 * CN: 当前平台与设备支持通话场景录音时返回 YES
 */
- (BOOL)isSupportCallAudioRecording;

/**
 * @brief Check whether normal audio recording is supported
 * @chinese 检查是否支持普通录音
 *
 * @return
 * EN: YES if the current platform and device support normal audio recording
 * CN: 当前平台与设备支持普通录音时返回 YES
 */
- (BOOL)isSupportNormalAudioRecording;

/**
 * @brief Set maximum duration for normal audio recording
 * @chinese 设置普通录音最大时长
 *
 * @param maximumDuration
 * EN: Maximum duration in minutes, valid range is 1~240
 * CN: 最大录音时长，单位分钟，有效范围 1~240
 *
 * @param completion
 * EN: Callback invoked when the setting command finishes
 * CN: 设置命令完成时回调
 */
- (void)setNormalAudioRecordingMaximumDuration:(NSUInteger)maximumDuration
                                    completion:(TSAICompletionBlock)completion;

/**
 * @brief Get maximum duration for normal audio recording
 * @chinese 获取普通录音最大时长
 *
 * @param completion
 * EN: Callback invoked when the query finishes
 * CN: 查询完成时回调
 */
- (void)getNormalAudioRecordingMaximumDuration:(nullable TSAudioRecordMaximumDurationResultBlock)completion;

/**
 * @brief Start normal audio recording
 * @chinese 开始普通录音
 *
 * @param startCompletion
 * EN: Callback invoked when the start command finishes
 * CN: 开始录音命令完成时回调
 *
 * @param finishHandler
 * EN: Callback invoked when the current recording session ends
 * CN: 当前录音会话结束时回调
 */
- (void)startNormalAudioRecording:(TSAICompletionBlock)startCompletion
                    finishHandler:(nullable TSAudioRecordFinishHandler)finishHandler;

/**
 * @brief Stop normal audio recording
 * @chinese 停止普通录音
 *
 * @param completion
 * EN: Callback invoked when the stop command finishes
 * CN: 停止录音命令完成时回调
 */
- (void)stopNormalAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Start AI audio recording with configuration
 * @chinese 通过配置开始 AI 录音
 *
 * @param config
 * EN: AI audio recording session configuration. When nil, implementation uses `TSAIAudioRecordConfig.defaultConfig`
 * CN: AI 录音会话配置。为 nil 时实现层使用 `TSAIAudioRecordConfig.defaultConfig`
 *
 * @param startCompletion
 * EN: Callback invoked when the start command finishes
 * CN: 开始录音命令完成时回调
 *
 * @param didReceiveAudioData
 * EN: Callback invoked when device reports real-time decoded audio data
 * CN: 设备上报实时解码音频数据时回调
 *
 * @param didReceiveSessionResult
 * EN: The only channel for AI semantic results: transcript, event, runtime error, and final report.
 *     The Finish result represents AI session completion and is independent of the audio stream finish callback.
 * CN: AI 语义结果唯一通道：转写、事件、运行期错误和最终报告。
 *     Finish 结果表示 AI 会话完成，与底层音频流结束回调相互独立。
 *
 * @param finishHandler
 * EN: Callback invoked when the underlying audio stream ends; this does not mean ASR is complete.
 * CN: 底层音频流结束时回调；不代表 ASR 或 AI 会话已结束。
 */
- (void)startAIAudioRecordingWithConfig:(nullable TSAIAudioRecordConfig *)config
                        startCompletion:(TSAICompletionBlock)startCompletion
                    didReceiveAudioData:(nullable TSAudioRecordDataReceivedBlock)didReceiveAudioData
                didReceiveSessionResult:(nullable TSAIAudioRecordSessionResultHandler)didReceiveSessionResult
                          finishHandler:(nullable TSAudioRecordFinishHandler)finishHandler;

/**
 * @brief Stop AI audio recording
 * @chinese 停止 AI 录音
 *
 * @param completion
 * EN: Callback invoked when the stop command finishes
 * CN: 停止录音命令完成时回调
 */
- (void)stopAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Cancel every task owned by this capability Provider
 * @chinese 取消当前能力 Provider 持有的全部任务
 */
- (void)cancelAllTasks;

@optional
/** @brief Supports live transcript events during capture @chinese 支持采音期间返回逐句转写
 * @return YES when real-time recording transcription is available. 支持实时转写时返回 YES。
 */
- (BOOL)supportsLiveRecordingTranscripts;

/**
 * @brief Accept App-captured PCM for the active App-supplied recording
 * @chinese 为当前由 App 提供音频的录音接收 App 采集的 PCM
 * @param pcmData EN: 16 kHz mono Int16LE PCM. CN: 16 kHz 单声道 Int16LE PCM。
 * @param error EN: Rejection reason. CN: 拒绝原因。
 * @return EN: YES when queued; thread-safe. CN: 已入队返回 YES，线程安全。
 */
- (BOOL)appendAIAudioRecordingPCMData:(NSData *)pcmData
                                error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Queue PCM only for the original local recording input.
 * @chinese 只向原录音输入排队提交 PCM。
 * @param pcmData 16 kHz mono Int16LE PCM / 16 kHz 单声道 Int16LE 音频。
 * @param inputReadiness Original input token, nil for provider-only capture / 原输入凭据，仅独立本地采集可为空。
 * @param error Rejection reason / 拒绝原因。
 * @return YES if accepted by the original input / 原输入接受时返回 YES。
 */
- (BOOL)appendAIAudioRecordingPCMData:(NSData *)pcmData
                       inputReadiness:(nullable TSAIAudioRecordInputReadiness *)inputReadiness
                                error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Pause the active AI recording locally
 * @chinese 在本地暂停当前 AI 录音
 * @param completion EN: Fails when nothing is recording or already paused. CN: 无录音或已暂停时失败。
 */
- (void)pauseAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Effective recording position of the active AI recording
 * @chinese 当前 AI 录音的有效录音位置
 *
 * [EN]: Seconds spent in the Recording state, excluding paused time; frozen while
 *       paused and reset to 0 when the recording ends. Sent to the device as the
 *       App-side position when pause/resume is synchronized.
 * [CN]: 处于录音中状态的累计秒数，不含暂停时间；暂停期间冻结，录音结束归零。
 *       同步暂停/继续时作为 App 侧录音位置发给设备。
 *
 * @return EN: Position in seconds, 0 when nothing is recording. CN: 位置（秒），无录音时为 0。
 */
- (NSTimeInterval)aiAudioRecordingPosition;

/**
 * @brief Resume the locally paused AI recording
 * @chinese 继续本地已暂停的 AI 录音
 * @param completion EN: Fails when the recording is not paused. CN: 未暂停时失败。
 */
- (void)resumeAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Handle a local recording interruption.
 * @chinese 处理本地录音中断。
 * @param reason Interruption reason / 中断原因
 */
- (void)handleDeviceAudioRecordingInterruptionWithReason:(TSAIAudioRecordInterruptReason)reason;

/**
 * @brief Handle the original device error.
 * @chinese 保留设备中断的原始错误。
 * @param reason Interruption reason / 中断原因
 * @param error Original device error / 设备原始错误
 */
- (void)handleDeviceAudioRecordingInterruptionWithReason:(TSAIAudioRecordInterruptReason)reason
                                                  error:(nullable NSError *)error;

/** @brief End recordings bound to the disconnected device connection.
 * @chinese 结束绑定到本次已断开设备连接的录音。
 */
- (void)handleRecordingDeviceDisconnected;

@end

NS_ASSUME_NONNULL_END
