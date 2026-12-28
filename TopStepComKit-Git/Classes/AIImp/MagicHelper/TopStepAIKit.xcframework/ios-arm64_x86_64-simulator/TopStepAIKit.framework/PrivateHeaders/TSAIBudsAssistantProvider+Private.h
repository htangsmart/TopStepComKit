//
//  TSAIBudsAssistantProvider+Private.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import "TSAIBudsAssistantProvider.h"
#import "TSAIBudsChatAudioIngress+Internal.h"
#import "TSAIBudsSessionStore.h"
#import "TSAIBudsRuntimeCoordinator+Internal.h"
#import "TSAIAssistantProvider+Internal.h"
#import "TSAIChatAudioProcessor+Internal.h"
#import "TSAIChatAudioProcessingSnapshot.h"

@import AIBudsAI;
@import AIBudsAIFoundation;
@import AIBudsFoundation;

NS_ASSUME_NONNULL_BEGIN

@class TSAIBudsMicLevelStats;
@class TSAIBudsOpusTurn;
@class TSAIBudsChatTranscription;
@class TSAIBudsTranscriptionInputGate;
@class TSAIAudioRouteConfiguration;

/** @brief Shared assistant state @chinese 助手共享状态 */
@interface TSAIBudsAssistantProvider () <TSAIChatAudioProcessingProvider, TSAIChatTerminationProviding>

/** @brief Runtime shared with device microphone recognition. @chinese 与设备麦克风识别共用的运行时。 */
@property (nonatomic, strong) TSAIBudsRuntimeCoordinator *chatRuntime;

/** @brief Identity of the manual voice turn, through playback @chinese 手动语音轮标识，保留至回放结束 */
@property (nonatomic, strong, nullable) TSAIBudsChatTranscription *currentChatTranscription;
/** @brief Bounded pre-chatQueue input owned by one manual turn. @chinese 手动单轮进入对话队列前的有界音频入口。 */
@property (atomic, strong, nullable) TSAIBudsTranscriptionInputGate *transcriptionInputGate;
/** @brief Whether cloud recognition accepts input @chinese 本轮云端转写已可写 */
@property (nonatomic, assign) BOOL currentChatTranscriptionReady;
/** @brief At least one accepted sample @chinese 已有音频交付本轮转写 */
@property (nonatomic, assign) BOOL currentChatHasTranscriptionAudio;
/** @brief Explicit text replacing this turn's speech @chinese 调用方主动提交的替代文字 */
@property (nonatomic, copy, nullable) NSString *currentChatExplicitQuestion;
/** @brief Last complete live caption @chinese 上次下发的完整临时字幕 */
@property (nonatomic, copy, nullable) NSString *currentChatCaption;
/** @brief Context authorization snapshot source @chinese 获取所属 Context 当前有效的火山鉴权代次 */
@property (nonatomic, copy, nullable) NSUInteger (^manualChatAuthorizationGeneration)(void);
/** @brief Authorization at request time @chinese 提问时的鉴权代次 */
@property (nonatomic, assign) NSUInteger currentChatAuthorizationGeneration;
/** @brief Authorization of the parked session @chinese 保活会话原始鉴权代次 */
@property (nonatomic, assign) NSUInteger warmChatAuthorizationGeneration;
/** @brief Most recent partial response @chinese 最近一次有效的部分回答 */
@property (nonatomic, copy, nullable) NSString *currentChatPartialAnswer;
/** @brief Warm session used independent ASR @chinese 保活会话使用了独立转写 */
@property (nonatomic, assign) BOOL warmChatUsesTranscription;
/** @brief Original warm route @chinese 保活会话原始路由 */
@property (nonatomic, copy, nullable) TSAIAudioRouteConfiguration *warmChatAudioRoute;
/** @brief Task reserving the warm session @chinese 预约保活会话的任务 */
@property (nonatomic, copy, nullable) NSString *warmChatReservationTaskId;

// 仅供下一次启动消费，清理旧会话时不得停止它。
@property (nonatomic, strong, nullable) TSAIChatAudioProcessor *nextChatAudioProcessor;
// 当前任务唯一的音频处理器。
@property (nonatomic, strong, nullable) TSAIChatAudioProcessor *currentChatAudioProcessor;
// 最近已交付的实际处理快照。
@property (nonatomic, copy, nullable) TSAIChatAudioProcessingSnapshot *currentChatAudioProcessingSnapshot;
// 处理器尾帧冲刷期间拒绝新的真实输入。
@property (nonatomic, assign) BOOL currentChatProcessorFlushPending;
// 整场停止前的冲刷已完成，避免重复回调递归冲刷。
@property (nonatomic, assign) BOOL currentChatProcessorStopFlushed;
/** @brief Whether input is eligible to start an idle countdown @chinese 当前输入是否允许开始无输入倒计时 */
@property (nonatomic, assign) BOOL currentChatInputIdleTimingEligible;
/** @brief Host output has pending or rendered voice @chinese 宿主存在待播或正在播放的语音 */
@property (nonatomic, assign) BOOL currentChatHostPlaybackActive;
/** @brief No admitted speech remains without a vendor VAD end @chinese 不存在尚未收到厂商 VAD 结束的已准入语音 */
@property (nonatomic, assign) BOOL currentChatInputBoundaryConfirmed;
/** @brief Vendor stop call that has not returned @chinese 尚未返回的厂商 stop 调用标识 */
@property (nonatomic, copy, nullable) NSString *vendorStopExecutingTaskId;

/**
 * @brief Retire an idle chat before device microphone recognition uses the same service.
 * @chinese 设备麦识别复用对话服务前清退空闲连接，不抢占进行中的对话。
 * @param completion Called when the service is idle, busy or times out. / 服务空闲、占用或等待超时时回调。
 */
- (void)tsai_prepareForDeviceMicWithCompletion:(TSAICompletionBlock)completion;

/**
 * @brief Join exact task cleanup without blocking the chat queue
 * @chinese 不阻塞 Chat 队列地等待精确任务清理
 * @param taskId EN: Public task identifier. CN: 公开任务标识。
 * @param deadline EN: Monotonic deadline in seconds. CN: 以秒表示的单调截止时间。
 * @param completion EN: Confirmed result or timeout error. CN: 确认结果或超时错误。
 */
- (void)tsai_waitForChatTerminationWithTaskId:(NSString *)taskId
                                  deadline:(NSTimeInterval)deadline
                                completion:(void (^)(BOOL, NSError * _Nullable))completion;

/** @brief Current summary task identifier @chinese 当前总结任务标识 */
@property (nonatomic, copy, nullable) NSString *currentSummaryTaskId;
/** @brief Current summary partial callback @chinese 当前总结中间结果回调 */
@property (nonatomic, copy, nullable) TSAISummaryPartialBlock currentSummaryPartialBlock;
/** @brief Current summary completion callback @chinese 当前总结完成回调 */
@property (nonatomic, copy, nullable) TSAISummaryCompletionBlock currentSummaryCompletionBlock;
/** @brief Current summary start time @chinese 当前总结开始时间 */
@property (nonatomic, copy, nullable) NSDate *currentSummaryStartTime;

/** @brief Current chat task identifier @chinese 当前对话任务标识 */
@property (nonatomic, copy, nullable) NSString *currentChatTaskId;
/** @brief Current device chat session event @chinese 当前设备对话会话事件 */
@property (nonatomic, assign) NSInteger currentSessionEvent;
/** @brief Current device-reported chat route @chinese 当前设备上报的对话路由 */
@property (nonatomic, assign) TSAIDeviceBridgeChatAudioChannel currentDeviceAudioChannel;
/** @brief Current chat content callback @chinese 当前对话内容回调 */
@property (nonatomic, copy, nullable) TSAIChatContentBlock currentChatContentBlock;
/** @brief Current chat event callback @chinese 当前对话事件回调 */
@property (nonatomic, copy, nullable) TSAIChatEventBlock currentChatEventBlock;
/** @brief Current chat completion callback @chinese 当前对话完成回调 */
@property (nonatomic, copy, nullable) TSAIChatCompletionBlock currentChatCompletionBlock;
/** @brief Current public chat configuration @chinese 当前公开对话配置 */
@property (nonatomic, strong, nullable) TSAIChatConfig *currentChatConfig;
/** @brief Current chat start time @chinese 当前对话开始时间 */
@property (nonatomic, copy, nullable) NSDate *currentChatStartTime;
/** @brief Last chat runtime error @chinese 最近一次对话运行错误 */
@property (nonatomic, strong, nullable) NSError *currentChatLastError;
/** @brief Pending chat end reason @chinese 待写入报告的对话结束原因 */
@property (nonatomic, assign) TSAIChatEndReason currentChatPendingEndReason;
/** @brief Whether the caller requested chat stop @chinese 调用方是否请求停止对话 */
@property (nonatomic, assign) BOOL currentChatStopRequested;
/** @brief Mapping from question identifier to round index @chinese 问题标识到轮次序号的映射 */
@property (nonatomic, strong, nullable)
    NSMutableDictionary<NSString *, NSNumber *> *currentChatQuestionIdToRound;
