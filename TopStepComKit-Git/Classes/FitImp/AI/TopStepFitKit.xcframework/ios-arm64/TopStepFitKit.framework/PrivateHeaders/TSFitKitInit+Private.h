//
//  TSFitKitInit+Private.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/12.
//

#import "TSFitKitInit.h"

#import <TopStepToolKit/TSAudioDiagnosticWriter.h>

@class TSFitAIChatSessionGate;
@class TSFitAIQuestionAnswerAudioNormalizer;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Confirmed meaning of one device voice callback
 * @chinese 单次设备语音回调的已确认语义
 *
 * @discussion
 * [EN]: Describes what the callback carries. It is never written to a file;
 *       the writer decides the stored block type.
 * [CN]: 只描述回调携带的内容，不写入文件，落盘的块类型由写入器决定。
 */
typedef NS_ENUM(NSUInteger, TSFitAudioDiagnosticInputType) {
    /// 一次增量回调
    TSFitAudioDiagnosticInputTypeDelta,
    /// 只含末段的最后一次增量回调
    TSFitAudioDiagnosticInputTypeFinalDelta,
    /// 整段全量回调
    TSFitAudioDiagnosticInputTypeFull
};

/// 没有翻译采音段时 translationDiagnosticScene 的取值
static const TSAudioDiagnosticScene TSFitAudioDiagnosticSceneNone = (TSAudioDiagnosticScene)0;

/**
 * @brief Internal access shared by TSFitKitInit categories
 * @chinese TSFitKitInit 各类别共享的内部访问接口
 */
@interface TSFitKitInit (Private)

/**
 * @brief Current AI-chat session gate
 * @chinese 当前 AIChat 会话门禁
 *
 * @return
 * EN: The current session gate.
 * CN: 当前会话门禁。
 */
- (TSFitAIChatSessionGate *)aiChatSessionGate;

/**
 * @brief Current question-answer audio normalizer
 * @chinese 当前 AI 问答音频归一化器
 *
 * @return
 * EN: The current audio normalizer.
 * CN: 当前音频归一化器。
 */
- (TSFitAIQuestionAnswerAudioNormalizer *)questionAnswerAudioNormalizer;

/**
 * @brief Dispatch one callback to the Core delegate route
 * @chinese 向 Core delegate 链路分发一次回调
 *
 * @param params
 * EN: Callback routing parameters.
 * CN: 回调路由参数。
 */
- (void)performDelegateSelectorWithParams:(NSDictionary *)params;

/**
 * @brief Short lock guarding every diagnostic binding below
 * @chinese 保护下列诊断绑定的短锁
 *
 * @return
 * EN: The binding lock.
 * CN: 绑定锁。
 */
- (NSLock *)diagnosticLock;

/**
 * @brief Writers of the captures currently open, keyed by scene
 * @chinese 各场景当前采音段的写入器，以场景为键
 *
 * @return
 * EN: The scene-to-writer map; access only inside the lock.
 * CN: 场景到写入器的映射，只能在锁内访问。
 */
- (NSMutableDictionary<NSNumber *, TSAudioDiagnosticWriter *> *)diagnosticWriters;

/**
 * @brief Scenes whose capture has been opened, including skipped ones
 * @chinese 已开场的场景，包含被跳过未采集的段
 *
 * @return
 * EN: The opened scenes; access only inside the lock.
 * CN: 已开场的场景集合，只能在锁内访问。
 */
- (NSMutableSet<NSNumber *> *)openedDiagnosticScenes;

/**
 * @brief Confirmed packet enumerators of the writers using the Ogg Opus format
 * @chinese 采用 Ogg Opus 格式的写入器所对应的已确认分帧遍历器
 *
 * @return
 * EN: The writer-to-enumerator map; access only inside the lock.
 * CN: 写入器到遍历器的映射，只能在锁内访问。
 */
- (NSMapTable<TSAudioDiagnosticWriter *, TSAudioDiagnosticPacketEnumerator> *)diagnosticPacketEnumerators;

/**
 * @brief Translation scene bound by the current request
 * @chinese 当前翻译请求绑定的场景
 *
 * @return
 * EN: The bound scene, or TSFitAudioDiagnosticSceneNone when no translation capture is open
 * CN: 已绑定的场景，没有翻译采音段时为 TSFitAudioDiagnosticSceneNone
 */
- (TSAudioDiagnosticScene)translationDiagnosticScene;

/**
 * @brief Bind or clear the translation scene of the current request
 * @chinese 绑定或清除当前翻译请求的场景
 *
 * @param translationDiagnosticScene
 * EN: The scene to bind, or TSFitAudioDiagnosticSceneNone to clear
 * CN: 要绑定的场景，传 TSFitAudioDiagnosticSceneNone 清除
 */
- (void)setTranslationDiagnosticScene:(TSAudioDiagnosticScene)translationDiagnosticScene;

/**
 * @brief Callback source locked by the current question-answer capture
 * @chinese 当前问答采音段锁定的回调来源
 *
 * @return
 * EN: The locked source, or nil before the first Opus data.
 * CN: 已锁定的来源，首份 Opus 到达前为 nil。
 */
- (nullable NSString *)questionDiagnosticSource;

/**
 * @brief Lock or clear the callback source of the question-answer capture
 * @chinese 锁定或清除问答采音段的回调来源
 *
 * @param questionDiagnosticSource
 * EN: The source to lock, or nil to clear.
 * CN: 要锁定的来源，传 nil 清除。
 */
- (void)setQuestionDiagnosticSource:(nullable NSString *)questionDiagnosticSource;

@end

