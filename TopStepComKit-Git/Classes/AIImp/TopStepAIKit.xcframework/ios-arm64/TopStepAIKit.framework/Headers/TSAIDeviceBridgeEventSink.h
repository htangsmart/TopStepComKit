//
//  TSAIDeviceBridgeEventSink.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>

#import "TSAIAssistantDefines.h"
#import "TSAICapabilityDefines.h"
#import "TSAIDeviceBridge.h"
#import "TSAudioRecordDefines.h"

@class TSAIStartRequest;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Sink receiving normalized events from a platform DeviceBridge
 * @chinese 接收平台 DeviceBridge 标准化事件的协议
 */
@protocol TSAIDeviceBridgeEventSink <NSObject>

/**
 * @brief Notify that the device connected
 * @chinese 通知设备已连接
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidConnectWithActivationToken:(NSString *)activationToken;

/**
 * @brief Notify that the device disconnected
 * @chinese 通知设备已断开
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidDisconnectWithActivationToken:(NSString *)activationToken;

/**
 * @brief Deliver raw authentication data received from the device
 * @chinese 下发从设备收到的原始鉴权数据
 * @param data EN: Raw authentication data. CN: 原始鉴权数据。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveAuthenticationData:(NSData *)data
                                 activationToken:(NSString *)activationToken;

/**
 * @brief Deliver a device-side AI chat session event
 * @chinese 下发设备侧 AI 对话会话事件
 * @param event EN: Normalized chat event. CN: 标准化对话事件。
 * @param audioChannel EN: Audio channel selected by the device. CN: 设备选择的音频通道。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveChatSessionEvent:(TSAIChatDeviceEvent)event
                                  audioChannel:(TSAIDeviceBridgeChatAudioChannel)audioChannel
                               activationToken:(NSString *)activationToken;

/**
 * @brief Deliver incremental AI chat audio data
 * @chinese 下发增量 AI 对话音频数据
 * @param opusData EN: Opus data, when available. CN: 可用时的 Opus 数据。
 * @param pcmData EN: PCM data, when available. CN: 可用时的 PCM 数据。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveChatOpusData:(nullable NSData *)opusData
                                   pcmData:(nullable NSData *)pcmData
                           activationToken:(NSString *)activationToken;

@optional

/**
 * @brief Check the current iOS playback route on the audio executor.
 * @chinese 在音频队列核对当前系统播放端口是否属于指定蓝牙设备。
 * @param identifier Bluetooth device address / 蓝牙设备地址
 * @param completion Result on the main queue / 主队列返回匹配结果
 */
- (void)verifyChatA2DPOutputForDeviceIdentifier:(NSString *)identifier completion:(void (^)(BOOL matches))completion;

/**
 * @brief Confirm the question belonging to an exact device request
 * @chinese 确认精确设备请求所属的问题
 *
 * @param request
 * EN: Original immutable request captured with the confirmation event.
 * CN: 确认事件捕获的原不可变请求对象。
 *
 * @param activationToken
 * EN: Activation that owns the original request.
 * CN: 原请求所属的激活标识。
 *
 * @discussion
 * [EN]: The receiver still validates the question-send stage. This event never confirms a later request.
 * [CN]: 接收方仍须校验问题发送阶段；本事件不能确认后来请求。
 */
- (void)deviceBridgeDidConfirmQuestionAnswerForRequest:(TSAIStartRequest *)request
                                      activationToken:(NSString *)activationToken;

/**
 * @brief Deliver PCM belonging to an exact active device request
 * @chinese 交付精确活动请求的 PCM，最终数据须先于输入完成通知
 * @param pcmData EN: Decoded PCM; final data is the complete recording. CN: PCM；final 为完整录音。
 * @param request EN: Request captured at the bridge. CN: 桥接层捕获的所属请求。
 * @param isFinal EN: Complete recording flag. CN: 是否完整录音。
 * @param activationToken EN: Owning activation. CN: 所属激活标识。
 */
- (void)deviceBridgeDidReceiveSessionPCMData:(nullable NSData *)pcmData
                                   request:(TSAIStartRequest *)request
                                   isFinal:(BOOL)isFinal
                           activationToken:(NSString *)activationToken;

