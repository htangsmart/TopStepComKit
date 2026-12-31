//
//  TSAudioRecordInterface.h
//  TopStepAIKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSAIContractDefines.h"
#import "TSAudioRecordBlocks.h"
#import "TSAudioRecordDefines.h"
#import "TSAIAudioRecordSpeakerSegment.h"
#import "TSAIAudioRecordSessionResult.h"
#import "TSAIAudioRecordDeviceRequest.h"

@class TSAIAudioRecordConfig;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Audio recording interface
 * @chinese 录音功能接口
 *
 * @discussion
 * [EN]: This protocol contains legacy normal recording APIs and AI recording APIs. AI recording supports both
 * app-initiated commands and device-initiated request callbacks.
 * [CN]: 该协议包含历史普通录音接口和 AI 录音接口。AI 录音同时支持 App 主动控制与设备主动请求回调。
 */
@protocol TSAudioRecordInterface <NSObject>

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
 * EN: Callback with the PCM actually consumed by the session: decoded device audio
 *     for Device, or the accepted App PCM for App
 * CN: 回调会话实际消费的 PCM：Device 时为设备解码音频，App 时为已接收的 App PCM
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
 * @brief Pause the active AI audio recording
 * @chinese 暂停当前 AI 录音
 *
 * @discussion
 * [EN]: Audio received while paused is dropped and not transcribed; the AI session
 *       stays open. When the device takes part and declares pause support, the
 *       pause command is sent to the device first and the App/SDK side pauses only
 *       after the device acknowledges; a rejected or lost acknowledgement leaves the
 *       recording running and fails this call. Otherwise only the App/SDK side pauses.
 *       Fails when no AI recording is active, it is already paused, or another
 *       pause/resume is still waiting for the device.
 * [CN]: 暂停期间收到的音频被丢弃、不做转写，AI 会话保持打开。设备参与且声明支持暂停时
 *       先向设备下发暂停并等待 ACK，ACK 成功后 App/SDK 侧才暂停；设备拒绝或无应答则
 *       录音继续、本次调用失败。否则仅 App/SDK 侧暂停。没有进行中的 AI 录音、已暂停、
 *       或上一次暂停/继续仍在等待设备时失败。
 *
 * @param completion
 * EN: Callback invoked when the pause finishes
 * CN: 暂停完成时回调
 */
- (void)pauseAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Resume a paused AI audio recording
 * @chinese 继续已暂停的 AI 录音
 *
 * @param completion
 * EN: Callback invoked when the resume finishes. Same ordering as pause: the device is
 *     asked first and the App/SDK side resumes after its acknowledgement. Fails when
 *     the recording is not paused.
 * CN: 继续完成时回调。顺序与暂停一致：先请求设备，ACK 后 App/SDK 侧再继续；录音未处于暂停态时失败
 */
- (void)resumeAIAudioRecording:(TSAICompletionBlock)completion;

/**
 * @brief Whether the connected device can pause and resume AI recording in sync
 * @chinese 已连接设备是否支持同步暂停/继续 AI 录音
 *
 * @return
 * EN: YES when the device declares pause/resume support; App-side pause works regardless
 * CN: 设备声明支持暂停/继续时返回 YES；App 侧暂停不受此影响
 */
- (BOOL)isDeviceAIAudioRecordingPauseResumeSupported;

/**
 * @brief Whether the connected device can display AI recording transcripts
 * @chinese 已连接设备是否支持显示 AI 录音转写文本
 *
 * @return
 * EN: YES when the device declares transcript display support
 * CN: 设备声明支持转写显示时返回 YES
 */
- (BOOL)isDeviceAIAudioRecordingTranscriptDisplaySupported;

/**
 * @brief Push App-captured PCM into the active AI recording
 * @chinese 向当前 AI 录音推送 App 采集的 PCM
 *
 * @param pcmData
 * EN: 16 kHz, mono, signed Int16 little-endian PCM. Length must be a non-zero
 *     multiple of 2 bytes.
 * CN: 16 kHz、单声道、有符号 Int16 小端 PCM，长度必须为非零的 2 字节整数倍。
 *
 * @param error
 * EN: Reason when the data is not accepted
 * CN: 数据未被接收时的原因
 *
 * @return
 * EN: YES when the data is queued for the active session. NO when the current
 *     recording does not use `TSAIAudioRecordInputSourceApp`, the local session
 *     is not ready yet, or the data is invalid; rejected data is dropped.
 * CN: 数据已进入当前会话时返回 YES。当前录音不是 `TSAIAudioRecordInputSourceApp`、
 *     本地会话尚未就绪或数据非法时返回 NO，被拒绝的数据直接丢弃。
 *
 * @discussion
 * [EN]: Thread-safe and non-blocking; may be called from an audio capture thread.
 *       Capture may begin before calling start: data is accepted as soon as the
 *       local session is ready, which happens before `startCompletion`. Silence
 *       must still be pushed continuously; the session ends with a timeout error
 *       when no PCM arrives for about 5 seconds after start or 10 seconds later on.
 * [CN]: 线程安全且不阻塞，可在音频采集线程调用。可以在调用 start 之前开始采集：
 *       本地会话就绪（早于 `startCompletion`）后即开始接收。静音时也必须持续推送；
 *       启动后约 5 秒内未收到首帧、或之后约 10 秒没有数据时，会话以超时错误结束。
 */
