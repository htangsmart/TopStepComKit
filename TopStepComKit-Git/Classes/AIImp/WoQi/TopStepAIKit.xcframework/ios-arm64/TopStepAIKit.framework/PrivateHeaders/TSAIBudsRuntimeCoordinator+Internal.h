//
//  TSAIBudsRuntimeCoordinator+Internal.h
//  TopStepAIKit
//
//  Created by Codex on 2026/8/14.
//

#import <Foundation/Foundation.h>
#import <CoreLocation/CoreLocation.h>

@import AIBudsAIFoundation;

#import "TSAIBudsConfiguration.h"
#import "TSAIContextDefines.h"
#import "TSAIContractDefines.h"

@class AIBudsAIDeviceInfoModel;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Posted on the main queue after a physical authentication request ends
 * @chinese 物理鉴权请求结束后在主队列发送，object 为对应 RuntimeCoordinator
 */
FOUNDATION_EXTERN NSNotificationName const TSAIBudsRuntimeAuthenticationDidFinishNotification;
/** @brief Finished request token @chinese 已结束请求的标识 */
FOUNDATION_EXTERN NSString * const TSAIBudsRuntimeAuthenticationRequestTokenKey;
/** @brief Whether the logical result was invalidated @chinese 逻辑结果是否已作废 */
FOUNDATION_EXTERN NSString * const TSAIBudsRuntimeAuthenticationWasInvalidatedKey;

/**
 * @brief Convert a TopStep vendor to an AIBuds AI service vendor
 * @chinese 将 TopStep 厂商转换为 AIBuds AI 服务厂商
 *
 * @param vendor EN: Target vendor. CN: 目标厂商。
 * @return EN: Matching service vendor, or None for an invalid vendor.
 *         CN: 对应的服务厂商，厂商无效时返回 None。
 */
FOUNDATION_EXTERN AIBudsAIServiceVendor TSAIBudsAIServiceVendorFromVendor(TSAIBudsVendorType vendor);

/**
 * @brief Process-wide AIBuds runtime state
 * @chinese 进程级 AIBuds Runtime 状态
 */
typedef NS_ENUM(NSInteger, TSAIBudsRuntimeState) {
    /// Runtime has not been initialized (Runtime 尚未初始化)
    TSAIBudsRuntimeStateUninitialized = 0,
    /// Runtime initialization is in progress (Runtime 正在初始化)
    TSAIBudsRuntimeStateInitializing,
    /// Runtime has been initialized (Runtime 已初始化)
    TSAIBudsRuntimeStateInitialized,
};

/**
 * @brief Authentication mode exposed by the AIBuds runtime driver
 * @chinese AIBuds Runtime Driver 暴露的鉴权模式
 */
typedef NS_ENUM(NSInteger, TSAIBudsRuntimeAuthenticationMode) {
    /// Unknown authentication mode (未知鉴权模式)
    TSAIBudsRuntimeAuthenticationModeUnknown = -1,
    /// Authentication is not required (无需鉴权)
    TSAIBudsRuntimeAuthenticationModeNone = 0,
    /// Authentication is initiated by the device (设备发起鉴权)
    TSAIBudsRuntimeAuthenticationModeDeviceInitiated,
    /// Authentication is initiated by the App (App 发起鉴权)
    TSAIBudsRuntimeAuthenticationModeAppInitiated,
};

/**
 * @brief Driver boundary for process-wide AIBuds SDK operations
 * @chinese 进程级 AIBuds SDK 操作的 Driver 边界
 *
 * @discussion
 * [EN]: Production code uses the system driver. Tests inject an isolated fake
 *       driver without mutating the process-wide production singleton.
 * [CN]: 生产环境使用系统 Driver。测试通过独立实例注入 Fake Driver，
 *       不修改进程级生产单例。
 */
@protocol TSAIBudsRuntimeDriver <NSObject>

/**
 * @brief Return all linked built-in vendors
 * @chinese 返回全部已链接的内置厂商
 *
 * @return EN: Linked vendor mask. CN: 已链接厂商掩码。
 */
- (TSAIBudsVendorType)linkedVendorMask;

/**
 * @brief Initialize AIBudsAISDK with the selected linked vendors
 * @chinese 使用选中的已链接厂商初始化 AIBudsAISDK
 *
 * @param vendorMask EN: Vendor mask to register. CN: 需要注册的厂商掩码。
 * @return EN: YES when initialization succeeds. CN: 初始化成功返回 YES。
 */
- (BOOL)initializeRuntimeWithVendorMask:(TSAIBudsVendorType)vendorMask;

/**
 * @brief Select the process-wide AI service vendor
 * @chinese 选择进程级 AI 服务厂商
 *
 * @param vendor EN: Exactly one vendor. CN: 唯一目标厂商。
 */
- (void)setServiceVendor:(TSAIBudsVendorType)vendor;

