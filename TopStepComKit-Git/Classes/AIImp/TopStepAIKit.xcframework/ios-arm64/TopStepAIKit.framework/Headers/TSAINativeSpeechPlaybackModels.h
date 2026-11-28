#import <Foundation/Foundation.h>

#import "TSAIDefines.h"

@class TSAIAudioRouteConfiguration;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Observable native playback state
 * @chinese 可观察的原生播报状态
 */
typedef NS_ENUM(NSInteger, TSAINativeSpeechPlaybackEventType) {
    TSAINativeSpeechPlaybackEventTypeSynthesizing,
    TSAINativeSpeechPlaybackEventTypePlaying,
    TSAINativeSpeechPlaybackEventTypePaused,
    TSAINativeSpeechPlaybackEventTypeFinished,
};

/**
 * @brief Reason native playback terminated
 * @chinese 原生播报终止原因
 */
typedef NS_ENUM(NSInteger, TSAINativeSpeechPlaybackEndReason) {
    TSAINativeSpeechPlaybackEndReasonCompleted,
    TSAINativeSpeechPlaybackEndReasonStopped,
    TSAINativeSpeechPlaybackEndReasonCancelled,
    TSAINativeSpeechPlaybackEndReasonError,
};

/**
 * @brief Observed state of optional playback file output
 * @chinese 可选播报文件输出的观测状态
 */
typedef NS_ENUM(NSInteger, TSAINativeSpeechOutputFileState) {
    /// @brief File output was not requested @chinese 未请求文件输出
    TSAINativeSpeechOutputFileStateNotRequested,
    /// @brief Owned path is provisional; writer closure and format are unverified @chinese 自有路径待验证，尚未证明写入关闭或格式
    TSAINativeSpeechOutputFileStateProvisional,
    /// @brief File output could not be started or safely associated @chinese 文件输出未能启动或无法安全关联
    TSAINativeSpeechOutputFileStateUnavailable,
};

/**
 * @brief Configuration for Provider-owned speech playback
 * @chinese 由 Provider 持有的语音播报配置
 */
@interface TSAINativeSpeechPlaybackConfig : NSObject <NSCopying>
/**
 * @brief Speech language
 * @chinese 播报语言
 *
 * @discussion
 * [EN]: Unknown resolves to the Provider default; Auto is invalid.
 * [CN]: Unknown 使用 Provider 默认值，Auto 为非法值。
 *
 * @note
 * [EN]: Defaults to Unknown.
 * [CN]: 默认 Unknown。
 */
@property (nonatomic, assign) TSAILanguage language;
/**
 * @brief Voice identifier
 * @chinese 音色标识
 *
 * @discussion
 * [EN]: Nil uses the Provider default voice for the resolved language.
 * [CN]: nil 使用解析后语言的 Provider 默认音色。
 *
 * @note
 * [EN]: Defaults to nil.
 * [CN]: 默认为 nil。
 */
@property (nonatomic, copy, nullable) NSString *voiceName;
/**
 * @brief Requested audio route
 * @chinese 请求的音频路由
 *
 * @discussion
 * [EN]: Native playback may reject routes it cannot enforce.
 * [CN]: 原生播放会拒绝无法兑现的指定路由。
 *
 * @note
 * [EN]: Defaults to nil, meaning the system default output.
 * [CN]: 默认为 nil，表示系统默认输出。
 */
@property (nonatomic, copy, nullable) TSAIAudioRouteConfiguration *audioRouteConfiguration;
/**
 * @brief Optional basename for playback-associated PCM output
 * @chinese 可选的播报附带PCM输出文件名
 *
 * @discussion
 * [EN]: Nil requests playback only. A nonnil value requests playback and file output, not audio-only synthesis.
 * [CN]: nil仅请求播放；非nil请求播放并输出文件，不表示纯音频合成。
 *
 * @note
 * [EN]: Use an ASCII basename such as speech.pcm; directories, traversal and existing-file reuse are rejected.
 * [CN]: 使用speech.pcm等ASCII基本文件名；拒绝目录、路径穿越及复用已有文件。
 */
@property (nonatomic, copy, nullable) NSString *outputFileName;
@end

/**
 * @brief A native speech playback observation
 * @chinese 原生语音播报状态观测
 */
@interface TSAINativeSpeechPlaybackEvent : NSObject
/**
 * @brief Owning task identifier
 * @chinese 所属任务标识
 *
 * @discussion
 * [EN]: Equals the identifier returned when playback starts.
 * [CN]: 与启动播报时同步返回的标识相同。
 *
 * @note
 * [EN]: Assigned by the Provider before delivery.
 * [CN]: 由 Provider 在交付前设置。
 */