- (BOOL)appendAIAudioRecordingPCMData:(NSData *)pcmData
                                error:(NSError * _Nullable * _Nullable)error;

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
 * @note
 * [EN]: For Buds, use registerOnDeviceRequestStartAIAudioRecording: to obtain the original request.
 * [CN]: Buds 请使用 registerOnDeviceRequestStartAIAudioRecording: 获取原始请求，只接纳一次。
 *
 * @param block
 * EN: Callback invoked only after a device start request passes eligibility.
 *     Use it to call `startAIAudioRecordingWithConfig:...` for local
 *     preparation; open the recording UI only after `startCompletion`
 *     succeeds, when both App and device are active.
 * CN: 仅当设备开始请求通过启动资格校验后触发。收到后调用
 *     `startAIAudioRecordingWithConfig:...` 准备本地录音；只有
 *     `startCompletion` 成功、App 与设备均已激活后才能打开录音页面。
 */
- (void)registerOnRequestStartAIAudioRecording:(nullable TSAIAudioRecordRequestStartBlock)block;

/**
 * @brief Register device request to start AI audio recording with request details
 * @chinese 注册携带请求详情的设备请求开始 AI 录音回调
 *
 * @discussion
 * [EN]: When sourceRequest is present, pass that same object as expectedDeviceRequest.
 *       The identifier alone cannot accept a request from Buds. Wait for startCompletion before showing a recording state.
 * [CN]: 如果回调携带 sourceRequest，请将原对象赋给 expectedDeviceRequest。
 *       Buds 不能仅凭标识接纳请求。请在 startCompletion 成功后再显示录音中。
 *
 * @param block
 * EN: Callback invoked after a device start request passes eligibility. The request
 *     carries the scene and input channel. If sourceRequest is absent, pass the
 *     request identifier in `TSAIAudioRecordConfig.expectedDeviceRequestIdentifier`. Both this block
 *     and the scene-only block fire when registered.
 * CN: 设备开始请求通过启动资格校验后触发。请求携带场景和输入通道。
 *     仅当没有 sourceRequest 时，将请求标识填入 `TSAIAudioRecordConfig.expectedDeviceRequestIdentifier`。
 *     与仅带场景的回调同时注册时两者都会触发。
 */
- (void)registerOnDeviceRequestStartAIAudioRecording:(nullable TSAIAudioRecordDeviceRequestBlock)block;

/**
 * @brief Register device request to stop AI audio recording
 * @chinese 注册设备请求停止 AI 录音回调
 *
 * @discussion
 * [EN]: Buds automatically withdraws a pending request or closes the matching recording.
 *       This callback reports intent. A failed or unconfirmed microphone stop is reported as a
 *       recording-level Error via didReceiveSessionResult. A Finish report may still contain a file
 *       or transcripts. Check its error and ignore transcription-only events for microphone state.
 * [CN]: Buds 自动撤销待处理请求或关闭对应的录音。此回调仅表示停止意图。
 *       关麦失败或超时会通过 didReceiveSessionResult 返回录音级 Error。
 *       Finish 仍可能包含文件或转写，请检查 error。仅转写事件不表示关麦完成。
 *
 * @param block
 * EN: Callback invoked when device requests to stop AI audio recording
 * CN: 设备请求停止 AI 录音时触发的回调
 */
- (void)registerOnRequestStopAIAudioRecording:(nullable dispatch_block_t)block;

/**
 * @brief Register device request to pause AI audio recording
 * @chinese 注册设备请求暂停 AI 录音回调
 *
 * @param block
 * EN: Callback invoked when the device asks to pause; the App decides and calls
 *     `pauseAIAudioRecording:`, the SDK does not pause on its own
 * CN: 设备请求暂停时触发；由 App 决定并调用 `pauseAIAudioRecording:`，SDK 不会自行暂停
 */
- (void)registerOnRequestPauseAIAudioRecording:(nullable dispatch_block_t)block;

/**
 * @brief Register device request to resume AI audio recording
 * @chinese 注册设备请求继续 AI 录音回调
 *
 * @param block
 * EN: Callback invoked when the device asks to resume; the App calls `resumeAIAudioRecording:`
 * CN: 设备请求继续时触发；由 App 调用 `resumeAIAudioRecording:`
 */
- (void)registerOnRequestResumeAIAudioRecording:(nullable dispatch_block_t)block;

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
 * @discussion
 * [EN]: During a Buds stop, an early Idle from the recording service is held until the original
 *       request releases its device reservation and audio route. A disconnect invalidates the session.
 * [CN]: Buds 停录时，若录音服务先返回空闲，SDK 会在原请求释放设备占用和音频路由后再通知。
 *       断连时会话失效，不能据此判断耳机的物理拾音状态。
 *
 * @param block
 * EN: Callback invoked when SDK-side AI recording state changes
 * CN: SDK 侧 AI 录音状态变化时触发的回调
 */
- (void)registerAIAudioRecordingStateDidChanged:(nullable TSAIAudioRecordStateBlock)block;

@end

NS_ASSUME_NONNULL_END