/**
 * @brief Return the process-wide AI service vendor
 * @chinese 返回进程级 AI 服务厂商
 *
 * @return EN: Current vendor. CN: 当前厂商。
 */
- (TSAIBudsVendorType)serviceVendor;

/**
 * @brief Store device information in the process-wide SDK context
 * @chinese 在进程级 SDK Context 中保存设备信息
 *
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 */
- (void)setDeviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo;

/**
 * @brief Return the authentication mode for a vendor
 * @chinese 返回指定厂商的鉴权模式
 *
 * @param vendor EN: Target vendor. CN: 目标厂商。
 * @return EN: Authentication mode. CN: 鉴权模式。
 */
- (TSAIBudsRuntimeAuthenticationMode)authenticationModeForVendor:(TSAIBudsVendorType)vendor;

/**
 * @brief Return the vendor SDK authentication snapshot
 * @chinese 返回厂商 SDK 的鉴权快照
 *
 * @param vendor EN: Target vendor. CN: 目标厂商。
 * @return EN: Vendor-reported authentication state. CN: 厂商上报的鉴权状态。
 */
- (BOOL)isAuthenticatedForVendor:(TSAIBudsVendorType)vendor;

/**
 * @brief Start App-initiated device authentication
 * @chinese 发起 App 侧设备鉴权
 *
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 * @param vendor EN: Target vendor. CN: 目标厂商。
 * @param completion EN: Vendor authentication completion. CN: 厂商鉴权完成回调。
 */
- (void)authenticateDevice:(AIBudsAIDeviceInfoModel *)deviceInfo
                 forVendor:(TSAIBudsVendorType)vendor
                completion:(nullable TSAICompletionBlock)completion;

@optional

/**
 * @brief Query the AIBuds SDK for the original language list.
 * @chinese 向 AIBuds SDK 查询原始语言列表。
 *
 * @param vendor
 * EN: Active AIBuds service.
 * CN: 当前启用的 AIBuds 服务。
 *
 * @param scenario
 * EN: Language scenario defined by the AIBuds SDK.
 * CN: AIBuds SDK 定义的语言查询场景。
 *
 * @param completion
 * EN: Receives the original AIBuds language objects or a query error.
 * CN: 返回 AIBuds 原始语言对象列表或查询错误。
 */
- (void)fetchSupportedLanguagesForVendor:(AIBudsAIServiceVendor)vendor
                               scenario:(AIBudsAIServiceLanguageScenario)scenario
                             completion:(void (^)(NSArray<AIBudsAIServiceLanguage *> * _Nullable languages,
                                                  NSError * _Nullable error))completion;

/**
 * @brief Read StarBurst speaker records or MltCloud multimodal language entries.
 * @chinese 读取星芒的音色记录或骆云的多模态语言条目。
 *
 * @param vendor
 * EN: Service selected by the current manager.
 * CN: 当前管理器选用的服务。
 *
 * @param completion
 * EN: Receives the records as dictionaries or a query error.
 * CN: 返回由记录字典组成的数组或查询错误。
 */
- (void)fetchChatVoiceRowsForVendor:(TSAIBudsVendorType)vendor
                        completion:(void (^)(NSArray<NSDictionary *> * _Nullable rows, NSError * _Nullable error))completion;

/**
 * @brief Store the user's current location in the process-wide SDK context
 * @chinese 在进程级 SDK Context 中保存用户当前位置
 *
 * @param location EN: Current location, nil clears it. CN: 当前位置，nil 表示清除。
 */
- (void)setCurrentLocation:(nullable CLLocation *)location;

@end

/**
 * @brief Process-wide AIBuds runtime coordinator
 * @chinese 进程级 AIBuds Runtime 协调器
 *
 * @discussion
 * [EN]: Initializes AIBudsAISDK once after success, registers every linked
 *       built-in vendor, and serializes global vendor-dependent operations.
 * [CN]: AIBudsAISDK 成功后仅初始化一次，注册全部已链接内置厂商，
 *       并串行化依赖全局厂商路由的操作。
 */
@interface TSAIBudsRuntimeCoordinator : NSObject

/**
 * @brief Current runtime state
 * @chinese 当前 Runtime 状态
 */
@property (nonatomic, assign, readonly) TSAIBudsRuntimeState runtimeState;

/**
 * @brief Vendors registered during successful initialization
 * @chinese 成功初始化时注册的厂商集合
 */
@property (nonatomic, assign, readonly) TSAIBudsVendorType registeredVendorMask;

/**
 * @brief Vendor currently selected by the underlying SDK
 * @chinese 底层 SDK 当前选中的厂商
 */
@property (nonatomic, assign, readonly) TSAIBudsVendorType currentVendor;

/**
 * @brief Return the production process-wide coordinator
 * @chinese 返回生产环境进程级协调器
 *
 * @return EN: Shared coordinator. CN: 共享协调器。
 */
