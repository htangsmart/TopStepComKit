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
#import "TSAIAudioRecordDeviceRequest.h"

@class TSAIAudioRecordConfig;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief How a device pause/resume request should be handled
 * @chinese 设备暂停/继续请求的处置方式
 */
typedef NS_ENUM(NSInteger, TSAIAudioRecordDeviceRequestDisposition) {
    /// EN: Forward to the App so it decides and performs the change. CN: 转发 App，由 App 决定并执行。
    TSAIAudioRecordDeviceRequestDispositionForward = 0,
    /// EN: Already in the requested state; answer the device with the current state and position, App not involved.
    /// CN: 已处于请求的状态；用当前状态与位置应答设备，不打扰 App。
    TSAIAudioRecordDeviceRequestDispositionAcknowledgeOnly = 1,
    /// EN: Recording is finishing or absent; drop the request, the stop command settles the device.
    /// CN: 录音收尾中或不存在；丢弃请求，由停止指令收场。
    TSAIAudioRecordDeviceRequestDispositionIgnore = 2,
};

/**
 * @brief Audio recording provider
 * @chinese 录音功能接口
 *
 * @discussion
 * [EN]: This protocol contains legacy normal recording APIs and AI recording APIs. AI recording supports both
 * app-initiated commands and device-initiated request callbacks.
 * [CN]: 该协议包含历史普通录音接口和 AI 录音接口。AI 录音同时支持 App 主动控制与设备主动请求回调。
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
 * @brief Report that AI audio recording has started successfully
 * @chinese 回报 AI 录音已成功开始
 *
 * @param scene
 * EN: Recording scene requested by device
 * CN: 设备请求的录音场景
 *
 * @param completion
 * EN: Callback invoked when the report command finishes
 * CN: 回报命令完成时回调
 */
- (void)reportAIAudioRecordingStartSuccessWithScene:(TSAIAudioRecordScene)scene
                                         completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Report that AI audio recording has stopped
 * @chinese 回报 AI 录音已停止
 *
 * @param completion
 * EN: Callback invoked when the report command finishes
 * CN: 回报命令完成时回调
 */
- (void)reportAIAudioRecordingStoppedWithCompletion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Register device request to start AI audio recording
 * @chinese 注册设备请求开始 AI 录音回调
 *
 * @param block
 * EN: Callback invoked when device requests to start AI audio recording
 * CN: 设备请求开始 AI 录音时触发的回调
 */
- (void)registerOnRequestStartAIAudioRecording:(nullable TSAIAudioRecordRequestStartBlock)block;

/**
 * @brief Register device request to stop AI audio recording
 * @chinese 注册设备请求停止 AI 录音回调
 *
 * @param block
 * EN: Callback invoked when device requests to stop AI audio recording
 * CN: 设备请求停止 AI 录音时触发的回调
 */
- (void)registerOnRequestStopAIAudioRecording:(nullable dispatch_block_t)block;

/**
 * @brief Register AI audio recording interrupt callback
 * @chinese 注册 AI 录音中断回调
 *
 * @param block
 * EN: Callback invoked when device reports that recording is interrupted
 * CN: 设备上报录音中断时触发的回调
 */
- (void)registerAIAudioRecordingDidInterrupt:(nullable TSAIAudioRecordInterruptBlock)block;

/**
 * @brief Register AI audio recording voice data callback
 * @chinese 注册 AI 录音语音数据回调
 *
 * @param block
 * EN: Callback invoked when device reports incremental Opus or PCM voice data
 * CN: 设备上报增量 Opus 或 PCM 语音数据时触发的回调
 */
- (void)registerOnAIAudioRecordingVoiceDataReceived:(nullable TSAudioRecordVoiceDataReceivedBlock)block;

/**
 * @brief Register AI audio recording state callback
 * @chinese 注册 AI 录音状态回调
 *
 * @param block
 * EN: Callback invoked when SDK-side AI recording state changes
 * CN: SDK 侧 AI 录音状态变化时触发的回调
 */
- (void)registerAIAudioRecordingStateDidChanged:(nullable TSAIAudioRecordStateBlock)block;

/**
 * @brief Handle a device request to start AI recording
 * @chinese 处理设备请求开始 AI 录音事件
 *
 * @param scene
 * EN: Requested recording scene
 * CN: 请求的录音场景
 */
