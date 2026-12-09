//
//  TSAIInterpreterInterface.h
//  TopStepAIKit
//
//  Created by 磐石 on 2026/5/15.
//

#import "TSAIContractDefines.h"
#import "TSAIInterpreterDefines.h"
#import "TSAIInterpreterConfig.h"
#import "TSAIInterpreterContent.h"
#import "TSAIInterpreterEvent.h"
#import "TSAIInterpreterReport.h"
#import "TSAIDeviceVoiceTranslationConfig.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief AI Interpreter interface protocol
 * @chinese AI 同声传译接口协议
 *
 * @discussion
 * [EN]: Defines one-way simultaneous-interpretation capability — a
 *       long-running end-to-end voice pipeline driven by device-microphone
 *       audio, in which each detected utterance is streamed back as
 *       original text plus a streaming translation (and optional TTS audio
 *       of the translation). The protocol layer only exposes a single
 *       speaker direction: their `sourceLanguage` is translated into
 *       `targetLanguage`. Bidirectional / face-to-face conversation can
 *       be built on top by stop-then-restarting with a swapped config.
 *
 *       Shape parallels `TSAIAssistantInterface` chat:
 *       `start` returns a client-side UUID taskId synchronously, which
 *       routes the matching `stop` (flush + final report). Unlike chat,
 *       interpretation does not expose a separate `cancel` — see
 *       `stopInterpretationWithTaskId:` for the rationale.
 *
 * [CN]: 定义单向同声传译能力——由设备麦克风音频驱动的端到端长会话管线，
 *       对每段 VAD 切出的 utterance 流式回传原文及流式译文
 *       （及可选的译文 TTS 音频）。
 *       协议层只暴露单方向：说话人的 `sourceLanguage` 翻译为
 *       `targetLanguage`。双向 / 面对面对话需求可在上层通过
 *       "stop 后用对调的 config 重启"自行实现。
 *
 *       形态与 `TSAIAssistantInterface` 对话能力一致：
 *       `start` 同步返回客户端生成的 UUID taskId，
 *       用于路由对应的 `stop`（冲刷 + 下发最终报告）。
 *       与对话不同，同传不暴露独立的 `cancel`——理由见
 *       `stopInterpretationWithTaskId:`。
 */
@protocol TSAIInterpreterInterface <NSObject>

#pragma mark - Session Lifecycle