/** @brief Stable vendor voice to round mapping @chinese 厂商语音标识到首次所属轮次的固定映射 */
@property (nonatomic, strong, nullable) NSMutableDictionary<NSString *, NSNumber *> *currentChatVoiceIdToRound;
/** @brief Early TTS chunks waiting for a matching new turn @chinese 等待本轮文字确认的提前到达语音片段 */
@property (nonatomic, strong, nullable) NSMutableArray<AIBudsAIChatVoiceDataModel *> *currentChatEarlyVoice;
/** @brief Bytes held before the first response @chinese 首条响应前暂存的语音字节数 */
@property (nonatomic, assign) NSUInteger currentChatEarlyVoiceBytes;
/** @brief Old voice identifiers retained across warm adoption @chinese 跨保活复用保留的旧语音标识 */
@property (nonatomic, strong, nullable) NSMutableSet<NSString *> *warmChatSeenVoiceIds;
/** @brief Next unassigned chat round index @chinese 下一个未分配的对话轮次序号 */
@property (nonatomic, assign) NSInteger currentChatNextRoundIndex;

// ---- 单轮 / 输入控制状态（均在 chatQueue 上读写） ----
/// 当前厂商会话对象（sendText / 静音注入用）
@property (nonatomic, strong, nullable) id<AIBudsAIChatSessionConvertible> currentChatSession;
/// 本轮输入是否已结束
@property (nonatomic, assign) BOOL currentChatInputFinished;
/// 会话就绪前收到的结束输入请求，SessionStarted 后立即执行
@property (nonatomic, assign) BOOL currentChatInputFinishPending;
/// 是否停止向厂商转发真实音频
@property (nonatomic, assign) BOOL currentChatAudioGated;
/// 厂商 VAD 判定用户正在说话
@property (nonatomic, assign) BOOL currentChatUserSpeaking;
/// 本轮是否已有输入真正到达厂商（VAD 开始说话 / 文本提交）；为 NO 时厂商侧没有任何 dialog，
/// 输入结束后只需短暂等待即可按「没听到声音」收口，且收口时可直接转入保活而非 interrupt
@property (nonatomic, assign) BOOL currentChatVendorInputSubmitted;
/// 当前等待回复计时是否为「未检测到语音」的缩短版；VAD 迟到触发时需恢复为完整时长
@property (nonatomic, assign) BOOL currentChatReplyWaitShortened;
/** @brief Direct StarBurst text input selected for this turn.
 *  @chinese 本轮启动时确定的星芒纯文字输入。
 *  @discussion Keeps a vendor change from reclassifying an in-flight turn. 切换厂商不能改变在途任务的归属。
 *  @note Access only on the chat queue. 仅在对话队列读写。 */
@property (nonatomic, assign) BOOL currentChatDirectStarBurstText;
/** @brief StarBurst voice chat selected at task creation, regardless of microphone or mode.
 *  @chinese 本轮启动时确定的星芒语音会话，涵盖所有拾音方式和非转写语音单轮。 */
@property (nonatomic, assign) BOOL currentChatStarBurstVoice;
/** @brief StarBurst continuous chat with device Opus input.
 *  @chinese 本轮启动时选定的星芒设备 Opus 畅聊。 */
@property (nonatomic, assign) BOOL currentChatStarBurstOpus;
/** @brief Current voice turn and its response deadline. @chinese 设备畅聊正在处理的语音轮次及首答期限。 */
@property (nonatomic, strong, nullable) TSAIBudsOpusTurn *currentOpusTurn;
/** @brief Service recording can start before speech or during a text replay.
 *  @chinese 服务录音可早于用户开口，也可由补发文字触发，独立于业务轮次。 */
@property (nonatomic, assign) BOOL currentOpusRecordingActive;
/** @brief Prevent reuse after an uncertain boundary. @chinese 出现轮次边界异常后禁止复用本场。 */
@property (nonatomic, assign) BOOL currentOpusReuseBlocked;
/** @brief Unattributed vendor error awaiting real progress. @chinese 尚需用实际内容确认归属的厂商错误。 */
@property (nonatomic, strong, nullable) NSError *pendingOpusError;
/** @brief Deadline for recovering the current service. @chinese 当前会话恢复期限。 */
@property (nonatomic, strong, nullable) dispatch_source_t opusRecoveryTimer;
/** @brief Connection confirmed before binding the voice session.
 *  @chinese 语音会话绑定前收到的本轮连接确认。 */
@property (nonatomic, assign) BOOL currentChatConnectedBeforeBinding;
/** @brief First device PCM already reported to the adapter.
 *  @chinese 本轮设备首帧已通知适配层，公开就绪仍需等待服务确认。 */
@property (nonatomic, assign) BOOL currentChatFirstPCMReported;
/** @brief Whether the cloud connection is confirmed @chinese 云端连接是否已经确认就绪 */
@property (nonatomic, assign) BOOL currentChatServiceConnected;
/** @brief Text queued until the cloud connection is ready @chinese 等待云端连接就绪后补发的文本 */
@property (nonatomic, copy, nullable) NSString *currentChatPendingOutgoingText;
/** @brief PCM buffered until the cloud connection is ready @chinese 等待云端连接就绪前缓冲的出站 PCM */
@property (nonatomic, strong, nullable) NSMutableData *currentChatPendingOutboundPCM;
/** @brief Bytes dropped from the outbound buffer on overflow @chinese 出站缓冲超限丢弃的字节数 */
@property (nonatomic, assign) NSUInteger currentChatOutboundDroppedBytes;
/** @brief Silence injection deferred until connected @chinese 静音注入挂起等待连接就绪 */
@property (nonatomic, assign) BOOL currentChatSilenceInjectionPending;
/** @brief Watchdog for the cloud connection after a local start @chinese 本地启动后的云端连接看门狗 */
@property (nonatomic, strong, nullable) dispatch_source_t currentChatConnectWatchdogTimer;
/** @brief Retry timer identifying the pending StarBurst text handshake.
 *  @chinese 星芒文字会话的传输重试计时器，同时标识本次握手。
 *  @discussion Never extends the connection deadline. 不延长本轮连接超时。
 *  @note Access only on the chat queue. 仅在对话队列读写。 */
@property (nonatomic, strong, nullable) dispatch_source_t currentChatTransportRetryTimer;
/** @brief Pending speaker request for the current task only.
 *  @chinese 当前任务持有的音色查询凭据，取消后物理查询仍可等待回包。 */