@property (nonatomic, copy) NSString *taskId;
/**
 * @brief Observed state
 * @chinese 观测到的状态
 *
 * @discussion
 * [EN]: Synthesis completion alone does not imply playback completion.
 * [CN]: 合成完成本身不表示播报完成。
 *
 * @note
 * [EN]: Only reported SDK states are emitted.
 * [CN]: 只交付 SDK 真实报告的状态。
 */
@property (nonatomic, assign) TSAINativeSpeechPlaybackEventType eventType;
@end

/**
 * @brief Terminal playback report with explicit provisional file observations
 * @chinese 显式记录待验证文件观测的播报终态报告
 */
@interface TSAINativeSpeechPlaybackReport : NSObject
/**
 * @brief Owning task identifier
 * @chinese 所属任务标识
 *
 * @discussion
 * [EN]: Correlates the report with playback events.
 * [CN]: 用于关联播报事件。
 *
 * @note
 * [EN]: Assigned before completion.
 * [CN]: 在完成回调前设置。
 */
@property (nonatomic, copy) NSString *taskId;
/**
 * @brief Task admission time
 * @chinese 任务受理时间
 *
 * @discussion
 * [EN]: Does not claim the first audible sample time.
 * [CN]: 不表示首个声音实际播放的时间。
 *
 * @note
 * [EN]: Assigned by the Provider.
 * [CN]: 由 Provider 设置。
 */
@property (nonatomic, copy) NSDate *startTime;
/**
 * @brief Terminal observation time
 * @chinese 终态观测时间
 *
 * @discussion
 * [EN]: Does not prove physical audio-session draining.
 * [CN]: 不证明音频会话已经物理排空。
 *
 * @note
 * [EN]: Assigned before completion.
 * [CN]: 在完成回调前设置。
 */
@property (nonatomic, copy) NSDate *endTime;
/**
 * @brief Terminal reason
 * @chinese 终止原因
 *
 * @discussion
 * [EN]: Completed requires the SDK playback-finish observation.
 * [CN]: Completed 必须来自 SDK 播报结束观测。
 *
 * @note
 * [EN]: Errors are also delivered through completion.
 * [CN]: 错误同时通过完成回调交付。
 */
@property (nonatomic, assign) TSAINativeSpeechPlaybackEndReason endReason;
/**
 * @brief State of optional playback file output
 * @chinese 可选播报文件输出状态
 *
 * @discussion
 * [EN]: Provisional never promises a closed, complete or readable audio file.
 * [CN]: Provisional不承诺文件已关闭、完整或可作为音频读取。
 *
 * @note
 * [EN]: NotRequested when outputFileName was nil.
 * [CN]: outputFileName为nil时为NotRequested。
 */
@property (nonatomic, assign) TSAINativeSpeechOutputFileState outputFileState;
/**
 * @brief Task-owned attempted output location
 * @chinese 本任务独占的尝试输出位置
 *
 * @discussion
 * [EN]: May be provisional or absent on disk. Never an unvalidated path returned by a vendor callback.
 * [CN]: 可能仍待验证或尚未落盘；不会直接暴露厂商回调中的未校验路径。
 *
 * @note
 * [EN]: Kept in an isolated cache directory; no automatic deletion while writing is unproven. Reclaim after process restart or independently proven closure.
 * [CN]: 保留于隔离缓存目录；写入未确认结束时不自动删除。应在进程重启或独立确认关闭后回收。
 */
@property (nonatomic, copy, nullable) NSURL *outputFileURL;
/**
 * @brief Last observed file size, without inferring format or completeness
 * @chinese 最后观测的文件大小，不推断格式或完整性
 *
 * @discussion
 * [EN]: Nil when no regular task-owned file could be observed.
 * [CN]: 未能观察到本任务的普通文件时为nil。
 *
 * @note
 * [EN]: A byte count does not establish writer closure.
 * [CN]: 字节数不能证明写入已经关闭。
 */
@property (nonatomic, copy, nullable) NSNumber *observedOutputFileByteCount;
/**
 * @brief Whether a matching vendor file-completion callback was observed
 * @chinese 是否观察到路径匹配的厂商文件完成回调
 *
 * @discussion
 * [EN]: This observation alone does not establish file closure or a complete PCM format.
 * [CN]: 仅此观测不证明文件关闭或完整PCM格式。
 *
 * @note
 * [EN]: Snapshot taken before the one-shot terminal report.
 * [CN]: 在恰好一次的终态报告前取得的快照。
 */
@property (nonatomic, assign) BOOL fileCompletionObserved;
@end

NS_ASSUME_NONNULL_END
