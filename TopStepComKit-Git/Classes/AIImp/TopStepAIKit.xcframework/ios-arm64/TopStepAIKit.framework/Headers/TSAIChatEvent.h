//
//  TSAIChatEvent.h
//  TopStepAIKit
//
//  Created by 磐石 on 2026/5/18.
//

#import <Foundation/Foundation.h>

@class TSAIChatIntent;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief AI chat session-level event type
 * @chinese AI 对话会话级事件类型
 *
 * @discussion
 * [EN]: Session-level state transitions surfaced to the App for UX feedback
 *       (mic animations, AI playback indicators, error toasts). Keeps only
 *       events the App genuinely reacts to — internal pipeline states
 *       (link layer, auth, etc.) are intentionally not exposed.
 * [CN]: 会话级状态变更，供 App 用于 UI 反馈
 *       （话筒动画、AI 播放指示、错误提示等）。
 *       仅保留 App 真正会响应的事件；
 *       内部链路状态（链路层、鉴权等）不暴露。
 */
typedef NS_ENUM(NSInteger, TSAIChatEventType) {
    /// 未知 / 未设置 (Unknown / unset)
    TSAIChatEventTypeUnknown                = -1,
    /**
     * @brief The session started successfully
     * @chinese 会话已成功启动
     *
     * @discussion
     * [EN]: The cloud session accepted the request. It does not mean the
     *       microphone is capturing yet: for voice input wait for `InputReady`
     *       before telling the user to speak.
     * [CN]: 云端会话已受理请求，不代表麦克风已开。语音输入时请以 `InputReady`
     *       为准提示用户开始说话。
     * [EN]: In explicit ProviderPlayback mode, this means the vendor start API
     *       accepted the operation; it does not assert a separately observed socket connection.
     * [CN]: 显式 ProviderPlayback 模式表示厂商启动接口已接受操作，
     *       不代表额外观测到了 socket 已连接。
     */
    TSAIChatEventTypeSessionStarted         = 1,
    /// VAD 检测到用户开始说话 (VAD detected user speech start)
    TSAIChatEventTypeUserSpeechStarted      = 2,
    /// VAD 检测到用户结束说话 (VAD detected user speech end)
    TSAIChatEventTypeUserSpeechEnded        = 3,
    /// AI 回复音频开始播放 (AI reply audio playback started)
    TSAIChatEventTypeAIPlaybackStarted      = 4,
    /// AI 回复音频正常结束 (AI reply audio playback ended)
    TSAIChatEventTypeAIPlaybackEnded        = 5,
    /// AI 回复音频被用户说话打断 (AI playback interrupted by user speech)
    TSAIChatEventTypeAIPlaybackInterrupted  = 6,
    /// 网络异常 (Network error during the session)
    TSAIChatEventTypeNetworkError           = 7,
    /// 设备 BLE 已断开 (Device BLE disconnected)
    TSAIChatEventTypeBleDisconnected        = 8,
    /// 因长时间无输入会话即将自动结束 (Session about to auto-end due to no input)
    TSAIChatEventTypeAutoEnding             = 9,
    /// 用户输入已结束（手动 / 静默 / 达到上限），等待回复 (Input finished, awaiting reply)
    TSAIChatEventTypeInputFinished          = 10,
    /// 一轮问答完成：回答定稿且播放结束或无播放 (Round completed: answer final and playback ended / none)
    TSAIChatEventTypeRoundCompleted         = 11,
    /**
     * @brief The cloud AI service connection is ready for input
     * @chinese 云端 AI 服务连接就绪，可接收输入
     *
     * @discussion
     * [EN]: Emitted after `SessionStarted` once the vendor reports the cloud
     *       link is connected. The SDK already gates all outbound data on this
     *       internally; Apps may use it for diagnostics or a "connecting" hint.
     * [CN]: `SessionStarted` 之后、厂商回报云端链路已连接时发出。SDK 内部已按此
     *       事件对所有出站数据做闸门；App 可用于诊断或「连接中」提示。
     * [EN]: A native-playing provider may instead use its documented input-admission
     *       guarantee after start; this mode does not expose transport telemetry.
     * [CN]: 原生播放 Provider 可依据厂商说明，在 start 后允许提交输入时发出；
     *       此模式不提供传输层连接观测。
     */
    TSAIChatEventTypeServiceReady           = 12,
    /**
     * @brief Waiting for the App to act on a client-action intent timed out
     * @chinese 等待 App 处理「需客户端补充信息」的意图超时
     *
     * @discussion
     * [EN]: Emitted when a `requiresClientAction` intent (e.g. LocationQuery)
     *       stayed pending for `TSAIChatConfig.intentActionTimeout` without a
     *       replay or an answer. `roundIndex` / `intent` identify the round.
     *       SingleRound: the session then ends with
     *       `TSAIErrorCodeIntentActionRequired`. Continuous: only this round
     *       is given up, the session keeps running.
     * [CN]: `requiresClientAction` 的意图（如 LocationQuery）在
     *       `TSAIChatConfig.intentActionTimeout` 内既没有重发也没有回答时发出，
     *       `roundIndex` / `intent` 标识是哪一轮。单轮：随后会话以
     *       `TSAIErrorCodeIntentActionRequired` 结束；畅聊：仅放弃本轮，会话继续。
     */
    TSAIChatEventTypeIntentActionTimedOut   = 13,
    /**
     * @brief Local playback of an AI reply failed
     * @chinese AI 回复的本机播放失败
     *
     * @discussion
     * [EN]: Only emitted when the SDK plays the reply on the phone (built-in
     *       speaker / system default / A2DP output). Emitted once when one
     *       round's voice fails to finish (that round falls back to text, later
     *       rounds keep playing), or once per session when the output route
     *       itself becomes unusable (the rest of the session is text only).
     *       The session keeps running in both cases; Apps may show a hint.
     *       `roundIndex` is the failed round, or -1 for an output-route failure.
     * [CN]: 仅在 SDK 负责本机播放（手机扬声器 / 系统默认 / A2DP 输出）时发出。
     *       某一轮语音未能播完时发出（该轮仅保留文字，后续轮次照常播放）；
     *       或输出链路本身不可用时整场发出一次（此后仅文字）。两种情况会话都继续，
     *       App 可据此提示用户。`roundIndex` 为失败的轮次，输出链路故障时为 -1。
     */
    TSAIChatEventTypeAIPlaybackFailed       = 14,
    /**
     * @brief The microphone is capturing; speech from now on is recorded
     * @chinese 麦克风已开始出数据，此后说的话会被录入
     *
     * @discussion
     * [EN]: Voice-input sessions only, once per session. Guaranteed after
     *       `SessionStarted` and before any `UserSpeechStarted` of the session.
     *       Phone microphone: the first captured buffer arrived; earbuds
     *       microphone: HFP is ready; device Opus input / PCM supplied by the
     *       App: right after `SessionStarted`. Not emitted for text sessions.
     *       When the microphone fails to start it is not emitted and the session
     *       ends with an error (same error codes as before); after it, the
     *       session may still end with a runtime failure (1023).
     * [CN]: 仅语音输入会话发出，每个会话一次。保证在 SessionStarted 之后、本会话任何
     *       UserSpeechStarted 之前。手机麦：首个采音缓冲到达；耳机麦：HFP 就绪；
     *       设备 Opus 输入 / App 提供 PCM：SessionStarted 之后立即发出。文字会话不发。
     *       麦克风启动失败时不发，会话以错误结束（错误码与原来相同）；
     *       发出之后仍可能因运行期失效（1023）以错误结束。
     * [EN]: With explicit ProviderPlayback and vendor microphone capture, readiness
     *       uses the vendor's successful capture-start result/activity state, since
     *       the first microphone buffer is owned by that SDK and is not exposed.
     * [CN]: 显式 ProviderPlayback 且由厂商采麦时，依据厂商成功启动采集的结果或活动状态；
     *       首个麦克风缓冲由厂商 SDK 持有，不会对外暴露。
     */
    TSAIChatEventTypeInputReady             = 15,
    /**
     * @brief The current round failed without a complete answer. The session can continue.
     * @chinese 本轮未得到完整回答，连续会话将尝试恢复。使用 roundIndex 关联问题。
     */
    TSAIChatEventTypeRoundFailed            = 16,
};