/**
 * @brief Start a simultaneous-interpretation session
 * @chinese 启动一次同声传译会话
 *
 * @param config
 * EN: Session configuration (mode, languages, speakers, VAD thresholds, ...)
 * CN: 会话配置（模式、语言、发音人、VAD 阈值等）
 *
 * @param onContent
 * EN: High-frequency content callback — original text, translated text,
 *     translation TTS audio chunks. May be nil if the caller relies solely
 *     on events and the final report.
 * CN: 高频内容回调——原文、译文、译文 TTS 音频片段。
 *     若调用方仅依赖事件与最终报告，可传 nil。
 *
 * @param onEvent
 * EN: Low-frequency session-level event callback (VAD start / end,
 *     translation playback start / end, auto-detected language, network
 *     error, ...). May be nil.
 * CN: 低频会话级事件回调（VAD 开始 / 结束、译文播放开始 / 结束、
 *     自动检测语言、网络异常等）。可传 nil。
 *
 * @param completion
 * EN: Completion handler, invoked exactly once when the session ends
 *     (user stop or error). A non-nil report may accompany a playback
 *     finalization error; the report remains valid in that case.
 * CN: 完成回调，会话结束（用户 stop 或出错）时调用一次。
 *     播放链路收尾失败时可能同时返回非空报告与错误，此时报告仍然有效。
 *
 * @return
 * EN: Client-side task identifier, used for log tracing and routing
 *     `stopInterpretationWithTaskId:`. The same taskId is echoed in
 *     every content / event payload and the final report for correlation.
 * CN: 客户端生成的任务标识，用于日志追踪及路由
 *     `stopInterpretationWithTaskId:`。
 *     同一 taskId 会回填在每个 content / event 载荷与最终报告中，便于关联。
 *
 * @discussion
 * [EN]: An interpretation session is an end-to-end voice pipeline that the
 *       SDK runs internally:
 *         1) Activate AI capability on the connected device.
 *         2) Open the device microphone audio stream.
 *         3) Pipe audio into ASR -> MT -> (optionally) TTS, segmented by
 *            VAD into multiple utterances within a single session.
 *         4) Stream original / translated text / audio through `onContent`,
 *            and session-level state through `onEvent`.
 *
 *       The language of the source speaker can be specified explicitly via
 *       `config.sourceLanguage`, or left nil for auto-detection — in which
 *       case the resolved language is delivered once via the
 *       `TSAIInterpreterEventTypeLanguageDetected` event.
 *
 *       Languages cannot be changed mid-session. To switch languages,
 *       `stop` the current session and start a new one with the new config.
 *
 *       Unlike single-shot text APIs, the session has no natural endpoint;
 *       it ends only when the caller invokes
 *       `stopInterpretationWithTaskId:` or when an unrecoverable runtime
 *       error occurs.
 *
 *       The synchronously returned taskId is generated on the client side
 *       (typically a UUID), independent of any underlying AI SDK / server
 *       task ID, so the caller obtains a stable identifier the moment the
 *       request is issued.
 *
 * [CN]: 一次同声传译会话即一条端到端语音管线，由 SDK 内部完成调用方无需感知的几步：
 *         1) 激活已连接设备的 AI 能力；
 *         2) 打开设备麦克风音频流；
 *         3) 将音频送入 ASR -> MT ->（可选）TTS，
 *            由 VAD 在单次会话内自动断句产生多段 utterance；
 *         4) 通过 `onContent` 流式下发原文 / 译文 / 音频，
 *            通过 `onEvent` 下发会话级状态。
 *
 *       源说话人语言可通过 `config.sourceLanguage` 显式指定，
 *       也可置 nil 走自动检测——此时解析出的具体语言通过
 *       `TSAIInterpreterEventTypeLanguageDetected` 事件下发一次。
 *
 *       会话中途不支持切换语言。如需切换，请 `stop` 当前会话后用新 config 重启。
 *
 *       与单次文本接口不同，会话没有自然结束点；
 *       仅在调用方调用 `stopInterpretationWithTaskId:`
 *       或发生不可恢复运行时错误时结束。
 *
 *       同步返回的 taskId 由 SDK 客户端生成（通常为 UUID），
 *       与底层 AI SDK 或服务端的任务 ID 无关，
 *       调用方在发起请求的瞬间即可拿到稳定标识。
 */
- (NSString *)startInterpretationWithConfig:(TSAIInterpreterConfig *)config
                                  onContent:(TSAIInterpreterContentBlock _Nullable)onContent
                                    onEvent:(TSAIInterpreterEventBlock _Nullable)onEvent
                                 completion:(TSAIInterpreterCompletionBlock _Nullable)completion;

/**
 * @brief Append host-owned PCM to an explicit external-input native session
 * @chinese 向显式外部输入的原生同传会话提交宿主持有的PCM
 * @param pcmData
 * EN: Ordered 16 kHz mono Int16LE data; nil is allowed for an EOF-only call.
 * CN: 有序16kHz单声道Int16LE数据；仅发送EOF时允许nil。
 * @param taskId
 * EN: Identifier returned by this facade for the same active Context.
 * CN: 同一活动Context下由本门面返回的任务标识。
 * @param isFinal
 * EN: YES closes input exactly once; it does not assert output or whole-session completion.
 * CN: YES精确一次关闭输入，不表示输出或整会话已经完成。
 * @discussion
 * [EN]: Start with ProviderManaged mode and the explicit ExternalPCM input channel.
 *       The SDK never opens a microphone for this route. Unknown tasks, retired Contexts,
 *       non-external sessions and calls after EOF are ignored. Supply PCM in order from one caller.
 * [CN]: 先以ProviderManaged模式及显式ExternalPCM输入通道启动；该路线SDK不打开麦克风。
 *       未知任务、失活Context、非外部输入会话及EOF后的调用均忽略。调用方须串行提供有序PCM。
 */
