//
//  TSAIBudsManager+Internal.h
//  TopStepAIKit
//
//  Created by Codex on 2026/8/11.
//

#import "TSAIBudsManager.h"

@class TSAIBudsRuntimeCoordinator;
@protocol TSAINetworkStatusProvider;

NS_ASSUME_NONNULL_BEGIN

/** @brief Private manager construction APIs @chinese Manager 私有构造接口 */
@interface TSAIBudsManager ()

/**
 * @brief Create a manager with an isolated runtime coordinator
 * @chinese 使用独立 Runtime 协调器创建管理器
 * @param runtimeCoordinator EN: Runtime coordinator. CN: Runtime 协调器。
 * @return EN: Manager instance. CN: 管理器实例。
 */
- (instancetype)initWithRuntimeCoordinator:(TSAIBudsRuntimeCoordinator *)runtimeCoordinator
    NS_DESIGNATED_INITIALIZER;

@end

/**
 * @brief Internal capability snapshots used by AIBuds adapters
 * @chinese AIBuds 适配器使用的内部能力快照
 */
@interface TSAIBudsManager (Internal)

/**
 * @brief Supply the Context network source
 * @chinese 注入 Context 共用的网络来源
 * @param networkStatusProvider EN: Network source. CN: 网络状态源。
 */
- (void)configureNetworkStatusProvider:(id<TSAINetworkStatusProvider>)networkStatusProvider;

/**
 * @brief Whether the current authentication callback reports an unregistered device
 * @chinese 仅当本次有效鉴权回调返回 MagicHelper DeviceNotRegistered 时通知设备
 * @return EN: Whether to notify the device. CN: 是否应通知设备。
 */
- (BOOL)shouldReportAuthenticationFailure;

/**
 * @brief Allow readiness reports after the Context starts accepting events.
 * @chinese Context 开始接单后允许报告设备就绪。
 * @param ready Whether event delivery is active. / 当前能否交付设备事件。
 */
- (void)setDeviceEventRoutingReady:(BOOL)ready;

/**
 * @brief Whether this service owns hardware readiness.
 * @chinese 当前厂商是否负责设备就绪报告。
 * @return YES for managed readiness. / 当前服务负责报告时返回 YES。
 */
- (BOOL)managesDeviceServiceReadiness;

/**
 * @brief Whether the process-wide AIBuds route matches this manager
 * @chinese 进程级 AIBuds 路由是否与当前管理器一致
 */
- (BOOL)isCurrentVendorRouteAvailable;

/**
 * @brief Fetch languages for the scenario using the service selected by this manager.
 * @chinese 使用当前管理器选定的服务查询指定业务场景支持的语言。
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
 * @brief Fetch chat voices from the service selected by this manager.
 * @chinese 查询当前管理器选定的服务提供的对话音色。
 *
 * @param language
 * EN: Language or locale code for chat output.
 * CN: 对话输出使用的语言码或语言区域标识。
 *
 * @param completion
 * EN: Called once with the voice list or a query error.
 * CN: 回调一次，返回音色列表或查询错误。
 */
- (void)fetchChatVoicesForLanguage:(NSString *)language completion:(TSAIVoiceCompletion)completion;

/** @brief Whether the active route supports streaming TTS @chinese 当前路由是否支持流式 TTS */
- (BOOL)isStreamingTTSSupported;

/** @brief Submit translation synthesis under the original authorization @chinese 按原鉴权提交译文合成
 * @param vendor Frozen vendor / 本轮冻结的厂商
 * @param operation Vendor submission / 厂商提交操作
 * @return Whether submitted / 是否已提交
 */
- (BOOL)submitTranslationSynthesisForVendor:(TSAIBudsVendorType)vendor operation:(dispatch_block_t)operation;

/** @brief Whether the AIBuds runtime is authenticated @chinese AIBuds 运行时是否已鉴权 */
- (BOOL)isAIBudsAuthorized;

/** @brief Whether the active AIBuds service exposes AI asking @chinese 当前 AIBuds 服务是否提供 AI 问答 */
- (BOOL)isAIQuestionAnswerSupported;

@end

/**
 * @brief Internal AIGC capability snapshots exposed by the AIBuds facade
 * @chinese AIBuds 统一门面对内提供的 AIGC 能力快照
 */
@interface TSAIBudsManager (AIGC)

/** @brief Whether the AIBuds AIGC runtime is initialized @chinese AIBuds AIGC 运行时是否已初始化 */
- (BOOL)isAIGCRuntimeInitialized;

/** @brief Whether the AIBuds unified facade exposes AIGC @chinese AIBuds 统一门面是否提供 AIGC */
- (BOOL)isAIGCSupported;

/** @brief AIBuds unified AIGC maximum image count @chinese AIBuds 统一 AIGC 最大图片数量 */
- (NSInteger)aigcMaximumImageCount;

@end

NS_ASSUME_NONNULL_END