@property (nonatomic, strong, nullable) id currentChatTransportProbe;
/// 单轮是否已完成（RoundCompleted 已下发）
@property (nonatomic, assign) BOOL currentChatRoundCompleted;
/// 本轮回答文本是否已定稿
@property (nonatomic, assign) BOOL currentChatRoundAnswerFinal;
/// 本轮是否已收到回答文本（开始回答后不再按等回复超时）
@property (nonatomic, assign) BOOL currentChatRoundAnswerStarted;
/// 本轮是否已收到 TTS 音频分片
@property (nonatomic, assign) BOOL currentChatRoundAudioStarted;
/// 本轮 TTS 音频分片是否已发完
@property (nonatomic, assign) BOOL currentChatRoundAudioFinal;
/// 厂商侧播放是否已开始
@property (nonatomic, assign) BOOL currentChatVendorPlaybackStarted;
/// 厂商侧播放是否已结束（含打断）
@property (nonatomic, assign) BOOL currentChatVendorPlaybackEnded;
/// 厂商是否自行播放回复（SCO / A2DP），否则由 AIKit 或设备播放 AudioChunk
@property (nonatomic, assign) BOOL currentChatVendorPlaysVoice;
/// 当前对话的耳机 SCO 输入由 AIKit 在手机上采集（经外部 PCM 送入，厂商不开麦、不播放）
@property (nonatomic, assign) BOOL currentChatHostCapturesAudio;
/// 输入由 AIKit 采集（手机麦 / 手机采集的耳机麦）：输入计时等 InputReady（麦克风真正出数据）后才开始
@property (nonatomic, assign) BOOL currentChatAwaitsInputReady;
/// 静音注入剩余帧数
@property (nonatomic, assign) NSUInteger currentChatSilenceFramesRemaining;
/// 单轮输入上限定时器
@property (nonatomic, strong, nullable) dispatch_source_t currentChatMaxInputTimer;
/// 静音注入定时器
@property (nonatomic, strong, nullable) dispatch_source_t currentChatSilenceTimer;
/// 回答定稿后等待音频终态的兜底定时器
@property (nonatomic, strong, nullable) dispatch_source_t currentChatRoundDrainTimer;
// ---- 会话复用（单轮保活）状态（均在 chatQueue 上读写） ----
/// 绑定到厂商回调的会话标识：新建会话时等于 currentChatTaskId，复用保活会话时沿用其首个 taskId
@property (nonatomic, copy, nullable) NSString *currentChatVendorTaskId;
/** @brief Unresolved physical start, surviving local cancellation @chinese 真实启动未回调的厂商任务，本地取消不能清除 */
@property (nonatomic, copy, nullable) NSString *startingVendorChatTaskId;
/** @brief Generation of the outstanding physical start @chinese 厂商启动时的原始任务代次 */
@property (nonatomic, assign) NSUInteger startingVendorChatGeneration;
/** @brief Stop was issued before manual session binding. @chinese 首次停止发出时手动会话尚未绑定。 */
@property (nonatomic, assign) BOOL manualStopIssuedBeforeBinding;
/** @brief Service pinned across StarBurst turns and teardown @chinese 星芒会话从启动到保活、停止使用的同一服务 */
@property (nonatomic, strong, nullable) id<AIBudsAIChatServiceAPI> manualVendorChatService;
/// 当前厂商会话实际使用的 AIBuds 配置（复用兼容性比较用）
@property (nonatomic, strong, nullable) AIBudsAIChatSessionConfig *currentChatVendorConfig;
/// 主机管理的「会话内无输入」超时定时器（单轮：轮内；畅聊：整个会话）
@property (nonatomic, strong, nullable) dispatch_source_t currentChatInputIdleTimer;
/// 畅聊无输入计时最近一次（重新）启动的系统时间，用于合并高频重置（音频分片每 20ms 一片）
@property (nonatomic, assign) NSTimeInterval currentChatContinuousIdleArmedUptime;
/// 本轮已安排转入保活（等待已派发的内容送达后再结束任务）
@property (nonatomic, assign) BOOL currentChatParkPending;
/** @brief Resume parking after host playback drains @chinese 本机播放排空后再次校验保活资格 */
@property (nonatomic, copy, nullable) dispatch_block_t currentChatDeferredParking;
/// 单轮复用模式下输入结束 / 文本提交后等待云端首个识别或回答的定时器
@property (nonatomic, strong, nullable) dispatch_source_t currentChatReplyWaitTimer;
// ---- 需客户端补充信息的意图（如 LocationQuery）状态（均在 chatQueue 上读写） ----
/// 云端要求客户端补充信息后才会作答的待处理意图；非空期间停用常规空闲 / 等待回复计时
@property (nonatomic, strong, nullable) TSAIChatIntent *currentChatPendingClientIntent;
/// 待处理意图所属轮次
@property (nonatomic, assign) NSInteger currentChatPendingClientIntentRoundIndex;
/// 等待 App 处理意图（含重发后等待云端回答）的定时器
@property (nonatomic, strong, nullable) dispatch_source_t currentChatIntentActionTimer;
/// 重发后下一个新 questionId 应映射到的轮次；-1 表示没有待映射的重发
@property (nonatomic, assign) NSInteger currentChatReplayTargetRoundIndex;
/// 最近一次重发的文本，用于抑制云端对它的 Question 回显
@property (nonatomic, copy, nullable) NSString *currentChatReplayText;
/// 保活中的厂商会话（上一轮以 RoundCompleted 结束、尚未被下一轮复用或空闲回收）
@property (nonatomic, strong, nullable) id<AIBudsAIChatSessionConvertible> warmChatSession;
/// 保活会话绑定的厂商回调标识
@property (nonatomic, copy, nullable) NSString *warmChatVendorTaskId;
/// 保活会话启动时使用的 AIBuds 配置
@property (nonatomic, strong, nullable) AIBudsAIChatSessionConfig *warmChatVendorConfig;
/// 保活会话是否由厂商自行播放回复
@property (nonatomic, assign) BOOL warmChatVendorPlaysVoice;
/// 保活会话中已出现过的厂商 questionId（复用后用于丢弃旧轮次迟到数据）
@property (nonatomic, strong, nullable) NSMutableSet<NSString *> *warmChatSeenQuestionIds;
/// 保活空闲回收定时器
@property (nonatomic, strong, nullable) dispatch_source_t warmChatIdleTimer;
/// 保活会话进入保活态的时间（日志用）
@property (nonatomic, copy, nullable) NSDate *warmChatParkedTime;
/// 保活会话的云端连接是否已就绪；NO 表示转入保活时 ws 仍在握手（等待厂商 AiServiceConnected）
@property (nonatomic, assign) BOOL warmChatServiceConnected;
/** @brief Whether readiness was inferred from a previous stop.
 *  @chinese 旧路径仅按上次停止时间推定连通，交接时不能视为已确认。 */
@property (nonatomic, assign) BOOL warmChatAssumesOpenVendorLink;
/// 保活会话连接就绪后应使用的空闲回收时长（握手期间不计空闲）
@property (nonatomic, assign) NSTimeInterval warmChatIdleTimeout;
/// 当前任务是否复用了保活会话（复用后、新一轮 questionId 出现前的厂商音频属于旧轮次，需丢弃）
@property (nonatomic, assign) BOOL currentChatAdoptedWarmSession;
/** @brief Legacy open-link assumption for other vendors.
 *  @chinese 其他厂商沿用的连接推断标记，星芒不能用它确认就绪。 */
@property (nonatomic, assign) BOOL currentChatAssumesOpenVendorLink;
/** @brief Last healthy stop time for the legacy reuse policy, or zero.
 *  @chinese 旧复用策略记录的最近一次正常停止时间，零表示无记录。 */
@property (nonatomic, assign) NSTimeInterval vendorLinkAliveStopUptime;
/// 诊断：本轮出站 PCM 电平与厂商输入调用统计（Chat 队列访问，只用于日志）
@property (nonatomic, strong, nullable) TSAIBudsMicLevelStats *currentChatMicLevelStats;
/// 诊断：当前厂商会话（含保活复用）已结束的轮数
@property (nonatomic, assign) NSUInteger vendorChatDiagRounds;
/// 诊断：当前厂商会话中送过输入音频的轮数
@property (nonatomic, assign) NSUInteger vendorChatDiagVoiceRounds;
/// 诊断：当前厂商会话累计送出的输入音频时长（秒）
@property (nonatomic, assign) double vendorChatDiagMicSeconds;
/// 诊断：当前厂商会话最近一次送出输入音频的时刻（systemUptime，0 表示没有）
@property (nonatomic, assign) NSTimeInterval vendorChatDiagLastMicUptime;
// ---- 厂商 stop → start 串行化状态（均在 chatQueue 上读写） ----
/// 已向厂商发出 stopAIChat、尚未收到其 finish 回调的厂商会话标识；非空时新会话的厂商启动必须等待
@property (nonatomic, copy, nullable) NSString *vendorStopAwaitingTaskId;
/** @brief StarBurst session awaiting confirmed teardown. @chinese 等待终止确认的星芒单轮会话。 */
@property (nonatomic, strong, nullable) id<AIBudsAIChatSessionConvertible> endingManualSession;
/** @brief Whether SessionEnded was received for the pending teardown. @chinese 是否已收到当前等待会话的结束事件。 */
@property (nonatomic, assign) BOOL manualSessionEndObserved;
/**
 * @brief Reconcile a vendor end event with the exact session and outstanding stop.
 * @chinese 对照会话结束时间和停止命令核实终态。
 * @param taskId Vendor task identifier / 厂商任务标识
 */
- (void)tsai_observeManualSessionEndForTaskId:(NSString *)taskId;
/// 等待上一厂商会话结束后再执行的厂商启动（绑定 currentChatTaskId）
@property (nonatomic, copy, nullable) dispatch_block_t pendingVendorChatStart;
/// 等待上一厂商会话结束的兜底计时，超时只结束排队任务。
@property (nonatomic, strong, nullable) dispatch_source_t pendingVendorChatStartTimer;
/// 当前任务向厂商发出 stopAIChat 后等待其 finish 的看门狗：到点仍未收到 finish 则本地收口当前任务
@property (nonatomic, strong, nullable) dispatch_source_t vendorStopFinishWatchdogTimer;
/** @brief Serial queue that invokes vendor stopAIChat off the chat queue @chinese 在 chatQueue 之外调用厂商 stopAIChat 的串行队列（厂商阻塞时不拖死 chatQueue 与看门狗） */
@property (nonatomic, strong) dispatch_queue_t vendorControlQueue;
/** @brief Chat lifecycle serialization queue @chinese 对话生命周期串行队列 */
@property (nonatomic, strong) dispatch_queue_t chatQueue;
/** @brief Bounded pre-session PCM ingress @chinese 有界会话前 PCM 入口 */
@property (nonatomic, strong) TSAIBudsChatAudioIngress *chatAudioIngress;
/** @brief Generation bound to the active chat task @chinese 当前对话任务绑定的代际 */
@property (nonatomic, assign) NSUInteger currentChatGeneration;