- (void)appendExternalPCMData:(nullable NSData *)pcmData taskId:(NSString *)taskId isFinal:(BOOL)isFinal;

/**
 * @brief Stop a running interpretation session and deliver the final report
 * @chinese 结束进行中的同声传译会话并下发最终报告
 *
 * @param taskId
 * EN: TaskId returned by
 *     `startInterpretationWithConfig:onContent:onEvent:completion:`
 * CN: `startInterpretationWithConfig:onContent:onEvent:completion:` 返回的 taskId
 *
 * @discussion
 * [EN]: Closes the device microphone audio stream, flushes any buffered
 *       audio through the recognition / translation pipeline, and invokes
 *       the original `completion` block with `endReason = UserStop`.
 *
 *       If the session has already ended or the taskId is unknown, the
 *       call is a no-op.
 *
 *       Device PCM playback waits for the device bridge's terminal result.
 *       If the bridge does not respond, the SDK ends the wait with a timeout
 *       instead of leaving the interpretation task permanently stopping.
 *
 *       Interpretation only exposes `stop` (not a separate `cancel`) on
 *       purpose: a user ending a translation session always wants the
 *       final in-flight utterance to be delivered, not discarded — there
 *       is no useful "throw away the half-translated sentence" path the
 *       way there is for an AI chat round. The graceful-flush behavior is
 *       therefore the only behavior.
 *
 * [CN]: 关闭设备麦克风音频流，将已缓冲音频送入识别 / 翻译管道完成最后处理，
 *       并通过原 `completion` 回调下发 `endReason = UserStop` 的报告。
 *
 *       若会话已结束或 taskId 未知，调用无副作用。
 *
 *       设备 PCM 播放会等待 DeviceBridge 返回真实终态；若 Bridge 不响应，
 *       SDK 将以超时错误结束等待，不会让同传任务永久停留在结束中。
 *
 *       同传只对外暴露 `stop`，不提供单独的 `cancel`：
 *       用户结束翻译会话时总希望进行中的最后一段 utterance 被正常下发，
 *       而非丢弃——不存在 AI 对话那种"扔掉这一轮"的合理场景。
 *       因此 PCMStream 模式的结束行为为"冲刷下发"。
 *
 * @note
 * [EN]: ProviderManaged follows the vendor stop contract. When final or drain
 *       acknowledgements are unavailable, completion carries only the latest
 *       provisional snapshots and does not promise the final in-flight sentence.
 * [CN]: ProviderManaged 遵循厂商停止契约；缺少定稿或排空回执时，completion
 *       仅携带最新未定稿快照，不承诺最后一句已经完整返回。
 */
- (void)stopInterpretationWithTaskId:(NSString *)taskId;

/**
 * @brief Register listener for interpreter session state changes
 * @chinese 注册同声传译会话状态变化监听
 *
 * @param stateBlock
 * EN: Callback invoked when session state changes; pass nil to unregister
 * CN: 会话状态变化时触发的回调；传 nil 可取消监听
 */
- (void)registerAIInterpreterStateDidChanged:(TSAIInterpreterStateBlock _Nullable)stateBlock;

#pragma mark - Device Voice Translation

/**
 * @brief Configure and arm one device-initiated voice-translation session
 * @chinese 配置并等待一次设备发起的语音翻译会话
 * @param config EN: Per-session audio-route configuration. CN: 本次会话的音频路由配置。
 * @param completion EN: Main-thread configuration result. CN: 主线程配置结果回调。
 * @return EN: Stable session identifier used by stop. CN: 用于停止的稳定会话标识。
 */