- (void)handleDeviceRequestToStartAudioRecordingWithScene:(TSAIAudioRecordScene)scene;

/**
 * @brief Handle a device request to stop AI recording
 * @chinese 处理设备请求停止 AI 录音事件
 */
- (void)handleDeviceRequestToStopAudioRecording;

/**
 * @brief Handle a device-side AI recording interruption
 * @chinese 处理设备侧 AI 录音中断事件
 *
 * @param reason
 * EN: Normalized interruption reason
 * CN: 标准化中断原因
 */
- (void)handleDeviceAudioRecordingInterruptionWithReason:(TSAIAudioRecordInterruptReason)reason;

/**
 * @brief Handle incremental device recording audio
 * @chinese 处理设备侧增量录音音频
 *
 * @param opusData
 * EN: Opus audio data, when available
 * CN: 可用时的 Opus 音频数据
 *
 * @param pcmData
 * EN: PCM audio data, when available
 * CN: 可用时的 PCM 音频数据
 */
- (void)handleDeviceAudioRecordingDataWithOpusData:(nullable NSData *)opusData
                                           pcmData:(nullable NSData *)pcmData;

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
 * @brief Pause the active AI recording locally
 * @chinese 在本地暂停当前 AI 录音
 * @param completion EN: Fails when nothing is recording or already paused. CN: 无录音或已暂停时失败。
 */
- (void)pauseAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Decide how to handle a device pause/resume request
 * @chinese 决定设备暂停/继续请求的处置方式
 * @param paused EN: YES for a pause request, NO for resume. CN: 暂停请求为 YES，继续为 NO。
 * @return EN: Forward when actionable, AcknowledgeOnly when already in that state, Ignore when finishing or idle.
 *         CN: 可执行时转发；已处于该状态时仅应答；收尾中或无录音时忽略。
 */
- (TSAIAudioRecordDeviceRequestDisposition)dispositionForDeviceRequestToChangePauseState:(BOOL)paused;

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
 * @brief Register device start request callback carrying request details
 * @chinese 注册携带请求详情的设备开始录音回调
 * @param block EN: Callback with scene, input channel and identifier. CN: 携带场景、输入通道与标识的回调。
 */
- (void)registerOnDeviceRequestStartAIAudioRecording:(nullable TSAIAudioRecordDeviceRequestBlock)block;

/**
 * @brief Register device request to pause AI recording
 * @chinese 注册设备请求暂停 AI 录音回调
 * @param block EN: Callback invoked on the main thread. CN: 主线程触发的回调。
 */
- (void)registerOnRequestPauseAIAudioRecording:(nullable dispatch_block_t)block;

/**
 * @brief Register device request to resume AI recording
 * @chinese 注册设备请求继续 AI 录音回调
 * @param block EN: Callback invoked on the main thread. CN: 主线程触发的回调。
 */
- (void)registerOnRequestResumeAIAudioRecording:(nullable dispatch_block_t)block;

/**
 * @brief Handle a device start request with full request details
 * @chinese 处理携带完整请求详情的设备开始录音事件
 * @param request EN: Scene, input channel and identifier. CN: 场景、输入通道与标识。
 */
- (void)handleDeviceRequestToStartAudioRecording:(TSAIAudioRecordDeviceRequest *)request;

/**
 * @brief Handle a device request to pause AI recording
 * @chinese 处理设备请求暂停 AI 录音事件
 */
- (void)handleDeviceRequestToPauseAudioRecording;

/**
 * @brief Handle a device request to resume AI recording
 * @chinese 处理设备请求继续 AI 录音事件
 */
- (void)handleDeviceRequestToResumeAudioRecording;

@optional
/** 保留设备中断的结构化错误，兼容旧枚举入口。 */
- (void)handleDeviceAudioRecordingInterruptionWithReason:(TSAIAudioRecordInterruptReason)reason
                                                  error:(nullable NSError *)error;

/** @brief End recordings bound to the disconnected device connection.
 * @chinese 结束绑定到本次已断开设备连接的录音。
 */
- (void)handleRecordingDeviceDisconnected;

@end

NS_ASSUME_NONNULL_END