/** @brief Context-owned session store @chinese Context 持有的会话存储 */
@property (nonatomic, strong) TSAIBudsSessionStore *sessionStore;
/** @brief Device-side chat event callback @chinese 设备侧对话事件回调 */
@property (nonatomic, copy, nullable) void(^deviceEventBlock)(TSAIChatDeviceEvent event);
/** @brief Chat state callback @chinese 对话状态回调 */
@property (nonatomic, copy, nullable) TSAIChatStateBlock chatStateBlock;

/** @brief Execute synchronously on the chat queue @chinese 在对话串行队列同步执行 */
- (void)tsai_executeSynchronouslyOnChatQueue:(dispatch_block_t)block;
/** @brief Dispatch asynchronously to the chat queue @chinese 异步派发到对话串行队列 */
- (void)tsai_dispatchAsyncOnChatQueue:(dispatch_block_t)block;
/** @brief Whether the caller is on the chat queue @chinese 当前是否在对话串行队列 */
- (BOOL)tsai_isExecutingOnChatQueue;
/** @brief Stop AIBuds after ingress has flushed @chinese ingress 冲刷完成后停止 AIBuds */
- (void)tsai_stopVendorChatForGeneration:(NSUInteger)generation
                          taskIdentifier:(NSString *)taskIdentifier;
/**
 * @brief Stop the vendor chat session and remember that its finish is pending
 * @chinese 停止厂商会话，并记录「等待其 finish 回调」
 * @param vendorTaskId EN: Vendor callback identifier being stopped; nil when unknown. CN: 被停止的厂商回调标识；未知时传 nil。
 * @param linkAlive EN: Whether the previous link was healthy at stop. CN: 停止时旧连接是否健康。
 */
- (void)tsai_stopVendorChatRememberingTaskId:(nullable NSString *)vendorTaskId
                                   linkAlive:(BOOL)linkAlive;
/** @brief Whether the current task's cloud link is connected and error-free @chinese 当前任务的云端链路是否连通且无错误 */
- (BOOL)tsai_currentChatVendorLinkAlive;
/**
 * @brief Read and clear the open-socket record before a new vendor start
 * @chinese 新建厂商会话前读取并清除「stop 后 socket 仍打开」记录
 * @param taskId EN: Public task identifier (log only). CN: 公开任务标识（仅日志）。
 * @return EN: YES when the last stop left a live socket within the reuse window. CN: 上一次停止留下的 socket 仍在复用窗口内返回 YES。
 */
- (BOOL)tsai_consumeOpenVendorLinkForTaskId:(NSString *)taskId;
/**
 * @brief Note that a vendor session has finished; runs a deferred vendor start when it was waiting on it
 * @chinese 记录厂商会话已结束；若有新会话在等待它结束，则执行被推迟的厂商启动
 * @param vendorTaskId EN: Vendor callback identifier that finished. CN: 已结束的厂商回调标识。
 */
- (void)tsai_vendorChatSessionDidFinishForTaskId:(nullable NSString *)vendorTaskId;
/** @brief Cancel a deferred vendor start (task reset / stop before start) @chinese 取消被推迟的厂商启动（任务重置 / 启动前停止） */
- (void)tsai_cancelPendingVendorChatStart;
/** @brief Run the deferred vendor start now @chinese 立即执行被推迟的厂商启动 */
- (void)tsai_runPendingVendorChatStartWithReason:(NSString *)reason;
/**
 * @brief Arm a watchdog for the vendor finish callback after stopping the current task's vendor session
 * @chinese 当前任务停止厂商会话后，为其 finish 回调加看门狗；到点未收到则本地收口当前任务
 * @param generation EN: Generation of the task being stopped. CN: 被停止任务的代际。
 * @param taskIdentifier EN: Public task identifier being stopped. CN: 被停止的公开任务标识。
 * @param vendorTaskId EN: Vendor callback identifier that was stopped. CN: 被停止的厂商回调标识。
 */
- (void)tsai_armVendorStopFinishWatchdogForGeneration:(NSUInteger)generation
                                        taskIdentifier:(NSString *)taskIdentifier
                                          vendorTaskId:(nullable NSString *)vendorTaskId;
/** @brief Cancel the vendor finish watchdog @chinese 取消厂商 finish 看门狗 */
- (void)tsai_cancelVendorStopFinishWatchdog;

@end

/** @brief Summary implementation contract @chinese 总结实现契约 */
@interface TSAIBudsAssistantProvider (Summary)

/**
 * @brief Execute streaming text summarization
 * @chinese 执行流式文本总结
 * @param text EN: Source text. CN: 源文本。
 * @param onPartialResult EN: Partial callback. CN: 中间结果回调。
 * @param completion EN: Completion callback. CN: 完成回调。
 * @return EN: Client task identifier. CN: 客户端任务标识。
 */
- (NSString *)tsai_summarizeText:(NSString *)text
                 onPartialResult:(nullable TSAISummaryPartialBlock)onPartialResult
                      completion:(nullable TSAISummaryCompletionBlock)completion;

/**
 * @brief Cancel the active summary task
 * @chinese 取消当前总结任务
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 */
- (void)tsai_cancelSummarizeWithTaskId:(NSString *)taskId;

/**
 * @brief Handle a summary stream callback
 * @chinese 处理总结流式回调
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param isFinal EN: Whether this is final. CN: 是否为最终结果。
 * @param transcript EN: Cumulative text. CN: 累积文本。
 * @param error EN: Provider error. CN: Provider 错误。
 */
- (void)tsai_handleSummaryStreamResultForTaskId:(NSString *)taskId
                                        isFinal:(BOOL)isFinal
                                     transcript:(nullable NSString *)transcript
                                          error:(nullable NSError *)error;

/**
 * @brief Clear the active summary state
 * @chinese 清理当前总结状态
 */
- (void)tsai_resetCurrentSummaryTask;

/**
 * @brief Deliver a summary partial result
 * @chinese 下发总结中间结果
 * @param partialBlock EN: Partial callback. CN: 中间结果回调。
 * @param partial EN: Partial result. CN: 中间结果。
 */
- (void)tsai_callSummaryPartial:(nullable TSAISummaryPartialBlock)partialBlock
                        partial:(TSAISummaryPartialResult *)partial;

/**
 * @brief Deliver summary completion
 * @chinese 下发总结完成结果
 * @param completion EN: Completion callback. CN: 完成回调。
 * @param result EN: Final result. CN: 最终结果。
 * @param error EN: Completion error. CN: 完成错误。
 */
- (void)tsai_callSummaryCompletion:(nullable TSAISummaryCompletionBlock)completion
                            result:(nullable TSAISummaryResult *)result
                             error:(nullable NSError *)error;

@end

/** @brief Chat implementation contract @chinese 对话实现契约 */
@interface TSAIBudsAssistantProvider (Chat)

/**
 * @brief Check the turn before retaining the voice session or its connection.
 * @chinese 保留设备畅聊会话或连接前检查本轮状态。
 * @return YES if the current turn has no outstanding work. 本轮没有未完成操作时返回 YES。
 */
- (BOOL)tsai_canReuseOpusTurn;
/**
 * @brief Whether the voice turn owns the current timeout.
 * @chinese 设备畅聊是否正等待首答或核验服务错误。
 * @return YES while the input idle timer should be suspended. 暂停无输入计时时返回 YES。
 */
- (BOOL)tsai_awaitsOpusProgress;

/** @brief Start with a frozen input strategy @chinese 按已选定的输入方式启动对话
 * @param config Chat settings / 对话设置
 * @param usesExternalPCMInput Host input / 宿主供音
 * @param transcribe Independent recognition / 独立转写
 * @param onContent Content / 内容
 * @param onEvent Event / 事件
 * @param completion Completion / 结束
 * @return Public task identifier / 公开任务标识
 */
- (NSString *)tsai_startChatWithConfig:(TSAIChatConfig *)config
                 usesExternalPCMInput:(BOOL)usesExternalPCMInput
                transcribeBeforeChat:(BOOL)transcribe
                             onContent:(nullable TSAIChatContentBlock)onContent
                               onEvent:(nullable TSAIChatEventBlock)onEvent
                            completion:(nullable TSAIChatCompletionBlock)completion;
/** @brief Adopt or open the answer session @chinese 接管或启动回答会话 */
- (void)tsai_startCurrentVendorChat;