/**
 * @brief Finish input for an exact Chat or Ask request while its answer continues
 * @chinese 结束精确Chat或Ask请求的输入，保留等待回答的会话占用
 * @param request
 * EN: Original immutable Chat or Ask request object.
 * CN: 原始不可变Chat或Ask请求对象。
 * @param activationToken
 * EN: Owning activation.
 * CN: 所属激活标识。
 */
- (void)deviceBridgeDidCompleteAIInputForRequest:(TSAIStartRequest *)request
                               activationToken:(NSString *)activationToken;

/**
 * @brief End an exact Chat or Ask request without echoing a device close
 * @chinese 结束精确Chat或Ask请求，不向设备回写重复关闭
 * @param request
 * EN: Original immutable Chat or Ask request object.
 * CN: 原始不可变Chat或Ask请求对象。
 * @param error
 * EN: Terminal failure, if any.
 * CN: 可选的终止错误。
 * @param activationToken
 * EN: Owning activation.
 * CN: 所属激活标识。
 */
- (void)deviceBridgeDidEndAISessionForRequest:(TSAIStartRequest *)request
                                     error:(nullable NSError *)error
                           activationToken:(NSString *)activationToken;

/**
 * @brief Notify that one device-session voice input ended naturally
 * @chinese 通知一次设备会话语音输入已自然结束
 * @param useCase EN: Use case whose input lease ended. CN: 输入租约已结束的业务用例。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 * @discussion EN: Downstream ASR, translation, question-answer, image or order work may continue.
 *             CN: 后续 ASR、翻译、问答、图片或订单业务仍可继续。
 */
- (void)deviceBridgeDidCompleteAIInputForUseCase:(TSAIUseCase)useCase
                                 activationToken:(NSString *)activationToken;

/**
 * @brief Deliver an exact terminal event for a device-coordinated AI session
 * @chinese 下发设备协同 AI 会话的精确终止事件
 * @param useCase EN: The use case that ended. CN: 已终止的业务用例。
 * @param interrupted EN: Whether the device reported an interruption. CN: 设备是否上报中断。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 * @discussion EN: Chat and recording keep their richer dedicated terminal callbacks.
 *             CN: 对话和录音继续使用信息更完整的专用终止回调。
 */
- (void)deviceBridgeDidEndAISessionForUseCase:(TSAIUseCase)useCase
                                  interrupted:(BOOL)interrupted
                              activationToken:(NSString *)activationToken;

/**
 * @brief Deliver voice data for a ride-hailing session
 * @chinese 下发语音打车会话的音频数据
 * @param opusData EN: Opus data when available. CN: 可用时的 Opus 数据。
 * @param pcmData EN: Decoded PCM data when available. CN: 可用时的解码 PCM 数据。
 * @param isFinal EN: Whether this is the final voice chunk. CN: 是否为最终语音分片。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveVoiceRideHailingOpusData:(nullable NSData *)opusData
                                                pcmData:(nullable NSData *)pcmData
                                                isFinal:(BOOL)isFinal
                                        activationToken:(NSString *)activationToken;

/**
 * @brief Deliver a normalized device-origin AI start request
 * @chinese 下发标准化的设备发起 AI 启动请求
 * @param request EN: Immutable request bound to the current device pending slot. CN: 绑定当前设备待应答槽位的不可变请求。
 * @param activationToken EN: Activation that produced the request. CN: 产生请求的激活标识。
 * @discussion EN: A sink implementing this method owns eligibility and must issue exactly one accept or reject.
 *             CN: 实现本方法的接收者负责资格校验，并且必须且只能发送一次 accept 或 reject。
 */
- (void)deviceBridgeDidReceiveAIStartRequest:(TSAIStartRequest *)request
                             activationToken:(NSString *)activationToken;

/**
 * @brief Notify that the device entered the AI question-answer scene
 * @chinese 通知设备已进入 AI 问答场景
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidEnterQuestionAnswerWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Notify that the device exited the AI question-answer scene
 * @chinese 通知设备已退出 AI 问答场景
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidExitQuestionAnswerWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Notify that a question voice input began
 * @chinese 通知一轮问题语音输入已经开始
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidBeginQuestionAnswerVoiceWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Deliver incremental AI question audio
 * @chinese 下发 AI 问答的增量问题音频
 * @param opusData EN: Incremental Opus data, when available. CN: 可用时的增量 Opus 数据。
 * @param pcmData EN: Incremental 16 kHz mono Int16LE PCM. CN: 增量 16 kHz 单声道 Int16LE PCM。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveQuestionAnswerOpusData:(nullable NSData *)opusData
                                              pcmData:(nullable NSData *)pcmData
                                      activationToken:(NSString *)activationToken;

/**
 * @brief Notify that the current question voice input stopped
 * @chinese 通知当前问题语音输入已经停止
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidStopQuestionAnswerVoiceWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Notify that the device confirmed the recognized question
 * @chinese 通知设备已确认识别到的问题
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 * @discussion EN: Reserved for confirmation-capable devices. The current
 *                 coordinator does not wait for this event.
 *             CN: 为支持确认的设备预留；当前编排器不会等待此事件。
 */