/**
 * @brief AI chat session-level event
 * @chinese AI 对话会话级事件
 *
 * @discussion
 * [EN]: Delivered through the `onEvent` callback. Distinct from `onContent`
 *       in that events are low-frequency state transitions, while content is
 *       high-frequency streaming data.
 * [CN]: 通过 `onEvent` 回调下发。
 *       与 `onContent` 区分：事件为低频状态变更，内容为高频流式数据。
 */
@interface TSAIChatEvent : NSObject

/**
 * @brief Task identifier (the same one returned synchronously by startChat...)
 * @chinese 任务唯一标识（与 startChat... 同步返回的 taskId 相同）
 */
@property (nonatomic, copy) NSString *taskId;

/**
 * @brief Event type
 * @chinese 事件类型
 */
@property (nonatomic, assign) TSAIChatEventType eventType;

/**
 * @brief Event timestamp
 * @chinese 事件发生时间
 */
@property (nonatomic, copy) NSDate *timestamp;

/**
 * @brief Round index this event belongs to, -1 when it is session-level
 * @chinese 事件所属轮次序号，会话级事件为 -1
 *
 * @note
 * [EN]: Identifies the affected round for IntentActionTimedOut, RoundFailed
 *       and per-round AIPlaybackFailed.
 * [CN]: 意图超时、本轮失败及单轮播放失败事件使用此值标识受影响的轮次。
 */
@property (nonatomic, assign) NSInteger roundIndex;

/**
 * @brief The pending intent related to this event, if any
 * @chinese 与本事件相关的待处理意图（若有）
 *
 * @note
 * [EN]: Set for `IntentActionTimedOut`; nil for other events.
 * [CN]: `IntentActionTimedOut` 时携带，其它事件为 nil。
 */
@property (nonatomic, strong, nullable) TSAIChatIntent *intent;

@end

NS_ASSUME_NONNULL_END