/**
 * @brief Reserve the detector only when the vendor receives speech input.
 * @chinese 仅在厂商对话接收语音输入时申请检测器。
 * @param vendorTaskId Physical vendor session identifier. / 底层会话标识。
 * @return Whether this chat can start or reuse the specified session. / 能否启动或接管该会话。
 */
- (BOOL)tsai_reserveChatForVendorTaskId:(NSString *)vendorTaskId;

/**
 * @brief Execute chat session start
 * @chinese 执行对话会话启动
 * @param config EN: Chat configuration. CN: 对话配置。
 * @param onContent EN: Content callback. CN: 内容回调。
 * @param onEvent EN: Event callback. CN: 事件回调。
 * @param completion EN: Completion callback. CN: 完成回调。
 * @return EN: Client task identifier. CN: 客户端任务标识。
 */
- (NSString *)tsai_startChatWithConfig:(TSAIChatConfig *)config
                             onContent:(nullable TSAIChatContentBlock)onContent
                               onEvent:(nullable TSAIChatEventBlock)onEvent
                            completion:(nullable TSAIChatCompletionBlock)completion;

/**
 * @brief Execute chat session start with an explicit input owner
 * @chinese 以明确的输入持有方执行对话会话启动
 *
 * @discussion
 * EN: P3 10.6: the task identifier is created on the calling thread and the start is dispatched
 *     asynchronously to the chat queue, so the caller (main thread) never waits for it. Later calls of
 *     the same caller for that task (stop / finish input / PCM) also go through the chat queue and run
 *     after the start (FIFO). Inline when already on the chat queue. The config is copied at call time.
 * CN: P3 10.6：taskId 在调用方线程生成，启动异步投递到对话队列，调用方（主线程）不再等待；同一调用方随后
 *     对该任务的 stop / 结束输入 / 送 PCM 也都经对话队列，FIFO 排在启动之后。已在对话队列上时内联执行。
 *     config 按调用时刻复制。
 *
 * @param usesExternalPCMInput EN: YES when AIKit captures the SCO input and feeds external PCM. CN: AIKit 采集 SCO 输入并推外部 PCM 时为 YES。
 */
- (NSString *)tsai_startChatWithConfig:(TSAIChatConfig *)config
                  usesExternalPCMInput:(BOOL)usesExternalPCMInput
                             onContent:(nullable TSAIChatContentBlock)onContent
                               onEvent:(nullable TSAIChatEventBlock)onEvent
                            completion:(nullable TSAIChatCompletionBlock)completion;

/**
 * @brief Call the vendor startAIChat for the task (chat queue)
 * @chinese 为该任务调用厂商 startAIChat（对话队列上）
 */
- (void)tsai_invokeVendorChatStartWithConfig:(AIBudsAIChatSessionConfig *)aibudsConfig
                                      taskId:(NSString *)taskId
                                  generation:(NSUInteger)generation;

/**
 * @brief Stop the active chat session
 * @chinese 停止当前对话会话
 *
 * @discussion
 * EN: P3 10.6: asynchronous when called off the chat queue (FIFO after an earlier start of the same caller).
 * CN: P3 10.6：不在对话队列上调用时异步投递（FIFO 排在同一调用方此前的启动之后）。
 *
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 */
- (void)tsai_stopChatWithTaskId:(NSString *)taskId;

/** @brief Cancel active chat state during shutdown @chinese 在关闭时取消当前对话状态 */
- (void)tsai_cancelActiveChatTask;

/**
 * @brief Handle an AIBuds chat session event
 * @chinese 处理 AIBuds 对话会话事件
 * @param eventNumber EN: Wrapped event value. CN: 包装后的事件值。
 */
- (void)tsai_receiveAIChatSessionEventNumber:(NSNumber *)eventNumber;

/**
 * @brief Append incremental device chat audio
 * @chinese 追加设备侧增量对话音频
 * @param opusData EN: Opus data. CN: Opus 数据。
 * @param pcmData EN: PCM data. CN: PCM 数据。
 */
- (void)tsai_appendDeviceChatOpusData:(nullable NSData *)opusData
                              pcmData:(nullable NSData *)pcmData;

// 跨异步队列保留最早输入到达时间。
- (void)tsai_appendDeviceChatOpusData:(nullable NSData *)opusData
                            pcmData:(nullable NSData *)pcmData
              receivedAtNanoseconds:(uint64_t)arrivalNanoseconds;

// 将处理器出口绑定到已确认的任务、厂商 session 和代次。
- (void)tsai_bindChatAudioProcessorToSession:(nullable id<AIBudsAIChatSessionConvertible>)session
                                    taskId:(NSString *)taskId
                                generation:(NSUInteger)generation;

/**
 * @brief Handle successful chat startup
 * @chinese 处理对话启动成功
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param generation EN: Input generation. CN: 输入代际。
 * @param session EN: AIBuds chat session. CN: AIBuds 对话会话。
 */
- (void)tsai_handleChatStartSuccessForTaskId:(NSString *)taskId
                                  generation:(NSUInteger)generation
                                     session:(id<AIBudsAIChatSessionConvertible>)session;

/**
 * @brief Handle failed chat startup
 * @chinese 处理对话启动失败
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param generation EN: Input generation. CN: 输入代际。
 * @param error EN: Startup error. CN: 启动错误。
 */
- (void)tsai_handleChatStartFailureForTaskId:(NSString *)taskId
                                  generation:(NSUInteger)generation
                                       error:(NSError *)error;

/**
 * @brief Handle chat startup timeout
 * @chinese 处理对话启动超时
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param generation EN: Input generation. CN: 输入代际。
 */
- (void)tsai_handleChatStartupTimeoutForTaskId:(NSString *)taskId
                                    generation:(NSUInteger)generation;

/**
 * @brief Fail and reset the active chat immediately
 * @chinese 立即失败并重置当前对话
 * @param error EN: Terminal error. CN: 终止错误。
 * @param endReason EN: Terminal reason. CN: 终止原因。
 */
- (void)tsai_failCurrentChatImmediatelyWithError:(NSError *)error
                                       endReason:(TSAIChatEndReason)endReason;

/**
 * @brief Handle chat text data
 * @chinese 处理对话文本数据
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param data EN: AIBuds chat data. CN: AIBuds 对话数据。
 */
- (void)tsai_handleChatDataForTaskId:(NSString *)taskId
                                data:(AIBudsAIChatDataModel *)data;

/**
 * @brief Handle chat intent data
 * @chinese 处理对话意图数据
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param intent EN: AIBuds intent data. CN: AIBuds 意图数据。
 */
- (void)tsai_handleChatIntentForTaskId:(NSString *)taskId
                                intent:(AIBudsAIChatIntentModel *)intent;

/**
 * @brief Handle chat voice data
 * @chinese 处理对话语音数据
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param voiceData EN: AIBuds voice data. CN: AIBuds 语音数据。
 */
- (void)tsai_handleChatVoiceDataForTaskId:(NSString *)taskId
                                voiceData:(AIBudsAIChatVoiceDataModel *)voiceData;

/**
 * @brief Handle a chat event
 * @chinese 处理对话事件
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param event EN: AIBuds event data. CN: AIBuds 事件数据。
 */
- (void)tsai_handleChatEventForTaskId:(NSString *)taskId
                                event:(AIBudsAIChatEventModel *)event;

/**
 * @brief Cache a chat runtime error
 * @chinese 缓存对话运行错误
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param error EN: Runtime error. CN: 运行错误。
 */
- (void)tsai_handleChatErrorForTaskId:(NSString *)taskId
                                error:(NSError *)error;

/**
 * @brief Handle chat completion
 * @chinese 处理对话结束
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param report EN: AIBuds report. CN: AIBuds 报告。
 */
- (void)tsai_handleChatFinishForTaskId:(NSString *)taskId
                                 report:(AIBudsAIChatSessionReportModel *)report;

/** @brief Clear active chat state @chinese 清理当前对话状态 */
- (void)tsai_resetCurrentChatSession;
/**
 * @brief Finish the current chat task locally when the vendor never reports finish
 * @chinese 厂商迟迟不回 finish 时，在本地收口当前对话任务（构建报告、重置并回调 completion）
 * @param reason EN: Log reason. CN: 日志原因。
 */
- (void)tsai_finishCurrentChatSessionLocallyWithReason:(NSString *)reason;

/**
 * @brief Deliver chat content
 * @chinese 下发对话内容
 * @param content EN: Chat content. CN: 对话内容。
 */
- (void)tsai_emitChatContent:(TSAIChatContent *)content;

/**
 * @brief Deliver a chat event
 * @chinese 下发对话事件
 * @param eventType EN: Normalized event type. CN: 标准化事件类型。
 */