+ (instancetype)sharedInstance;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/**
 * @brief Create an isolated coordinator with an injected driver
 * @chinese 使用注入 Driver 创建独立协调器
 *
 * @param driver EN: Runtime driver. CN: Runtime Driver。
 * @return EN: Isolated coordinator instance. CN: 独立协调器实例。
 */
- (instancetype)initWithDriver:(id<TSAIBudsRuntimeDriver>)driver NS_DESIGNATED_INITIALIZER;

/**
 * @brief Update the user's current location for location-dependent AI features
 * @chinese 更新用户当前位置，供依赖位置的 AI 功能使用
 *
 * @discussion
 * [EN]: Cached by the coordinator and pushed to the underlying SDK immediately
 *       when the runtime is initialized, otherwise replayed right after a
 *       successful initialization. nil clears the location context.
 * [CN]: 协调器缓存该位置：Runtime 已初始化时立即写入底层 SDK，否则在初始化成功后补写。
 *       传 nil 清除位置上下文。
 *
 * @param location EN: Current location, nil clears it. CN: 当前位置，nil 表示清除。
 */
- (void)setCurrentLocation:(nullable CLLocation *)location;

/**
 * @brief Whether all requested vendors are linked
 * @chinese 请求的厂商是否均已链接
 *
 * @param vendor EN: Requested vendor mask. CN: 请求的厂商掩码。
 * @return EN: YES when every requested vendor is linked. CN: 请求厂商均已链接时返回 YES。
 */
- (BOOL)isVendorLinked:(TSAIBudsVendorType)vendor;

/**
 * @brief Initialize linked vendors without selecting a Context vendor
 * @chinese 初始化已链接厂商，但不选择 Context 的供应商
 *
 * @param error
 * EN: Initialization error, if any.
 * CN: 可选的初始化错误。
 *
 * @return
 * EN: YES after successful initialization; repeated calls reuse the runtime.
 * CN: 初始化成功返回 YES；重复调用复用同一运行库。
 */
- (BOOL)prepareRuntimeWithError:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Ensure the runtime is ready and select one Context vendor
 * @chinese 确保 Runtime 可用并选择一个 Context 厂商
 *
 * @param vendor EN: Exactly one Context vendor. CN: 唯一 Context 厂商。
 * @param error EN: Stable TopStepAIKit error on failure. CN: 失败时的稳定 TopStepAIKit 错误。
 * @return EN: YES when the vendor is active. CN: 厂商激活成功返回 YES。
 */
- (BOOL)activateVendor:(TSAIBudsVendorType)vendor
                 error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Whether the underlying SDK currently routes to a vendor
 * @chinese 底层 SDK 当前是否路由到指定厂商
 *
 * @param vendor EN: Exactly one vendor. CN: 唯一目标厂商。
 * @return EN: YES when the route matches. CN: 路由匹配时返回 YES。
 */
- (BOOL)isVendorActive:(TSAIBudsVendorType)vendor;

/**
 * @brief Fetch languages without changing the active AIBuds service.
 * @chinese 在保持当前 AIBuds 服务不变的情况下查询语言列表。
 *
 * @param vendor
 * EN: Service selected by the current manager.
 * CN: 当前管理器选用的服务。
 *
 * @param scenario
 * EN: Business scenario to query.
 * CN: 要查询的业务场景。
 *
 * @param completion
 * EN: Called once with the language list or a query error.
 * CN: 回调一次，返回语言列表或查询错误。
 *
 * @discussion
 * EN: The selected service must match the active route both when submitting the query and when receiving the result.
 * CN: 发起查询和收到结果时，所选服务都必须与当前路由一致。
 */
- (void)fetchSupportedLanguagesForVendor:(TSAIBudsVendorType)vendor
                               scenario:(TSAILanguageScenario)scenario
                             completion:(TSAILanguageCompletion)completion;

/**
 * @brief Fetch chat voices without changing the active AIBuds service.
 * @chinese 在保持当前 AIBuds 服务不变的情况下查询对话音色。
 *
 * @param vendor
 * EN: Service selected by the current manager.
 * CN: 当前管理器选用的服务。
 *
 * @param language
 * EN: Chat output language code. MltCloud matches the locale or short code. StarBurst returns its full voice list.
 * CN: 对话输出语言码。骆云按语言区域标识或语言简码匹配，星芒返回完整音色列表。
 *
 * @param completion
 * EN: Called once with the voice list or a query error.
 * CN: 回调一次，返回音色列表或查询错误。
 */
- (void)fetchChatVoicesForVendor:(TSAIBudsVendorType)vendor
                       language:(NSString *)language
                     completion:(TSAIVoiceCompletion)completion;

