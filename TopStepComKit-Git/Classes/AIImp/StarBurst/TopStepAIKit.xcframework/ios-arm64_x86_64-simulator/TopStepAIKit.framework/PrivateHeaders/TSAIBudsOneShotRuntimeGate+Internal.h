//
//  TSAIBudsOneShotRuntimeGate+Internal.h
//  TopStepAIKit
//
//  Created by Codex on 2026/8/12.
//

#import <Foundation/Foundation.h>

@protocol AIBudsAIAudioRecordingServiceAPI;

NS_ASSUME_NONNULL_BEGIN

/** @brief Posted after a runtime lease is actually released @chinese 真实释放运行时租约后发布 */
FOUNDATION_EXPORT NSNotificationName const TSAIBudsOneShotRuntimeDidReleaseNotification;

/** @brief Process-wide AIBuds one-shot capability @chinese AIBuds 进程级一次性能力 */
typedef NS_ENUM(NSInteger, TSAIBudsOneShotCapability) {
    TSAIBudsOneShotCapabilityInterpretation = 0,
    TSAIBudsOneShotCapabilityRecognition,
    TSAIBudsOneShotCapabilityTranslation,
    TSAIBudsOneShotCapabilitySynthesis,
};

/**
 * @brief Process-wide ownership gate for AIBuds class-level APIs
 * @chinese AIBuds 类方法入口的进程级所有权门禁
 */
@interface TSAIBudsOneShotRuntimeGate : NSObject

/** @brief Query an owned capability @chinese 查询能力是否已被占用
 * @param capability EN: Capability. CN: 能力类型。
 * @return EN: Whether occupied. CN: 是否被占用。
 */
+ (BOOL)isCapabilityOccupied:(TSAIBudsOneShotCapability)capability;

/** @brief Acquire an idle capability @chinese 获取空闲能力所有权 */
+ (BOOL)acquireCapability:(TSAIBudsOneShotCapability)capability
                   taskId:(NSString *)taskId;

/** @brief Release only when taskId owns the capability @chinese 仅由所有者释放能力 */
+ (void)releaseCapability:(TSAIBudsOneShotCapability)capability
                   taskId:(NSString *)taskId;

/** @brief Check whether either resource required for recording transcription is occupied.
 *  @chinese 查询录音服务和识别能力是否有任一被占用，实际启动仍须原子申请。
 *  @param service EN: Vendor recording service. CN: 厂商录音服务。
 *  @return EN: Whether either resource is busy. CN: 任一资源是否忙碌。
 */
+ (BOOL)isRecordingRecognitionOccupiedForService:(id<AIBudsAIAudioRecordingServiceAPI>)service;

/** @brief Reserve both the recording service and speech recognition for an external PCM session.
 *  @chinese 对话、本地录音及恢复段同时占用录音服务和识别能力，沿用识别能力的释放方法。
 *  @param taskId EN: Attempt identifier. CN: 转写尝试标识。
 *  @param service EN: Vendor recording service. CN: 厂商录音服务。
 *  @return EN: Whether both resources were acquired. CN: 是否同时取得两项资源。
 */
+ (BOOL)acquireRecordingRecognitionForTaskId:(NSString *)taskId
                                    service:(id<AIBudsAIAudioRecordingServiceAPI>)service;

/** @brief Register an online recording before invoking the shared recording API.
 *  @chinese 在共享服务启动前登记在线录音，不占用独立文件识别资源。
 *  @param taskId EN: Recording identifier. CN: 录音标识。
 *  @param service EN: Vendor recording service. CN: 厂商录音服务。
 *  @return EN: Whether the recording service is available. CN: 是否取得录音服务。
 */
+ (BOOL)registerOnlineRecordingForTaskId:(NSString *)taskId
                                service:(id<AIBudsAIAudioRecordingServiceAPI>)service;

/** @brief Accept exactly one startup result for the registered recording.
 *  @chinese 每个在线录音只受理首次启动结果，防止成功后的迟到失败提前释放服务。
 *  @param taskId EN: Recording identifier. CN: 录音标识。
 *  @return EN: Whether the startup result was accepted. CN: 是否为本次首次启动结果。
 */
+ (BOOL)acceptOnlineRecordingStartupResultForTaskId:(NSString *)taskId;

/** @brief Run a command for the current online recording owner only.
 *  @chinese 仅当前在线录音可调用厂商接口，调用返回前保留占用。
 *  @param taskId EN: Recording identifier. CN: 录音标识。
 *  @param command EN: Synchronous call with the reserved service. CN: 使用已登记服务的同步厂商调用。
 */
+ (void)performOnlineRecordingCommandForTaskId:(NSString *)taskId
                                      command:(void (^)(id<AIBudsAIAudioRecordingServiceAPI> service))command;

/** @brief Remove an online recording after a real terminal callback.
 *  @chinese 仅由真实终态回调撤销在线录音登记。
 *  @param taskId EN: Recording identifier. CN: 录音标识。
 */
+ (void)unregisterOnlineRecordingForTaskId:(NSString *)taskId;

/** @brief Reserve StarBurst chat before recognition.
 *  @chinese 转写前预约火山对话服务。普通任务之间沿用原有仲裁。
 *  @param owner EN: Provider or device request. CN: 对话提供者或设备请求。
 *  @param exclusive EN: Manual voice turn. CN: 是否为手动语音轮。
 *  @return EN: Registration succeeded. CN: 是否登记成功。
 */
+ (BOOL)registerChatOwner:(id)owner exclusive:(BOOL)exclusive;

/** @brief Atomically acquire exclusive chat ownership and reserve the transport's speaker query.
 *  @chinese 同时取得对话独占权和该连接的扬声器查询权。申请失败时保留原有状态。
 *  @param owner EN: Chat owner. CN: 对话持有者。
 *  @param transport EN: Vendor transport instance. CN: 厂商连接实例。
 *  @return EN: Query token, or nil if busy. CN: 查询标识，资源被占用时返回 nil。
 */
+ (nullable id)beginChatProbeForOwner:(id)owner transport:(id)transport;

/** @brief Release only the matching speaker query when its vendor reply arrives.
 *  @chinese 仅在厂商真实回调后释放对应的查询。调用方单独管理对话独占权。
 *  @param probe EN: Original query token. CN: 原查询标识。
 *  @param transport EN: Original vendor transport. CN: 发起查询的厂商连接实例。
 */
+ (void)finishChatProbe:(id)probe transport:(id)transport;

/** @brief Restore shared mode after the exclusive session has physically ended.
 *  @chinese 独占会话实际结束后恢复普通对话仲裁。
 *  @param owner EN: Exact owner. CN: 原持有者。
 */
+ (void)downgradeChatOwner:(id)owner;

/** @brief Remove a released owner's reservation.
 *  @chinese 仅在实际释放后撤销本持有者的预约。
 *  @param owner EN: Exact owner. CN: 原持有者。
 */
+ (void)unregisterChatOwner:(id)owner;

@end

NS_ASSUME_NONNULL_END