- (void)tsai_emitChatEvent:(TSAIChatEventType)eventType;
/**
 * @brief Deliver a chat event carrying a round index and the related intent
 * @chinese 派发携带轮次序号与相关意图的对话事件
 * @param eventType EN: Event type. CN: 事件类型。
 * @param roundIndex EN: Round index, -1 for session-level. CN: 轮次序号，会话级为 -1。
 * @param intent EN: Related intent or nil. CN: 相关意图，可为 nil。
 */
- (void)tsai_emitChatEvent:(TSAIChatEventType)eventType
                roundIndex:(NSInteger)roundIndex
                    intent:(nullable TSAIChatIntent *)intent;

/**
 * @brief Deliver chat completion
 * @chinese 下发对话完成结果
 * @param completion EN: Completion callback. CN: 完成回调。
 * @param report EN: Chat report. CN: 对话报告。
 * @param error EN: Completion error. CN: 完成错误。
 */
- (void)tsai_callChatCompletion:(nullable TSAIChatCompletionBlock)completion
                         report:(nullable TSAIChatReport *)report
                          error:(nullable NSError *)error;

/**
 * @brief Deliver chat state
 * @chinese 下发对话状态
 * @param state EN: Chat state. CN: 对话状态。
 */
- (void)tsai_notifyChatState:(TSAIChatState)state;

@end

/** @brief Single round lifecycle @chinese 单轮对话生命周期 */
@interface TSAIBudsAssistantProvider (SingleRound)

/** @brief Finish current input and wait for reply @chinese 结束当前输入并等待回复
 * @param taskId Active task / 当前任务标识 */
- (void)tsai_finishChatInputWithTaskId:(NSString *)taskId;

/** @brief Submit a text question @chinese 提交文本提问
 * @param text Question / 问题
 * @param taskId Active task / 当前任务标识
 * @return Whether accepted / 是否受理 */
- (BOOL)tsai_sendChatText:(NSString *)text taskId:(NSString *)taskId;

/** @brief Interrupt AI reply playback @chinese 中断 AI 回复播放
 * @param taskId Active task / 当前任务标识 */
- (void)tsai_interruptChatPlaybackWithTaskId:(NSString *)taskId;

/** @brief Finish after the processor drains @chinese 处理器排空后结束输入
 * @param reason Trigger / 结束原因 */
- (void)tsai_finishFlushedChatInputWithReason:(NSString *)reason;

/** @brief Arm a bounded wait for text readiness @chinese 启动文字服务就绪超时 */
- (void)tsai_armConnectWatchdog;
/** @brief Finish after delivering the final content @chinese 交付末片内容后判断是否结束 */
- (void)tsai_evaluateSingleRoundCompletion;
/** @brief Create a timer bound to the task @chinese 创建绑定任务的计时器
 * @param delay Delay / 延迟秒数
 * @param handler Callback / 触发回调
 * @return Active timer / 已启动的计时器 */
- (dispatch_source_t)tsai_makeChatTimerWithDelay:(NSTimeInterval)delay
                                         handler:(void (^)(TSAIBudsAssistantProvider *provider))handler;
/** @brief Cancel a chat timer. @chinese 取消对话计时器。
 * @param timer Timer to cancel, if present. 待取消的计时器，可为空。 */
- (void)tsai_cancelChatTimer:(nullable dispatch_source_t)timer;
/** @brief Whether the current chat runs in SingleRound mode @chinese 当前会话是否为单轮模式 */
- (BOOL)tsai_isSingleRoundChat;
/** @brief Whether AIKit feeds external PCM to the vendor @chinese 当前路由是否由 AIKit 推送外部 PCM */
- (BOOL)tsai_chatUsesExternalPCM;
/** @brief Session started hook @chinese 会话启动成功钩子 */
- (void)tsai_singleRoundDidStartSession:(id<AIBudsAIChatSessionConvertible>)session;
/**
 * @brief Arm the input timers from now (single round: input idle + maximum input; continuous: idle)
 * @chinese 从现在起设定输入计时（单轮：输入空闲 + 最长输入；畅聊：空闲）
 * @param reason EN: Log reason (sessionStarted / inputReady). CN: 日志原因（sessionStarted / inputReady）。
 */
- (void)tsai_armInputTimersWithReason:(NSString *)reason;
/** @brief Session reset hook @chinese 会话重置钩子 */
- (void)tsai_singleRoundResetState;
/** @brief Vendor event hook; NO means swallow @chinese 厂商事件钩子，返回 NO 表示吞掉 */
- (BOOL)tsai_singleRoundShouldForwardVendorEvent:(AIBudsAIChatEventType)eventType;
/** @brief Vendor text data hook; NO means drop @chinese 厂商文本数据钩子，返回 NO 表示丢弃 */
- (BOOL)tsai_singleRoundShouldForwardChatData:(AIBudsAIChatDataModel *)data
                                    roundIndex:(NSInteger)roundIndex;
/** @brief Vendor voice data hook @chinese 厂商音频数据钩子 */
- (void)tsai_singleRoundDidReceiveVoiceDataFinal:(BOOL)isFinal;
/** @brief Vendor error hook: aborts an unfinished single round at once @chinese 厂商报错钩子：单轮未完成时立即收口 */
- (void)tsai_singleRoundDidReceiveError:(NSError *)error;
/** @brief Forward outbound PCM, buffering while the cloud link is not ready @chinese 转发出站 PCM；云端未就绪时缓冲 */
- (void)tsai_forwardOutboundPCM:(NSData *)pcmData
                      toSession:(id<AIBudsAIChatSessionConvertible>)session;
/**
 * @brief Open the outbound gate: cancel the connect watchdog, flush buffered PCM / text, emit ServiceReady
 * @chinese 放开出站闸门：取消连接看门狗，冲刷缓冲的音频 / 文本并下发 ServiceReady
 * @param reason EN: Log reason. CN: 日志原因。
 */
- (void)tsai_openChatOutboundGateWithReason:(NSString *)reason;
/** @brief Vendor session finish hook @chinese 厂商会话结束钩子 */
- (void)tsai_singleRoundWillFinishSession;
/**
 * @brief The cloud recognized "exit dialog" (dialog.exit): end the whole chat with DialogExit
 * @chinese 云端识别到「退出对话」（dialog.exit）：按 DialogExit 结束整个会话
 * @param roundIndex EN: Round the intent belongs to (log only). CN: 意图所属轮次（仅日志）。
 */
- (void)tsai_endChatForDialogExitWithRoundIndex:(NSInteger)roundIndex;
/** @brief Diagnostics: measure input PCM forwarded to the vendor @chinese 诊断：统计送往厂商的输入 PCM 电平 */
- (void)tsai_diagRecordForwardedMicPCM:(NSData *)pcmData;
/** @brief Diagnostics: count input PCM dropped by the input gate @chinese 诊断：统计被输入门控丢弃的输入 PCM */
- (void)tsai_diagRecordGatedMicPCM:(NSData *)pcmData;
/** @brief Diagnostics: log the vendor VAD start against the input levels @chinese 诊断：记录厂商 VAD 开始说话的时刻 */
- (void)tsai_diagLogVadStart;
/**
 * @brief Diagnostics: log the input level summary of the current round
 * @chinese 诊断：打印本轮输入电平汇总
 * @param stage EN: Log stage, e.g. finishInput / roundEnd. CN: 日志阶段，如 finishInput / roundEnd。
 */
- (void)tsai_diagLogMicSummaryWithStage:(NSString *)stage;
/** @brief Diagnostics: close the round and add it to the vendor-session history @chinese 诊断：结束本轮并累计到厂商会话音频历史 */
- (void)tsai_diagCloseMicRound;
/** @brief Diagnostics: a fresh vendor session starts @chinese 诊断：新建厂商会话，清空音频历史 */
- (void)tsai_diagResetVendorSessionAudioHistory;
/** @brief Diagnostics: log the audio history of an adopted warm session @chinese 诊断：打印被复用保活会话的音频历史 */
- (void)tsai_diagLogAdoptedVendorSessionAudioHistory;
@end

/** @brief Session reuse (warm single-round session) contract @chinese 会话复用（单轮保活）契约 */
@interface TSAIBudsAssistantProvider (SessionReuse)

/** @brief Reserve a compatible idle session @chinese 为当前转写保留可复用会话 */
- (void)tsai_reserveCompatibleWarmChatForTranscription;
/** @brief Return an unused reservation to its original idle deadline @chinese 未接管的保活会话恢复原空闲截止时间 */
- (void)tsai_releaseUnusedWarmChatReservation;
/** @brief Whether this config may reuse / keep a warm vendor session @chinese 该配置是否允许复用 / 保活厂商会话 */
- (BOOL)tsai_chatSessionReuseEnabledForConfig:(nullable TSAIChatConfig *)config;
/**
 * @brief Whether the host manages input, reply and continuous idle timeouts
 * @chinese 是否由主机管理输入、回复与畅聊空闲超时
 * @param config EN: Current chat configuration. CN: 当前对话配置。
 * @return EN: YES for processed or reusable sessions. CN: 受处理或可复用的会话返回 YES。
 */