- (void)deviceBridgeDidConfirmQuestionAnswerWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Notify that the device began a voice-translation round
 * @chinese 通知设备已开始一轮语音翻译
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidBeginVoiceTranslationWithActivationToken:
    (NSString *)activationToken;

/**
 * @brief Deliver incremental device voice-translation audio
 * @chinese 下发设备语音翻译的增量音频
 * @param opusData EN: Incremental Opus data, when available. CN: 可用时的增量 Opus 数据。
 * @param pcmData EN: Incremental 16 kHz Int16 mono PCM used only when the
 *                    stop event has no complete PCM. CN: 增量 16 kHz Int16
 *                    单声道 PCM，仅在 stop 未携带完整 PCM 时兜底。
 * @param sourceLanguage EN: Source language selected by the device. CN: 设备选择的源语言。
 * @param targetLanguage EN: Target language selected by the device. CN: 设备选择的目标语言。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveVoiceTranslationOpusData:(nullable NSData *)opusData
                                                pcmData:(nullable NSData *)pcmData
                                         sourceLanguage:(TSAILanguage)sourceLanguage
                                         targetLanguage:(TSAILanguage)targetLanguage
                                        activationToken:(NSString *)activationToken;

/**
 * @brief Notify that device voice capture stopped
 * @chinese 通知设备语音翻译采音已经停止
 * @param opusData EN: Complete Opus data for this round. CN: 本轮完整 Opus 数据。
 * @param pcmData EN: Complete PCM for this round and the authoritative ASR
 *                    input when present. CN: 本轮完整 PCM；存在时作为 ASR
 *                    的权威输入。
 * @param sourceLanguage EN: Source language selected by the device. CN: 设备选择的源语言。
 * @param targetLanguage EN: Target language selected by the device. CN: 设备选择的目标语言。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidStopVoiceTranslationWithOpusData:(nullable NSData *)opusData
                                                pcmData:(nullable NSData *)pcmData
                                         sourceLanguage:(TSAILanguage)sourceLanguage
                                         targetLanguage:(TSAILanguage)targetLanguage
                                        activationToken:(NSString *)activationToken;

/**
 * @brief Deliver a translated-speech playback command from the device
 * @chinese 下发设备请求的译文语音播放指令
 * @param state EN: Normalized playback command. CN: 标准化播放指令。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidRequestVoiceTranslationPlaybackState:
            (TSAIDeviceVoicePlaybackState)state
                                             activationToken:
            (NSString *)activationToken;

@required

/**
 * @brief Deliver a device request to start AI recording
 * @chinese 下发设备请求开始 AI 录音事件
 * @param scene EN: Requested recording scene. CN: 请求的录音场景。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidRequestStartAudioRecordingWithScene:(TSAIAudioRecordScene)scene
                                           activationToken:(NSString *)activationToken;

/**
 * @brief Deliver a device request to stop AI recording
 * @chinese 下发设备请求停止 AI 录音事件
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidRequestStopAudioRecordingWithActivationToken:(NSString *)activationToken;

/**
 * @brief Deliver an AI recording interruption
 * @chinese 下发 AI 录音中断事件
 * @param reason EN: Normalized interruption reason. CN: 标准化中断原因。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidInterruptAudioRecording:(TSAIAudioRecordInterruptReason)reason
                               activationToken:(NSString *)activationToken;

/**
 * @brief Deliver incremental AI recording audio data
 * @chinese 下发增量 AI 录音音频数据
 * @param opusData EN: Opus data, when available. CN: 可用时的 Opus 数据。
 * @param pcmData EN: PCM data, when available. CN: 可用时的 PCM 数据。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidReceiveAudioRecordingOpusData:(nullable NSData *)opusData
                                             pcmData:(nullable NSData *)pcmData
                                     activationToken:(NSString *)activationToken;

@optional

/**
 * @brief Check synchronously whether a new recording may be offered before binding the microphone.
 * @chinese 在绑定设备录音前同步检查是否可提交新请求，最终准入仍由会话编排器判定。
 * @param activationToken EN: Activation that received the request. CN: 接收请求的激活标识。
 * @return EN: YES if the bridge may submit the request. CN: 允许设备桥提交请求时返回 YES。
 */