- (NSString *)startDeviceVoiceTranslationWithConfig:(TSAIDeviceVoiceTranslationConfig *)config
                                          completion:(TSAICompletionBlock _Nullable)completion;

/**
 * @brief Stop a configured device-initiated voice-translation session
 * @chinese 停止已配置的设备发起语音翻译会话
 * @param taskId EN: Identifier returned by start. CN: start 返回的会话标识。
 */
- (void)stopDeviceVoiceTranslationWithTaskId:(NSString *)taskId;

@optional

/**
 * @brief Query the interpretation audio mode offered by the active Context
 * @chinese 查询当前 Context 支持的同传音频模式
 * @param mode EN: PCM delivery or Provider-managed playback. CN: 译音 PCM 回传或厂商托管播放。
 * @return EN: YES if the mode is supported. Route availability is checked at start.
 *         CN: 支持该模式时返回 YES。具体音频路由在启动时校验。
 */
- (BOOL)supportsInterpretationAudioMode:(TSAIInterpreterAudioMode)mode;

/**
 * @brief Change native translation playback while text delivery continues.
 * @chinese 切换当前同传任务的原生译音播放，持续交付译文。
 * @param enabled EN: Whether to play synthesized translations. CN: 是否播放合成的译音。
 * @param taskId EN: Active task returned by start. Stale tasks and unsupported providers are ignored.
 *               CN: 启动时返回的活动任务标识。已结束的任务和不支持此操作的供应商会忽略调用。
 */
- (void)setAutoPlayVoice:(BOOL)enabled forTaskId:(NSString *)taskId
    NS_SWIFT_NAME(setAutoPlayVoice(_:forTaskId:));

/**
 * @brief Pause Provider-managed interpretation while retaining its task
 * @chinese 暂停 Provider 托管同传并保留当前任务
 * @param taskId
 * EN: Exact active task identifier.
 * CN: 精确的活动任务标识。
 * @param completion
 * EN: Main-thread acceptance result; no playback-drain guarantee is implied.
 * CN: 主线程返回操作接受结果，不隐含播放排空保证。
 */
- (void)pauseInterpretationWithTaskId:(NSString *)taskId completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Resume a paused Provider-managed interpretation task
 * @chinese 恢复暂停的 Provider 托管同传任务
 * @param taskId
 * EN: Exact paused task identifier.
 * CN: 精确的暂停任务标识。
 * @param completion
 * EN: Main-thread resume result.
 * CN: 主线程返回恢复结果。
 */
- (void)resumeInterpretationWithTaskId:(NSString *)taskId completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Languages actually enabled by a Provider-managed interpretation vendor
 * @chinese Provider 托管同传的厂商实际开通语种
 * @return
 * EN: Vendor list in vendor order. Each item has `code` (NSString, vendor language code such as "zh-CN"),
 *     `name` (NSString, vendor display name) and `index` (NSNumber, vendor selection index; codes may repeat).
 *     Empty when the Context is inactive, the service is not enabled, or the Provider is not native.
 * CN: 按厂商顺序返回。每项包含 `code`（NSString，厂商语种码，如 "zh-CN"）、`name`（NSString，厂商展示名）、
 *     `index`（NSNumber，厂商选择序号；语种码可能重复）。Context 未激活、未开通或非原生 Provider 时返回空数组。
 * @discussion
 * [EN]: Only Provider-managed (native) interpretation vendors implement this. Starting a session still maps
 *       `TSAILanguage` to these codes, so a code missing from `TSAILanguageMapper` cannot be started.
 * [CN]: 仅 Provider 托管（原生）同传厂商实现。启动会话时仍按 `TSAILanguage` 映射到这些语种码，
 *       `TSAILanguageMapper` 中没有的语种码无法启动。
 */
- (NSArray<NSDictionary<NSString *, id> *> *)supportedInterpreterLanguages;

@end

NS_ASSUME_NONNULL_END
