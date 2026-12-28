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
 * @param vadThreshold EN: Speech detection threshold at startup. CN: 启动时的人声检测阈值。
 * @return EN: YES when initialization succeeds. CN: 初始化成功返回 YES。
 */
- (BOOL)initializeRuntimeWithVendorMask:(TSAIBudsVendorType)vendorMask
                           vadThreshold:(float)vadThreshold;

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
 * @brief Apply a threshold to the running detector and return the previous value.
 * @chinese 更新运行中检测器的阈值并返回原值。
 * @param threshold Speech threshold in [0, 1]. / 人声检测阈值，范围为 0～1。
 * @return Previous threshold. / 更新前的阈值。
 */
- (float)replaceVadThreshold:(float)threshold;

/**
 * @brief Read the detector's actual threshold for session diagnostics.
 * @chinese 读取当前检测器的实际配置，用于会话诊断。
 * @return Current threshold. / 当前阈值。
 */
- (float)currentVadThreshold;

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
 * @brief Reserve the shared chat service and apply the threshold only on first voice input.
 * @chinese 独占底层对话，首次使用语音时才写入阈值。保活复用时不允许修改已生效的值。
 * @param taskId Physical vendor session identifier. / 底层会话标识。
 * @param threshold Resolved threshold, nil for text. / 已解析的语音阈值，文字输入传 nil。
 * @return Whether this session can proceed. / 是否允许启动或复用。
 */
- (BOOL)beginChatSessionForTaskId:(NSString *)taskId vadThreshold:(nullable NSNumber *)threshold;

/**
 * @brief Keep the detector reserved until an in-flight vendor call returns.
 * @chinese 厂商调用返回前保持占用，避免同步终态回调提前释放。
 * @param taskId Physical vendor session identifier. / 底层会话标识。
 * @param operation Vendor call outside the runtime queue. / 在运行时队列外执行的厂商调用。
 * @return Whether the operation ran. / 本次操作是否执行。
 */
- (BOOL)performChatOperationForTaskId:(NSString *)taskId operation:(void (NS_NOESCAPE ^)(void))operation;

/**
 * @brief Release only the matching session once vendor processing ends.
 * @chinese 底层处理结束后，仅释放对应会话的检测器占用。
 * @param taskId Physical vendor session identifier. / 底层会话标识。
 */
- (void)finishChatSessionForTaskId:(NSString *)taskId;

/**
 * @brief Release a matching session and then return its associated service.
 * @chinese 匹配会话真正释放检测器后，同步归还其占用的服务。
 * @param taskId Physical vendor session identifier. / 底层会话标识。
 * @param completion Executed once after all calls return. / 所有调用返回后只执行一次。
 */
- (void)finishChatSessionForTaskId:(NSString *)taskId completion:(nullable dispatch_block_t)completion;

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
 * @brief Activate a vendor, applying the VAD threshold only during SDK initialization.
 * @chinese 激活厂商，仅在初始化 SDK 时应用人声检测阈值。
 *
 * @param vendor EN: Target vendor. CN: 目标厂商。
 * @param vadThreshold EN: Speech detection threshold. CN: 人声检测阈值。
 * @param error EN: Activation error on failure. CN: 激活失败时的错误。
 * @return EN: YES when the vendor is active. CN: 厂商激活成功返回 YES。
 */
- (BOOL)activateVendor:(TSAIBudsVendorType)vendor
          vadThreshold:(float)vadThreshold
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
