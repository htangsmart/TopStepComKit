#import <Foundation/Foundation.h>
#import <AIBuds/AIBuds.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Native device authentication adapter, independent of AI providers
 * @chinese 原生设备认证适配器，与 AI Provider 无关
 */
@interface TSBudsAITransport : NSObject

/**
 * @brief Encode an SDK service as an opaque transport identifier
 * @chinese 将 SDK 服务转换为不透明的传输标识
 * @param service EN: Native service. CN: 原生服务。
 * @return EN: Stable device SDK identifier. CN: 稳定的设备 SDK 标识。
 */
+ (NSString *)identifierForService:(AIBudsServiceAuthType)service;

/**
 * @brief Freeze the physical device and its connection metadata
 * @chinese 冻结物理设备及其连接元数据
 * @param device EN: Current ready device. CN: 当前就绪设备。
 * @return EN: Native transport bound to that device. CN: 绑定该设备的原生传输。
 */
- (instancetype)initWithDevice:(id<AIBudsDeviceConvertible>)device;

/** @brief Immutable native connection metadata @chinese 不可变的原生连接元数据 */
@property (nonatomic, copy, readonly) NSDictionary<NSString *, id> *authenticationParameters;

/** @brief Services with retry and final-event support @chinese 同时具备重试和最终事件的服务 */
@property (nonatomic, copy, readonly) NSSet<NSString *> *managedAuthenticationServices;

/** @brief Whether the bound glasses currently report StarBurst authorization
 *  @chinese 当前绑定的眼镜是否已报告火山服务授权 */
@property (nonatomic, readonly) BOOL glassesHaveStarBurstAuthorization;

/** @brief Whether a failed glasses snapshot still belongs to the initial recovery.
 *  @chinese 眼镜首轮失败尚可恢复，或重试中收到首轮失败快照。 */
@property (nonatomic, readonly) BOOL awaitingStarBurstRecovery;

/**
 * @brief Request native authentication on the bound device
 * @chinese 在绑定设备上请求原生认证
 * @param identifier EN: Previously advertised service. CN: 已声明的服务标识。
 * @param isCurrent EN: Recheck the physical connection and waiting request on main.
 *                  CN: 在主队列复核物理连接及当前等待的请求。
 * @param completion EN: YES to await the device result, NO for a known failure.
 *                   CN: YES 表示继续等设备终态，NO 表示已确认的失败。
 * @discussion EN: Call on main after validating connection ownership.
 *             CN: 校验连接归属后在主队列调用。
 */
- (void)retryAuthenticationService:(NSString *)identifier whileCurrent:(BOOL (^)(void))isCurrent
                        completion:(AIBudsCompletionHandler)completion;

/**
 * @brief Record a native result for the current physical connection
 * @chinese 记录当前物理连接的原生鉴权结果
 * @param identifier EN: Service reporting a final result. CN: 上报最终结果的服务。
 * @param success EN: Whether the device was authorized. CN: 设备是否授权成功。
 */
- (void)didCompleteAuthenticationService:(NSString *)identifier success:(BOOL)success;

/**
 * @brief Report externally authenticated AI service readiness to the bound device
 * @chinese 向绑定设备报告外部 AI 服务已鉴权就绪
 * @param completion EN: YES once submitted to the device SDK. CN: 调用设备 SDK 的上报接口后即返回 YES。
 * @discussion EN: Call on main after validating the physical connection; no provider dependencies.
 *             CN: 校验物理连接后在主队列调用，不依赖具体 AI Provider。
 */
- (void)reportAIServiceReadyWithCompletion:(AIBudsCompletionHandler)completion;

@end

NS_ASSUME_NONNULL_END
