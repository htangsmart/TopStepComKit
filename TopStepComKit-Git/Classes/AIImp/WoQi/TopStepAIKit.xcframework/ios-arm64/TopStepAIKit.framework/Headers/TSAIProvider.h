//
//  TSAIProvider.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>
#import <CoreLocation/CoreLocation.h>

#import "TSAIContextDefines.h"
#import "TSAIContractDefines.h"
#import "TSAIFeatureInterface.h"

@protocol TSAIAssistantProvider, TSAITextSummaryProvider;
@protocol TSAIAudioRecordProvider;
@protocol TSAIDeviceBridge;
@protocol TSAIInterpreterProvider;
@protocol TSAIImageGenerationProvider;
@protocol TSAIQuestionAnswerProvider;
@protocol TSAISpeechProvider;
@protocol TSAISystemAudioDriver;
@protocol TSAITranslateProvider;
@protocol TSAINetworkStatusProvider;
@protocol TSAIVoiceTranslationProvider;
@protocol TSAIHistoryProvider;
@protocol TSAIMeetingMinutesProvider;
@protocol TSAICloudHistoryProvider;
@protocol TSAIMeetingCreationProvider;
@protocol TSAINativeSpeechPlaybackProvider;
@protocol TSAIMultimodalProvider;

NS_ASSUME_NONNULL_BEGIN

typedef void (^TSAIProviderAuthorizationStateDidChangeHandler)(TSAIAuthorizationState state);

/**
 * @brief Root protocol for an AI provider implementation
 * @chinese AI Provider 实现的根协议
 */
@protocol TSAIProvider <TSAIFeatureInterface>

/**
 * @brief Stable identifier of this provider product
 * @chinese 当前 Provider 产品的稳定标识
 */
@property (nonatomic, copy, readonly) NSString *providerIdentifier;

/**
 * @brief Current authorization state maintained by the provider
 * @chinese Provider 当前维护的鉴权状态
 */
@property (atomic, assign, readonly) TSAIAuthorizationState authorizationState;

/**
 * @brief Callback invoked when provider authorization state changes
 * @chinese Provider 鉴权状态变化时调用的回调
 */
@property (atomic, copy, nullable) TSAIProviderAuthorizationStateDidChangeHandler authorizationStateDidChangeHandler;

/**
 * @brief Initialize the provider for one Context
 * @chinese 为一个 Context 初始化 Provider
 *
 * @param configuration
 * EN: Provider-specific configuration, or nil when not required
 * CN: Provider 专属配置，不需要时为 nil
 *
 * @param deviceBridge
 * EN: Device bridge bound to the same Context
 * CN: 绑定到同一 Context 的设备桥接器
 *
 * @param completion
 * EN: Completion called when initialization finishes
 * CN: 初始化完成时调用的回调
 */
- (void)initializeWithConfiguration:(nullable id)configuration
                       deviceBridge:(id<TSAIDeviceBridge>)deviceBridge
                         completion:(TSAICompletionBlock)completion;

/**
 * @brief Shut down this provider and release Context-owned resources
 * @chinese 关闭当前 Provider 并释放 Context 持有的资源
 *
 * @param completion
 * EN: Completion called after shutdown, or nil when no notification is needed
 * CN: 关闭完成后的回调，不需要通知时为 nil
 */
- (void)shutdownWithCompletion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Handle a device connection
 * @chinese 处理设备连接事件
 *
 * @param deviceIdentifier
 * EN: Current device identifier, or nil when unavailable
 * CN: 当前设备标识，不可用时为 nil
 */
- (void)handleDeviceConnectedWithIdentifier:(nullable NSString *)deviceIdentifier;

/**
 * @brief Handle a device disconnection
 * @chinese 处理设备断开事件
 */
- (void)handleDeviceDisconnected;

/**
 * @brief Handle raw authentication data received from the device
 * @chinese 处理设备上报的原始鉴权数据
 *
 * @param data
 * EN: Raw authentication data
 * CN: 原始鉴权数据
 */
