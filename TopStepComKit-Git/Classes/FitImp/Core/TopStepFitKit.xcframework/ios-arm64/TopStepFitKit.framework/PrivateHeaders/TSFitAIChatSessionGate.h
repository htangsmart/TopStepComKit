//
//  TSFitAIChatSessionGate.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/12.
//

#import <Foundation/Foundation.h>

#import "TSFitAIEventListener.h"

@class TSAudioDiagnosticWriter;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Gate for deduplicating AI-chat session events and trailing audio
 * @chinese AIChat 会话事件去重与尾包控制门禁
 *
 * @discussion
 * [EN]: Keeps the current session boundary and allows trailing audio during
 *       a short termination grace period.
 * [CN]: 维护当前会话边界，并在终止后的短暂宽限期内允许尾包音频继续投递。
 */
@interface TSFitAIChatSessionGate : NSObject

/**
 * @brief Diagnostic writer of the current session generation
 * @chinese 当前会话代次的诊断写入器
 *
 * @discussion
 * [EN]: Accepted only while a session is opening or open; otherwise the writer is
 *       finished as interrupted at once. The gate finishes it as complete when the
 *       trailing-audio window really closes, and as interrupted on any other close
 *       or generation change.
 * [CN]: 仅在会话正在打开或已打开时接受，否则立即按中断结束。尾包窗口实际关门时由门禁
 *       按完整收尾，其余关闭或换代均按中断收尾。
 */
@property (nonatomic, strong, nullable) TSAudioDiagnosticWriter *diagnosticWriter;

/**
 * @brief Process an AI-chat session event
 * @chinese 处理一个 AIChat 会话事件
 *
 * @param event
 * EN: Normalized Fit AI-chat session event
 * CN: 归一化后的 Fit AIChat 会话事件
 *
 * @param publishBlock
 * EN: Synchronous publisher with a binder for a device start, or the captured identifier for a terminal event.
 * CN: 同步发布事件。设备发起时提供绑定回调，结束时提供捕获的请求标识。
 */
- (void)processSessionEvent:(TSFitAIChatSessionEvent)event
               publishBlock:(nullable void (^)(TSFitAIChatRequestBinder _Nullable bindRequest,
                                                  NSString * _Nullable endedRequestIdentifier))publishBlock;

/**
 * @brief Begin an App-origin AI-chat session boundary
 * @chinese 开始一个 App 发起的 AIChat 会话边界
 *
 * @param sessionIdentifier
 * EN: Stable identifier of the App-origin request
 * CN: App 发起请求的稳定标识
 */
- (void)beginAppSessionWithIdentifier:(NSString *)sessionIdentifier;

/**
 * @brief Confirm an App-origin AI-chat session boundary
 * @chinese 确认一个 App 发起的 AIChat 会话边界已打开
 *
 * @param sessionIdentifier
 * EN: Stable identifier of the App-origin request
 * CN: App 发起请求的稳定标识
 */
- (void)confirmAppSessionWithIdentifier:(NSString *)sessionIdentifier;

/**
 * @brief Close the chat session matching the request identifier
 * @chinese 关闭请求标识匹配的对话会话
 *
 * @param sessionIdentifier
 * EN: Identifier of the App or device request
 * CN: App 或设备的请求标识
 */
- (void)closeSessionWithIdentifier:(NSString *)sessionIdentifier;

/**
 * @brief Decide whether current AI-chat audio can be published
 * @chinese 判断当前 AIChat 音频是否可以发布
 *
 * @param opusByteCount
 * EN: Number of Opus bytes in the callback
 * CN: 当前回调中的 Opus 字节数
 *
 * @param pcmByteCount
 * EN: Number of decoded PCM bytes in the callback
 * CN: 当前回调中的解码 PCM 字节数
 *
 * @return
 * EN: YES when the current session still accepts audio
 * CN: 当前会话仍接受音频时返回 YES
 */
- (BOOL)shouldPublishAudioWithOpusByteCount:(NSUInteger)opusByteCount
                               pcmByteCount:(NSUInteger)pcmByteCount;

/**
 * @brief Decide whether AI-chat audio can be published and capture the accepted Opus data
 * @chinese 判断 AIChat 音频能否发布，并采集被接受的 Opus 数据
 *
 * @param opusData
 * EN: Opus data of the callback
 * CN: 当前回调中的 Opus 数据
 *
 * @param pcmByteCount
 * EN: Number of decoded PCM bytes in the callback
 * CN: 当前回调中的解码 PCM 字节数
 *
 * @return
 * EN: YES when the current session still accepts audio
 * CN: 当前会话仍接受音频时返回 YES
 *
 * @discussion
 * [EN]: Takes the writer of the current generation in the same decision, so accepted
 *       audio is only ever captured into the session it belongs to.
 * [CN]: 在同一次判定中取得当前代次的写入器，被接受的音频只会采集到所属会话。
 */
- (BOOL)shouldPublishOpusData:(nullable NSData *)opusData pcmByteCount:(NSUInteger)pcmByteCount;

/**
 * @brief Close the current AI-chat session boundary
 * @chinese 关闭当前 AIChat 会话边界
 *
 * @discussion
 * [EN]: Stops accepting audio from the previous session while allowing a
 *       later initiation event to open a new session.
 * [CN]: 停止接收旧会话音频，同时允许后续启动事件打开新会话。
 */
- (void)close;

/**
 * @brief Reset the AI-chat session boundary
 * @chinese 重置 AIChat 会话边界
 */
- (void)reset;

@end

NS_ASSUME_NONNULL_END