- (BOOL)deviceBridgeCanRequestAudioRecordingWithActivationToken:(NSString *)activationToken;

/**
 * @brief Check if an on-site request arrived before event registration.
 * @chinese 判断现场录音请求是否早于本次激活的业务监听。
 * @param activationToken EN: Receiving activation. CN: 接收请求的激活标识。
 * @return EN: YES only while waiting for a listener on an idle connection. CN: 仅空闲连接等待监听时返回 YES。
 */
- (BOOL)deviceBridgeShouldDeferAudioRecordingWithActivationToken:(NSString *)activationToken;

/**
 * @brief Request a normal stop for the original recording, before the microphone closes.
 * @chinese 设备请求停止原录音，此时设备麦克风尚未确认关闭。
 * @param request EN: Original recording request. CN: 原始录音请求。
 * @param activationToken EN: Activation that received the request. CN: 接收请求的激活标识。
 */
- (void)deviceBridgeDidRequestStopAudioRecordingForRequest:(TSAIStartRequest *)request
                                         activationToken:(NSString *)activationToken;

/**
 * @brief Interrupt local processing of the original recording while microphone closure is pending.
 * @chinese 设备关麦未确认时中断原录音的本地处理，不代表设备已结束。
 * @param request EN: Original recording request. CN: 原始录音请求。
 * @param error EN: Cause of the interruption. CN: 中断原因。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidInterruptAudioRecordingForRequest:(TSAIStartRequest *)request
                                                  error:(NSError *)error
                                        activationToken:(NSString *)activationToken;

/**
 * @brief Deliver an exact recording terminal event
 * @chinese 下发带精确录音用例的终止事件
 * @param useCase EN: AIRecording or CallRecording. CN: AI 录音或通话录音用例。
 * @param interrupted EN: Whether the device reported an interruption. CN: 设备是否上报中断。
 * @param reason EN: Normalized interruption reason. CN: 标准化中断原因。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidEndAudioRecordingForUseCase:(TSAIUseCase)useCase
                                       interrupted:(BOOL)interrupted
                                             reason:(TSAIAudioRecordInterruptReason)reason
                                    activationToken:(NSString *)activationToken;

/** 交付带标准错误的设备录音终态；旧桥接可继续调用枚举入口。 */
- (void)deviceBridgeDidEndAudioRecordingForUseCase:(TSAIUseCase)useCase
                                       interrupted:(BOOL)interrupted
                                             reason:(TSAIAudioRecordInterruptReason)reason
                                              error:(nullable NSError *)error
                                    activationToken:(NSString *)activationToken;

/**
 * @brief Deliver a device request to pause AI recording
 * @chinese 下发设备请求暂停 AI 录音事件
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidRequestPauseAudioRecordingWithActivationToken:(NSString *)activationToken;

/**
 * @brief Deliver a device request to resume AI recording
 * @chinese 下发设备请求继续 AI 录音事件
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 */
- (void)deviceBridgeDidRequestResumeAudioRecordingWithActivationToken:(NSString *)activationToken;

/**
 * @brief Deliver a device-side exit or interruption of the conversation-translation product mode
 * @chinese 下发设备侧退出或中断对话翻译产品模式的事件
 * @param reason EN: Normalized device reason (user exit, low battery, incoming call...). CN: 标准化设备原因（用户退出、低电量、来电等）。
 * @param activationToken EN: Activation that produced the event. CN: 产生事件的激活标识。
 * @discussion EN: Sent whether or not a single-round translation session is active; the single-round
 *                 terminal event is still delivered separately when one is active.
 *             CN: 无论是否存在活动的单轮翻译会话都会下发；存在活动会话时单轮终止事件仍单独下发。
 */
- (void)deviceBridgeDidInterruptConversationTranslationWithReason:(TSAIDeviceInterruptionReason)reason
                                                  activationToken:(NSString *)activationToken;

@end

NS_ASSUME_NONNULL_END