- (void)handleAuthenticationDataReceivedFromDevice:(NSData *)data;

/**
 * @brief Return the assistant capability provider
 * @chinese 返回 AI 助手能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAIAssistantProvider>)assistantProvider;

/**
 * @brief Return the translation capability provider
 * @chinese 返回 AI 翻译能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAITranslateProvider>)translateProvider;

/**
 * @brief Return the speech capability provider
 * @chinese 返回 AI 语音能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAISpeechProvider>)speechProvider;

/**
 * @brief Return the interpretation capability provider
 * @chinese 返回 AI 同传能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAIInterpreterProvider>)interpreterProvider;

/**
 * @brief Return the audio recording capability provider
 * @chinese 返回 AI 录音能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAIAudioRecordProvider>)audioRecordProvider;

@optional
/**
 * @brief Whether language queries require a connected, authenticated device.
 * @chinese 查询语言列表是否需要设备已连接并完成鉴权。
 * @return YES if the query depends on device authorization. / 需要设备鉴权时返回 YES。
 */
- (BOOL)requiresDeviceAuthorizationForLanguageQueries;

/**
 * @brief Fetch languages for the specified scenario from the active service.
 * @chinese 查询当前服务在指定业务场景下支持的语言。
 *
 * @param scenario
 * EN: Business scenario to query.
 * CN: 要查询的业务场景。
 *
 * @param completion
 * EN: Called once with the language list or a query error.
 * CN: 回调一次，返回语言列表或查询错误。
 */
- (void)fetchSupportedLanguagesForScenario:(TSAILanguageScenario)scenario
                               completion:(TSAILanguageCompletion)completion;

/**
 * @brief Fetch voices for the specified scenario and output language from the active service.
 * @chinese 查询当前服务在指定业务场景和输出语言下支持的音色。
 *
 * @param scenario
 * EN: Business scenario to query.
 * CN: 要查询的业务场景。
 *
 * @param language
 * EN: Output language code, such as zh-CN. For translation, use the target language.
 * CN: 输出语言码，例如 zh-CN。翻译场景传入目标语言码。
 *
 * @param completion
 * EN: Called once with the voice list or an error. Return TSAIErrorCodeNotSupported if no list is available.
 * CN: 回调一次，返回音色列表或查询错误。服务不提供音色列表时返回 TSAIErrorCodeNotSupported。
 */
- (void)fetchSupportedVoicesForScenario:(TSAILanguageScenario)scenario
                               language:(NSString *)language
                             completion:(TSAIVoiceCompletion)completion;

/**
 * @brief Controls when this provider may announce readiness to the device.
 * @chinese 控制 Provider 可以向设备上报就绪的时机。
 * @param ready YES after the owning Context can receive an immediate wake event.
 *              Context 已发布并可处理设备立即发来的唤醒时传 YES，初始化和停用阶段传 NO。
 */
- (void)setDeviceEventRoutingReady:(BOOL)ready;

/**
 * @brief Whether the active service sends the hardware readiness handshake.
 * @chinese 当前服务是否自行发送硬件就绪握手。
 * @return YES when the Provider owns the readiness report. / 由 Provider 负责时返回 YES。
 */
- (BOOL)managesDeviceServiceReadiness;

/** @brief Return the standalone summary implementation @chinese 返回独立摘要实现
 * @return Summary provider for this Context. 当前 Context 的摘要实现。
 */
- (nullable id<TSAITextSummaryProvider>)textSummaryProvider;

/**
 * @brief Return the phone translation capability
 * @chinese 返回手机双向翻译能力
 * @return
 * EN: A stable Provider, or nil when this product does not implement it.
 * CN: 稳定的 Provider；产品未实现时为 nil。
 */
- (nullable id<TSAIVoiceTranslationProvider>)voiceTranslationProvider;
/**
 * @brief Return the history capability
 * @chinese 返回历史记录能力
 * @return
 * EN: A stable Provider, or nil when unavailable.
 * CN: 稳定的 Provider；不可用时为 nil。
 */