- (BOOL)tsai_isHostTimingManagedForConfig:(nullable TSAIChatConfig *)config;
/**
 * @brief Update input idle timing eligibility on the chat queue
 * @chinese 在对话队列更新输入空闲计时资格
 * @param eligible EN: Whether a new idle countdown may start. CN: 是否允许开始新的空闲倒计时。
 */
- (void)tsai_handleInputIdleTimingEligibility:(BOOL)eligible;
/**
 * @brief Configure a host-managed one-shot timer before activation
 * @chinese 在启动前配置主机管理的一次性计时器
 * @param timer
 * EN: Suspended timer; its owner records its identity and resumes it afterward.
 * CN: 挂起中的计时器；调用方随后记录其身份并启动。
 * @param timeout
 * EN: Full countdown duration in seconds from now.
 * CN: 从现在起完整倒计时的秒数。
 * @param leeway
 * EN: Allowed scheduling tolerance in seconds.
 * CN: 允许的调度误差秒数。
 * @param handler
 * EN: Event handler executed on the chat queue.
 * CN: 在对话队列执行的事件处理块。
 */
- (void)tsai_configureHostChatTimer:(dispatch_source_t)timer
                          timeout:(NSTimeInterval)timeout
                           leeway:(NSTimeInterval)leeway
                          handler:(dispatch_block_t)handler;
/** @brief Effective idle timeout after clamping @chinese 钳位后的保活空闲时长 */
- (NSTimeInterval)tsai_effectiveRoundIdleTimeoutForConfig:(nullable TSAIChatConfig *)config;
/** @brief Vendor no-input timeout to request for this config @chinese 本配置应下发给厂商的无输入超时 */
- (NSTimeInterval)tsai_vendorAutoEndDurationForConfig:(TSAIChatConfig *)config;
/**
 * @brief Adopt the warm vendor session for a new task when compatible
 * @chinese 配置兼容时让新任务复用保活中的厂商会话
 * @return EN: YES when adopted (start success is dispatched internally). CN: 已复用返回 YES（内部派发启动成功）。
 */
- (BOOL)tsai_adoptWarmChatSessionIfPossibleForTaskId:(NSString *)taskId
                                           generation:(NSUInteger)generation
                                         vendorConfig:(AIBudsAIChatSessionConfig *)vendorConfig;
/**
 * @brief Drop the warm vendor session
 * @chinese 丢弃保活中的厂商会话
 * @param reason EN: Log reason. CN: 日志原因。
 * @param stopVendor EN: Whether to stop the vendor session. CN: 是否停止厂商会话。
 */
- (void)tsai_discardWarmChatSessionWithReason:(NSString *)reason stopVendor:(BOOL)stopVendor;
/**
 * @brief Park the live vendor session and complete the public task
 * @chinese 将当前厂商会话转入保活并结束公开任务
 * @return EN: YES when parked. CN: 已转入保活返回 YES。
 */
- (BOOL)tsai_parkVendorChatSessionAfterRound;
/**
 * @brief Park a vendor session whose websocket is still connecting instead of stopping it
 * @chinese 把云端尚未连通（ws 仍在握手）的厂商会话转入保活并结束公开任务，而不是 stopAIChat
 * @discussion EN: Stopping a CONNECTING StarBurst socket leaves an orphan socket that silently
 *   opens later and blocks every subsequent start (no 30001 → 2003 after 8s). Keeping the
 *   session warm lets the next start adopt it once it connects.
 *   CN: 对握手中的 StarBurst socket 调用 stop 只发 interrupt、不取消连接，之后它自行连上成为
 *   僵尸 ws，后续每次 start 都不再建连（无 30001 → 8s 后 2003）。转入保活后下一次 start
 *   在其连通后直接复用。
 * @return EN: YES when parked. CN: 已转入保活返回 YES。
 */
- (BOOL)tsai_parkConnectingVendorChatSessionForTaskId:(NSString *)taskId
                                           generation:(NSUInteger)generation;
/** @brief Whether a vendor callback belongs to the warm session @chinese 厂商回调是否属于保活会话 */
- (BOOL)tsai_isWarmChatVendorTaskId:(nullable NSString *)vendorTaskId;
/** @brief Vendor finish while warm @chinese 保活期间厂商会话结束 */
- (void)tsai_handleWarmChatFinishWithReport:(nullable AIBudsAIChatSessionReportModel *)report;
/** @brief Vendor error while warm @chinese 保活期间厂商报错 */
- (void)tsai_handleWarmChatError:(NSError *)error;
/** @brief Vendor event while warm @chinese 保活期间厂商事件 */
- (void)tsai_handleWarmChatEvent:(AIBudsAIChatEventModel *)event;
/** @brief Arm the host-managed in-round no-input timer @chinese 启动主机管理的轮内无输入计时 */
- (void)tsai_armInputIdleTimerIfNeeded;
/** @brief Cancel the in-round no-input timer @chinese 取消轮内无输入计时 */
- (void)tsai_cancelInputIdleTimer;
/**
 * @brief (Re)arm the host-managed continuous-mode no-input timer
 * @chinese （重新）启动主机管理的畅聊无输入计时
 * @discussion EN: Replaces the relaxed vendor autoEnd. Processed sessions suspend the countdown during
 *             playback and recovery, then start a full interval when input becomes eligible.
 *             CN: 替代被放宽的厂商 autoEnd。受处理会话在播放与恢复期间暂停倒计时，
 *             输入重新具备计时资格后按完整时长开始。
 */
- (void)tsai_armContinuousIdleTimerIfNeeded;
/** @brief Arm the host-managed wait-for-reply timer after input ends @chinese 输入结束后启动主机管理的等待回复计时 */
- (void)tsai_armReplyWaitTimerIfNeeded;
/**
 * @brief Arm the wait-for-reply timer with an explicit timeout
 * @chinese 以指定时长启动等待回复计时
 * @param timeout EN: Seconds to wait. CN: 等待秒数。
 * @param shortened EN: YES when this is the short "no speech detected" wait. CN: 是否为「未检测到语音」的缩短等待。
 */
- (void)tsai_armReplyWaitTimerWithTimeout:(NSTimeInterval)timeout shortened:(BOOL)shortened;
/** @brief Cancel the wait-for-reply timer @chinese 取消等待回复计时 */
- (void)tsai_cancelReplyWaitTimer;
@end

/** @brief Client-action intent (e.g. LocationQuery) contract @chinese 需客户端补充信息的意图（如 LocationQuery）契约 */
@interface TSAIBudsAssistantProvider (Intent)
/**
 * @brief Start waiting for the App to act on a client-action intent
 * @chinese 开始等待 App 处理需客户端补充信息的意图
 * @param intent EN: The intent with requiresClientAction = YES. CN: requiresClientAction 为 YES 的意图。
 * @param roundIndex EN: Round the intent belongs to. CN: 意图所属轮次。
 */
- (void)tsai_beginPendingClientIntent:(TSAIChatIntent *)intent roundIndex:(NSInteger)roundIndex;
/**
 * @brief Clear the pending client-action intent and resume regular idle timers
 * @chinese 清除待处理意图并恢复常规空闲计时
 * @param reason EN: Log reason. CN: 日志原因。
 */
- (void)tsai_clearPendingClientIntentWithReason:(NSString *)reason;
/** @brief Whether a client-action intent is pending @chinese 是否有待处理的客户端动作意图 */
- (BOOL)tsai_hasPendingClientIntent;
/**
 * @brief Inspect incoming chat data for the pending round: clears the pending state on answer,
 *        tells the caller whether the Question echo of a replay should be suppressed
 * @chinese 用到达的对话数据更新待处理状态：收到回答即清除；返回是否应抑制重发文本的 Question 回显
 * @param data EN: Vendor chat data. CN: 厂商对话数据。
 * @param roundIndex EN: Resolved round index. CN: 解析后的轮次序号。
 * @return EN: YES when the Question part must not be forwarded. CN: Question 部分不应下发时返回 YES。
 */
- (BOOL)tsai_pendingIntentShouldSuppressQuestionForData:(AIBudsAIChatDataModel *)data
                                              roundIndex:(NSInteger)roundIndex;
/**
 * @brief Replay the pending round with supplementary text (public entry, any queue)
 * @chinese 用补充文本重发待处理的轮次（公开入口，任意队列）
 * @param text EN: Replay text. CN: 重发文本。
 * @param taskId EN: Public task identifier. CN: 公开任务标识。
 * @return EN: YES if accepted. CN: 接受返回 YES。
 */
