//
//  TSAIBudsManager.h
//  TopStepAIKit
//
//  Created by TopStep on 2026/7/23.
//

#import <Foundation/Foundation.h>
#import <CoreLocation/CoreLocation.h>

#import "TSAIBudsConfiguration.h"
#import "TSAIContextDefines.h"
#import "TSAIContractDefines.h"

@class AIBudsAIDeviceInfoModel;
@class TSAIProviderValues;
@protocol TSAIProviderAuthenticationIO;

NS_ASSUME_NONNULL_BEGIN

typedef void(^TSAIBudsAuthorizationStateDidChangeHandler)(TSAIAuthorizationState state);

/**
 * @brief Context-owned AIBuds AI manager
 * @chinese Context 独立持有的 AIBuds AI 管理器
 *
 * @discussion
 * [EN]: Owns one Context's vendor, device and authentication state. The
 *       underlying vendor SDK may still use process-wide objects.
 * [CN]: 持有单个 Context 的厂商、设备与鉴权状态。底层厂商 SDK 仍可能使用进程级对象。
 */
@interface TSAIBudsManager : NSObject

/**
 * @brief Prepare the shared AI runtime without selecting a vendor or authenticating
 * @chinese 准备共享 AI 运行库，不选择供应商，也不发起鉴权
 *
 * @param error
 * EN: Initialization failure; no credentials are included.
 * CN: 初始化失败信息，不包含凭证。
 *
 * @return
 * EN: YES if ready. Success is cached; a failed attempt may be retried.
 * CN: 就绪时返回 YES；成功后不重复初始化，失败可重试。
 */
+ (BOOL)prepareRuntimeWithError:(NSError * _Nullable * _Nullable)error NS_SWIFT_NAME(prepareRuntime());

/**
 * @brief Current manager configuration
 * @chinese 当前管理器配置
 */
@property (atomic, strong, readonly, nullable) TSAIBudsConfiguration *configuration;

/**
 * @brief Whether the AI manager has been configured
 * @chinese AI 管理器是否已完成配置
 */
@property (nonatomic, assign, readonly) BOOL isConfigured;

/**
 * @brief Whether this manager is attached to the global AIBuds runtime
 * @chinese 当前管理器是否已接入全局 AIBuds Runtime
 */
@property (nonatomic, assign, readonly) BOOL isInitialized;

/**
 * @brief Current provider authorization state
 * @chinese 当前 Provider 鉴权状态
 */
@property (nonatomic, assign, readonly) TSAIAuthorizationState authorizationState;

/**
 * @brief Callback invoked when authorization state changes
 * @chinese 鉴权状态变化时调用的回调
 */
@property (nonatomic, copy, nullable)
    TSAIBudsAuthorizationStateDidChangeHandler authorizationStateDidChangeHandler;

/**
 * @brief Initialize a Context-owned manager
 * @chinese 创建一个 Context 独立持有的管理器
 *
 * @return
 * EN: A new manager instance
 * CN: 新的管理器实例
 */
- (instancetype)init;

/**
 * @brief Attach one Context to the process-wide AIBuds runtime
 * @chinese 将一个 Context 接入进程级 AIBuds Runtime
 *
 * @param configuration EN: AIBuds configuration. CN: AIBuds 配置。
 * @param providerValues Authorized values for the current activation / 原激活授权值
 * @param businessIO Restricted authorization service / 受限鉴权通道
 * @param completion EN: Runtime attachment completion. CN: Runtime 接入完成回调。
 */
- (void)initializeWithConfiguration:(TSAIBudsConfiguration *)configuration
                     providerValues:(TSAIProviderValues *)providerValues
                         businessIO:(id<TSAIProviderAuthenticationIO>)businessIO
                         completion:(TSAICompletionBlock)completion;

/**
 * @brief Whether a vendor SDK is linked into current app
 * @chinese 指定厂商 SDK 是否已链接到当前 App
 *
 * @param vendor
 * EN: AI vendor
 * CN: AI 厂商
 *
 * @return
 * EN: YES if linked
 * CN: 已链接返回 YES
 */
- (BOOL)isVendorLinked:(TSAIBudsVendorType)vendor;

/**
 * @brief Authenticate the AI service with device information when required
 * @chinese 使用设备信息按需鉴权 AI 服务
 *
 * @param deviceInfo
 * EN: AIBuds AI device information
 * CN: AIBuds AI 设备信息
 *
 * @param completion
 * EN: App-initiated mode reports the final result; device-initiated mode
 *     reports request acceptance, while authorizationState reports the result.
 * CN: App 发起模式回调最终结果；设备发起模式仅回调请求已受理，真实结果由
 *     authorizationState 上报。
 */
- (void)authenticateWithDeviceInfo:(AIBudsAIDeviceInfoModel *)deviceInfo
                        completion:(nullable TSAICompletionBlock)completion;

/**
 * @brief Prepare device-side authentication
 * @chinese 准备设备侧鉴权
 *
 * @param identifier EN: Current device identifier. CN: 当前设备标识。
 */
- (void)prepareAIAuthWithIdentifier:(NSString *)identifier;

/**
 * @brief Forward authentication data received from the device
 * @chinese 转发设备上报的鉴权数据
 *
 * @param data EN: Raw authentication data. CN: 原始鉴权数据。
 */
- (void)receiveAuthenticationPayload:(NSData *)data;

/**
 * @brief Activate business authentication for the current binding.
 * @chinese 激活当前绑定的业务鉴权。
 * @param identifier Current binding identifier / 当前绑定标识。
 */
- (void)activateAuthenticationBindingWithIdentifier:(NSString *)identifier;

/**
 * @brief Release this service binding without disconnecting a managed device.
 * @chinese 解除本服务绑定，保留托管设备的物理连接。
 */
- (void)deactivateAuthenticationBinding;

/**
 * @brief Update the user's current location in the vendor SDK context
 * @chinese 更新厂商 SDK 上下文中的用户当前位置
 *
 * @discussion
 * [EN]: Forwarded to `AIBudsAISDK.setCurrentLocation:` through the runtime
 *       coordinator, which caches it until the runtime is initialized.
 *       Process-wide and session-independent; nil clears it.
 * [CN]: 经 Runtime 协调器转发到 `AIBudsAISDK.setCurrentLocation:`，Runtime 未初始化时先缓存。
 *       进程级、与会话无关；传 nil 清除。
 *
 * @param location EN: Current location, nil clears it. CN: 当前位置，nil 表示清除。
 */
- (void)updateCurrentLocation:(nullable CLLocation *)location;

/**
 * @brief Release all Context-owned bindings and reset state
 * @chinese 释放全部 Context 绑定并重置状态
 *
 * @discussion
 * [EN]: Invalidates delayed callbacks, detaches device blocks, reports
 *       Disconnected, then clears the state-change handler.
 * [CN]: 使迟到回调失效、解绑设备 Block、回报 Disconnected，随后清除状态变化回调。
 */
- (void)reset;

@end

NS_ASSUME_NONNULL_END