/**
 * @brief Binding between device voice callbacks and audio diagnostic writers
 * @chinese 设备语音回调与音频诊断写入器之间的绑定
 *
 * @discussion
 * [EN]: Non-chat scenes keep one writer per capture here. The AI-chat writer is
 *       only created here and then owned by the session gate.
 * [CN]: 非聊天场景的每段采音在此持有一个写入器。聊天写入器仅在此创建，之后由会话门禁持有。
 */
@interface TSFitKitInit (AudioDiagnostics)

/**
 * @brief Open the capture of a scene at its opening event
 * @chinese 在开场事件上打开一个场景的采音段
 *
 * @param scene
 * EN: Scene of the capture.
 * CN: 采音段所属场景。
 *
 * @param audioSource
 * EN: Audio source announced by the opening event.
 * CN: 开场事件声明的音源。
 *
 * @return
 * EN: The writer of the new capture; nil when the capture is skipped or the scene is already open
 * CN: 新采音段的写入器；本段被跳过或该场景已开场时返回 nil
 */
- (nullable TSAudioDiagnosticWriter *)beginDiagnosticsForScene:(TSAudioDiagnosticScene)scene
                                                   audioSource:(FitCloudAIAudioSource)audioSource;

/**
 * @brief Writer of the capture currently open for a scene
 * @chinese 一个场景当前采音段的写入器
 *
 * @param scene
 * EN: Scene to look up.
 * CN: 要查询的场景。
 *
 * @return
 * EN: The current writer, or nil when nothing is being captured.
 * CN: 当前写入器，没有在采集时返回 nil。
 */
- (nullable TSAudioDiagnosticWriter *)diagnosticWriterForScene:(TSAudioDiagnosticScene)scene;

/**
 * @brief Writer of the question-answer capture when the source is allowed to submit
 * @chinese 该来源可以提交时返回问答采音段的写入器
 *
 * @param source
 * EN: Callback source delivering non-empty Opus data.
 * CN: 交付非空 Opus 的回调来源。
 *
 * @return
 * EN: The current writer when the source is, or just became, the locked one; otherwise nil
 * CN: 该来源已是或刚成为锁定来源时返回当前写入器，否则返回 nil
 */
- (nullable TSAudioDiagnosticWriter *)questionDiagnosticWriterForSource:(NSString *)source;

/**
 * @brief Finish a capture
 * @chinese 结束一段采音
 *
 * @param scene
 * EN: Scene of the capture.
 * CN: 采音段所属场景。
 *
 * @param writer
 * EN: Finish only this writer and close the scene if it is still current. Pass nil to close the current capture.
 * CN: 只结束指定写入器，仅当它仍是当前写入器时关闭场景。传 nil 结束该场景当前的采音段。
 *
 * @param completeInput
 * EN: YES when the capture ended normally.
 * CN: 采音正常结束时传 YES。
 */
- (void)finishDiagnosticsForScene:(TSAudioDiagnosticScene)scene
                           writer:(nullable TSAudioDiagnosticWriter *)writer
                    completeInput:(BOOL)completeInput;

/**
 * @brief Submit the final callback of a scene and close its capture
 * @chinese 提交一个场景的终包并关闭其采音段
 *
 * @param data
 * EN: Opus data of the final callback.
 * CN: 终包回调中的 Opus 数据。
 *
 * @param scene
 * EN: Scene of the capture.
 * CN: 采音段所属场景。
 */
- (void)captureFinalVoiceData:(nullable NSData *)data forScene:(TSAudioDiagnosticScene)scene;

/**
 * @brief Interrupt every capture held here
 * @chinese 中断此处持有的全部采音段
 */
- (void)resetAudioDiagnostics;

/**
 * @brief Submit one confirmed voice callback to a writer
 * @chinese 向写入器提交一次语义已确认的语音回调
 *
 * @param data
 * EN: Opus data of the callback; empty data is ignored.
 * CN: 回调中的 Opus 数据，空数据会被忽略。
 *
 * @param writer
 * EN: Writer captured for this callback; nil is ignored.
 * CN: 为本次回调捕获的写入器，nil 会被忽略。
 *
 * @param inputType
 * EN: Confirmed meaning of the callback.
 * CN: 回调的已确认语义。
 */
- (void)captureVoiceData:(nullable NSData *)data
               forWriter:(nullable TSAudioDiagnosticWriter *)writer
               inputType:(TSFitAudioDiagnosticInputType)inputType;

/**
 * @brief Packet enumerator of a scene whose Opus framing has been confirmed
 * @chinese 分帧已确认的场景所使用的包遍历器
 *
 * @param scene
 * EN: Scene to look up.
 * CN: 要查询的场景。
 *
 * @return
 * EN: The enumerator, or nil while the framing is unconfirmed.
 * CN: 遍历器，分帧未确认时返回 nil。
 */
- (nullable TSAudioDiagnosticPacketEnumerator)confirmedPacketEnumeratorForScene:(TSAudioDiagnosticScene)scene;

/**
 * @brief Resolve the confirmed meaning of the final callback of a scene
 * @chinese 取得一个场景终包的已确认语义
 *
 * @param inputType
 * EN: Receives the meaning when it is confirmed.
 * CN: 语义已确认时写入该值。
 *
 * @param scene
 * EN: Scene to look up.
 * CN: 要查询的场景。
 *
 * @return
 * EN: NO when the meaning of the final callback is unknown.
 * CN: 终包语义未知时返回 NO。
 */
- (BOOL)resolveFinalInputType:(TSFitAudioDiagnosticInputType *)inputType
                     forScene:(TSAudioDiagnosticScene)scene;

@end

NS_ASSUME_NONNULL_END
