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
#import "TSAITransaction.h"

@class TSAIAudioRecordConfig;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Audio recording interface
 * @chinese 录音功能接口
 *
 * @discussion
 * [EN]: Register an operation with TSAIRecordingTransactionService before starting.
 *       Use that service for device events, request details and stopping the original recording.
 * [CN]: 启动前通过 TSAIRecordingTransactionService 登记原操作。设备事件、请求详情和停止均由该服务处理。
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
 * EN: Explicit origin and original operation are required.
 * CN: 必须指定发起来源与原始录音操作。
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
- (void)startAIAudioRecordingWithConfig:(TSAIAudioRecordConfig *)config
                        startCompletion:(TSAICompletionBlock)startCompletion
                    didReceiveAudioData:(nullable TSAudioRecordDataReceivedBlock)didReceiveAudioData
                didReceiveSessionResult:(nullable TSAIAudioRecordSessionResultHandler)didReceiveSessionResult
                          finishHandler:(nullable TSAudioRecordFinishHandler)finishHandler;

/**
 * @brief Pause the specified AI audio recording
 * @chinese 暂停指定的 AI 录音
 *
 * @param operation Original recording operation / 原录音操作
 * @discussion
 * [EN]: Audio received while paused is dropped and not transcribed; the AI session
 *       stays open. When the device takes part and declares pause support, the
 *       pause command is sent to the device first and the App/SDK side pauses only
 *       after the device acknowledges; a rejected or lost acknowledgement leaves the
 *       recording running and fails this call. Device Opus input requires explicit
 *       bridge support. Other inputs may pause locally without device support.
 *       Fails when no AI recording is active, it is already paused, or another
 *       pause/resume is still waiting for the device.
 * [CN]: 暂停期间收到的音频被丢弃、不做转写，AI 会话保持打开。设备参与且声明支持暂停时
 *       先向设备下发暂停并等待 ACK，ACK 成功后 App/SDK 侧才暂停；设备拒绝或无应答则
 *       录音继续、本次调用失败。设备 Opus 输入必须由原桥明确支持，其他输入可仅在本地暂停。
 *       没有进行中的 AI 录音、已暂停、
 *       或上一次暂停/继续仍在等待设备时失败。
 *
 * @param completion
 * EN: Callback invoked when the pause finishes
 * CN: 暂停完成时回调
 */
- (void)pauseRecordingForOperation:(id<TSAITransaction>)operation
                        completion:(TSAICompletionBlock)completion;

/**
 * @brief Resume a paused AI audio recording
 * @chinese 继续已暂停的 AI 录音
 * @param operation Original recording operation / 原录音操作
 *
 * @param completion
 * EN: Callback invoked when the resume finishes. Same ordering as pause: the device is
 *     asked first and the App/SDK side resumes after its acknowledgement. Fails when
 *     the recording is not paused.
 * CN: 继续完成时回调。顺序与暂停一致：先请求设备，ACK 后 App/SDK 侧再继续；录音未处于暂停态时失败
 */
- (void)resumeRecordingForOperation:(id<TSAITransaction>)operation
                         completion:(TSAICompletionBlock)completion;

/**
 * @brief Whether the connected device can pause and resume AI recording in sync
 * @chinese 已连接设备是否支持同步暂停/继续 AI 录音
 *
 * @return
 * EN: YES when the device declares pause/resume support. Required for device Opus input.
 * CN: 原桥声明支持暂停/继续时返回 YES。设备 Opus 输入必须具备此能力。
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
 * @param operation Original recording operation / 原录音操作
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
 *       After submitting the original operation, PCM is accepted as soon as the
 *       local session is ready, which happens before `startCompletion`. Silence
 *       must still be pushed continuously; the session ends with a timeout error
 *       when no PCM arrives for about 5 seconds after start or 10 seconds later on.
 * [CN]: 线程安全且不阻塞，可在音频采集线程调用。提交启动操作后可在启动回调前采集。
 *       本地会话就绪（早于 `startCompletion`）后即开始接收。静音时也必须持续推送；
 *       启动后约 5 秒内未收到首帧、或之后约 10 秒没有数据时，会话以超时错误结束。
 */
- (BOOL)appendRecordingPCMData:(NSData *)pcmData
                  forOperation:(id<TSAITransaction>)operation
                         error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