/** @brief Submit an operation only while its original vendor is active @chinese 原厂商仍为当前路由时原子提交操作
 * @param vendor Original vendor / 原厂商
 * @param operation Submission / 提交操作
 * @return Whether submitted / 是否已提交
 */
- (BOOL)performOperationIfVendorActive:(TSAIBudsVendorType)vendor operation:(dispatch_block_t)operation;

/**
 * @brief Perform one synchronous operation under an atomic vendor route
 * @chinese 在原子厂商路由下执行一个同步操作
 *
 * @param vendor EN: Exactly one vendor. CN: 唯一目标厂商。
 * @param operation
 * EN: Non-escaping synchronous operation executed after selecting the vendor.
 * CN: 选择厂商后执行的非逃逸同步操作。
 * @param error EN: Stable TopStepAIKit error on failure. CN: 失败时的稳定 TopStepAIKit 错误。
 * @return EN: YES when the operation was executed. CN: 操作已执行返回 YES。
 */
- (BOOL)performOperationForVendor:(TSAIBudsVendorType)vendor
                        operation:(void (NS_NOESCAPE ^)(void))operation
                            error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Select a vendor and store current device information
 * @chinese 选择厂商并保存当前设备信息
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 * @param vendor EN: Exactly one vendor. CN: 唯一目标厂商。
 * @param error EN: Stable TopStepAIKit error on failure. CN: 失败时的稳定错误。
 * @return EN: YES when device information is stored. CN: 设备信息保存成功返回 YES。
 */
- (BOOL)prepareDeviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo
                forVendor:(TSAIBudsVendorType)vendor
                    error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Prepare and optionally start authentication for the current device
 * @chinese 为当前设备准备并按需发起鉴权
 *
 * @param vendor EN: Exactly one vendor. CN: 唯一目标厂商。
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 * @param authenticationMode
 * EN: Output authentication mode. Unknown on failure.
 * CN: 输出鉴权模式。失败时为 Unknown。
 * @param completion
 * EN: Completion used only by App-initiated authentication.
 * CN: 仅用于 App 发起鉴权的完成回调。
 * @param error EN: Stable TopStepAIKit error on synchronous failure. CN: 同步失败错误。
 * @return EN: YES when authentication preparation succeeds. CN: 鉴权准备成功返回 YES。
 */
- (BOOL)beginAuthenticationForVendor:(TSAIBudsVendorType)vendor
                          deviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo
                  authenticationMode:(TSAIBudsRuntimeAuthenticationMode * _Nullable)authenticationMode
                          completion:(nullable TSAICompletionBlock)completion
                               error:(NSError * _Nullable * _Nullable)error;

/**
 * @brief Whether a physical authentication request still occupies the runtime
 * @chinese 是否仍有物理鉴权请求占用运行时，逻辑取消不会提前释放
 */
@property (nonatomic, assign, readonly) BOOL authenticationInFlight;

/**
 * @brief Check a previously successful MltCloud identity against vendor credentials
 * @chinese 核对 MltCloud 成功结果归属及厂商实际凭证状态，不重新初始化
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 * @param configurationIdentity
 * EN: Stable device bridge identifier and authentication configuration, excluding connection generations.
 * CN: 稳定设备桥标识及认证配置，不包含连接代次。
 * @return EN: YES only for the matching identity with live vendor credentials.
 *         CN: 仅身份匹配且厂商凭证仍有效时返回 YES。
 */
- (BOOL)hasReusableAuthenticationForDeviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo
                         configurationIdentity:(NSString *)configurationIdentity;

/**
 * @brief Start one isolated MltCloud App authentication attempt
 * @chinese 发起一笔隔离的 MltCloud App 侧鉴权
 * @param deviceInfo EN: Current device information. CN: 当前设备信息。
 * @param configurationIdentity EN: Stable device and configuration identity. CN: 稳定设备及配置身份。
 * @param requestToken EN: Unique token supplied before starting. CN: 调用前生成的唯一请求标识。
 * @param completion
 * EN: Called on the runtime queue for an accepted result, or synchronously for rejection; invalidated results are suppressed.
 * CN: 有效结果在 Runtime 队列回调，拒绝启动时同步回调；已作废结果不再回调。
 * @return EN: YES when the physical request started. CN: 物理请求启动成功返回 YES。
 */
- (BOOL)beginMltCloudAuthenticationWithDeviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo
                           configurationIdentity:(NSString *)configurationIdentity
                                    requestToken:(NSString *)requestToken
                                      completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Invalidate one in-flight or recently completed result without affecting another request
 * @chinese 作废指定在途或刚完成的结果，不提前释放物理请求，也不删除其他请求的成功
 * @param requestToken EN: Token of the request to invalidate. CN: 待作废请求的标识。
 */
- (void)invalidateAuthenticationRequestWithToken:(NSString *)requestToken;

@end

NS_ASSUME_NONNULL_END