- (BOOL)tsai_replayPendingIntentRoundWithText:(NSString *)text taskId:(NSString *)taskId;
/** @brief Reset intent state on session reset @chinese 会话重置时清理意图状态 */
- (void)tsai_intentResetState;
@end

@interface TSAIBudsAssistantProvider (Mapping)

/**
 * @brief Build an AIBuds chat configuration
 * @chinese 构建 AIBuds 对话配置
 * @param config EN: Public chat configuration. CN: 公开对话配置。
 * @return EN: AIBuds chat configuration. CN: AIBuds 对话配置。
 */
- (AIBudsAIChatSessionConfig *)tsai_buildAIBudsConfigFromChatConfig:(TSAIChatConfig *)config;

/**
 * @brief Resolve the active AIBuds audio channel
 * @chinese 解析当前 AIBuds 音频通道
 * @return EN: AIBuds audio channel. CN: AIBuds 音频通道。
 */
- (AIBudsAIChatAudioChannel)tsai_currentAudioChannel;

/**
 * @brief Build a normalized chat report
 * @chinese 构建标准化对话报告
 * @param taskId EN: Client task identifier. CN: 客户端任务标识。
 * @param aibudsReport EN: AIBuds report. CN: AIBuds 报告。
 * @return EN: Normalized chat report. CN: 标准化对话报告。
 */
- (TSAIChatReport *)tsai_buildChatReportWithTaskId:(NSString *)taskId
                                      aibudsReport:(nullable AIBudsAIChatSessionReportModel *)aibudsReport;

/**
 * @brief Resolve the normalized chat end reason
 * @chinese 解析标准化对话结束原因
 * @return EN: Chat end reason. CN: 对话结束原因。
 */
- (TSAIChatEndReason)tsai_resolveChatEndReason;

/**
 * @brief Resolve the round index for a question
 * @chinese 解析问题对应的轮次序号
 * @param questionId EN: Question identifier. CN: 问题标识。
 * @return EN: Round index. CN: 轮次序号。
 */
- (NSInteger)tsai_roundIndexForQuestionId:(NSString *)questionId;

/**
 * @brief Map an AIBuds event type
 * @chinese 映射 AIBuds 事件类型
 * @param aibudsEvent EN: AIBuds event type. CN: AIBuds 事件类型。
 * @return EN: Normalized event type. CN: 标准化事件类型。
 */
- (TSAIChatEventType)tsai_mapAIBudsEventType:(AIBudsAIChatEventType)aibudsEvent;

/**
 * @brief Map an AIBuds intent type
 * @chinese 映射 AIBuds 意图类型
 * @param aibudsIntent EN: AIBuds intent type. CN: AIBuds 意图类型。
 * @return EN: Normalized intent type. CN: 标准化意图类型。
 */
- (TSAIChatIntentType)tsai_mapAIBudsIntentType:(AIBudsAIIntentType)aibudsIntent;

@end

/** @brief Device input implementation contract @chinese 设备输入实现契约 */
@interface TSAIBudsAssistantProvider (DeviceInput)

/** @brief Bind the current task and input source. @chinese 绑定本轮任务和音频来源。 */
- (void)tsai_bindTranscriptionInput;

/** @brief Reject new frames before queueing a finish request @chinese 在结束请求入队前截止本轮新音频
 * @param taskId Active task / 当前任务标识 */
- (void)tsai_sealTranscriptionInputForTaskId:(NSString *)taskId;

/**
 * @brief Seal and drain accepted input on the chat queue.
 * @chinese 在对话队列截止并排空已接纳音频。
 * @return EN: NO on a terminal input failure. CN: 输入故障已结束任务时返回 NO。
 */
- (BOOL)tsai_closeTranscriptionInput;

/**
 * @brief Accept external audio without waiting for the business queue.
 * @chinese 不等待对话队列，按任务登记外部音频。
 * @param opusData EN: Device Opus data. CN: 设备 Opus 数据。
 * @param pcmData EN: Decoded PCM. CN: 已解码 PCM。
 * @param taskId EN: Host capture identifier, nil for device input. CN: 宿主采集任务标识，设备音频传 nil。
 * @param arrival EN: Monotonic host arrival timestamp. CN: 主机单调接收时戳。
 * @return EN: NO for legacy chat. CN: 原有对话路径返回 NO。
 */
- (BOOL)tsai_routeTranscriptionOpus:(nullable NSData *)opusData
                               pcm:(nullable NSData *)pcmData
                            taskId:(nullable NSString *)taskId
              receivedAtNanoseconds:(uint64_t)arrival;

/**
 * @brief Map and route a normalized device chat event
 * @chinese 映射并路由标准化设备对话事件
 * @param event EN: Normalized device event. CN: 标准化设备事件。
 * @param audioChannel EN: Device audio channel. CN: 设备音频通道。
 */
- (void)tsai_handleDeviceChatSessionEvent:(TSAIChatDeviceEvent)event
                             audioChannel:(TSAIDeviceBridgeChatAudioChannel)audioChannel;

/**
 * @brief Route incremental device chat audio
 * @chinese 路由设备侧增量对话音频
 * @param opusData EN: Opus data. CN: Opus 数据。
 * @param pcmData EN: PCM data. CN: PCM 数据。
 */
- (void)tsai_handleDeviceChatAudioWithOpusData:(nullable NSData *)opusData
                                       pcmData:(nullable NSData *)pcmData;

@end

/** @brief Manual single round speech input @chinese 按住说话的独立输入阶段 */
@interface TSAIBudsAssistantProvider (Streaming) <TSAIStreamingASRChatProvider>
/** @brief Check the active service @chinese 判断当前厂商
 * @return Whether StarBurst is active / 火山是否处于激活状态 */
- (BOOL)tsai_usesStarBurstChat;
/** @brief Check whether this turn uses a StarBurst text answer session.
 *  @chinese 判断本轮是否使用星芒文字回答会话。
 *  @return YES for direct text or transcribed questions / 纯文字或转写提问时为 YES。 */
- (BOOL)tsai_usesStarBurstTextAnswer;
/** @brief Check the vendor selected for this chat, including the answer phase after transcription.
 *  @chinese 检查本轮绑定的厂商，包含转写后的文字回答阶段。
 *  @return YES for a StarBurst chat / 本轮使用星芒时为 YES。 */
- (BOOL)tsai_usesStarBurstConnection;
/** @brief Verify the active StarBurst connection if readiness is pending.
 *  @chinese 星芒对话尚未就绪时，主动确认当前连接。 */
- (void)tsai_verifyStarBurstConnectionIfNeeded;
/** @brief Invalidate the outstanding query and stop transport retries.
 *  @chinese 撤销待处理的音色回执，停止传输重试。 */
- (void)tsai_cancelStarBurstVerification;
/** @brief Check selection and authorization for this manual request @chinese 核对本轮手动提问的厂商与鉴权代次
 * @return Whether both are current / 是否仍然有效 */
- (BOOL)tsai_isManualChatRouteCurrent;
/** @brief Resolve the vendor-specific chat service @chinese 获取本轮火山专属回答服务
 * @return StarBurst service if available / 可用的火山服务 */
- (nullable id<AIBudsAIChatServiceAPI>)tsai_manualChatService;
/** @brief Check the service and session before a manual submission @chinese 手动单轮发送前核对服务与会话归属
 * @param session Vendor session / 厂商会话
 * @return Whether the session is usable / 会话是否可用 */
- (BOOL)tsai_validateManualChatSession:(id<AIBudsAIChatSessionConvertible>)session;
/** @brief Release the reservation after actual teardown @chinese 确认真实退出后释放对话预约 */
- (void)tsai_releaseChatOwnerIfIdle;
/** @brief Create a transcription for the active vendor @chinese 为当前厂商创建转写
 * @return Per-turn recognizer / 本轮转写器 */
- (nullable TSAIBudsChatTranscription *)tsai_makeChatTranscription;
/** @brief Start external audio and recognition @chinese 启动外部供音转写 */
- (void)tsai_beginChatTranscription;
/** @brief Deliver processed input @chinese 发送处理后的输入
 * @param pcmData Processed samples / 已处理样本 */
- (void)tsai_appendTranscriptionPCM:(NSData *)pcmData;
/** @brief Close input after draining @chinese 排空尾帧后结束输入 */
- (void)tsai_finishTranscriptionInput;
/** @brief Submit once both prerequisites hold @chinese 会话与连接均就绪后提交一次 */
- (void)tsai_submitTranscribedQuestionIfReady;
/** @brief Invalidate active recognition @chinese 撤销本轮转写 */
- (void)tsai_resetChatTranscription;
@end

NS_ASSUME_NONNULL_END