- (nullable id<TSAIHistoryProvider>)historyProvider;
/**
 * @brief Return the meeting audio processing capability
 * @chinese 返回会议音频处理能力
 * @return
 * EN: A stable Provider, or nil when unavailable.
 * CN: 稳定的 Provider；不可用时为 nil。
 */
- (nullable id<TSAIMeetingMinutesProvider>)meetingMinutesProvider;

/**
 * @brief Return cloud history without changing local history semantics
 * @chinese 返回云历史，不改变本地历史语义
 * @return
 * EN: Stable installed cloud history provider, or nil.
 * CN: 稳定的已安装云历史Provider，或nil。
 */
- (nullable id<TSAICloudHistoryProvider>)cloudHistoryProvider;

/**
 * @brief Return meeting creation without claiming completed minutes
 * @chinese 返回会议创建，不声称纪要已经完成
 * @return
 * EN: Stable installed creation provider, or nil.
 * CN: 稳定的已安装创建Provider，或nil。
 */
- (nullable id<TSAIMeetingCreationProvider>)meetingCreationProvider;

/**
 * @brief Return native speech playback without synthesized-audio output
 * @chinese 返回不提供纯合成音频输出的原生播报
 * @return
 * EN: Stable installed playback provider, or nil.
 * CN: 稳定的已安装播报Provider，或nil。
 */
- (nullable id<TSAINativeSpeechPlaybackProvider>)nativeSpeechPlaybackProvider;

/**
 * @brief Return multimodal message understanding
 * @chinese 返回多模态消息理解
 * @return
 * EN: Stable installed multimodal provider, or nil.
 * CN: 稳定的已安装多模态Provider，或nil。
 */
- (nullable id<TSAIMultimodalProvider>)multimodalProvider;

/**
 * @brief Supply the Context network source before initialization
 * @chinese 初始化前注入 Context 共用的网络状态源
 * @param networkStatusProvider EN: Network source. CN: 网络状态源。
 */
- (void)configureNetworkStatusProvider:(id<TSAINetworkStatusProvider>)networkStatusProvider;

/**
 * @brief Whether the current authentication failure should be reported to the device
 * @chinese 当前鉴权失败是否需要通知设备，由 Provider 区分鉴权失败与生命周期取消
 * @return EN: YES to report the failure to the device. CN: 应通知设备时返回 YES。
 */
- (BOOL)shouldReportAuthenticationFailure;

/**
 * @brief Return the provider system-audio driver
 * @chinese 返回 Provider 的系统音频驱动
 * @return EN: Internal system-audio driver, or nil if unavailable. CN: 内部系统音频驱动；不可用时为 nil。
 */
- (nullable id<TSAISystemAudioDriver>)systemAudioDriver;

/**
 * @brief Return the question-answer capability provider
 * @chinese 返回 AI 问答能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAIQuestionAnswerProvider>)questionAnswerProvider;

/**
 * @brief Return the image generation capability provider
 * @chinese 返回图片生成能力 Provider
 * @return EN: Capability provider, or nil if unavailable. CN: 能力 Provider；不可用时为 nil。
 */
- (nullable id<TSAIImageGenerationProvider>)imageGenerationProvider;

/**
 * @brief Update the user's current location for location-dependent AI features
 * @chinese 更新用户当前位置，供依赖位置的 AI 功能使用
 *
 * @discussion
 * [EN]: Called by the Context whenever the App supplies a location (and once
 *       more right after the Provider is bound, if a location is cached).
 *       Providers store it in their vendor SDK context. nil clears it.
 * [CN]: App 提供位置时由 Context 调用（Provider 绑定后若有缓存位置会再调用一次）。
 *       Provider 将其写入厂商 SDK 上下文；传 nil 清除。
 *
 * @param location EN: Current location, nil clears it. CN: 当前位置，nil 表示清除。
 */
- (void)updateCurrentLocation:(nullable CLLocation *)location;

@end

NS_ASSUME_NONNULL_END
