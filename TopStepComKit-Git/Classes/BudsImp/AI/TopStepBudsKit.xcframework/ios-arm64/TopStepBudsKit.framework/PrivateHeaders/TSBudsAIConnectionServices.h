#import <TopStepInterfaceKit/TSDeviceAIIndependent.h>
#import "TSBudsAITransport.h"

NS_ASSUME_NONNULL_BEGIN
/** @brief Connection-bound native authentication and service readiness.
 * @chinese 连接上的原生认证与服务就绪命令，入口由主队列串行调用。
 */
@interface TSBudsAIConnectionServices : NSObject
/** @brief Hardware transport. @chinese 连接拥有的原生传输。 */
@property (nonatomic, strong, readonly) TSBudsAITransport *transport;
/** @brief Ready sent or awaiting the actual receipt. @chinese 已发出就绪命令，允许立即唤醒。 */
@property (nonatomic, readonly) BOOL permitsWake;
/** @brief Bind a service handler. @chinese 创建连接服务处理器。
 * @param transport Physical transport / 原生传输。
 * @param current Ownership check / 连接及接收权校验。
 * @return Handler / 处理器。
 */
- (instancetype)initWithTransport:(TSBudsAITransport *)transport current:(BOOL (^)(void))current;
/** @brief Final or recoverable state of the selected service. @chinese 只通知当前认领已选择的服务状态。 */
@property (nonatomic, copy, nullable) void (^statusDidChange)(NSString *service, TSDeviceAIAuthState status);
/** @brief Select the unique native service before delivering its initial snapshot.
 * @chinese 发布初值前选定唯一原生服务，预授权也必须绑定。
 * @param service Service identifier / 服务标识
 * @return Current authorization state / 当前授权状态
 */
- (TSDeviceAIAuthState)selectManagedService:(NSString *)service;
/** @brief Report service readiness. @chinese 向设备报告就绪。 @param completion Native result / 实际回执。 */
- (void)reportReady:(TSDeviceAICompletionBlock)completion;
/** @brief Authenticate through the native service. @chinese 请求原生鉴权。
 * @param service Service identifier / 服务标识。 @param completion Final result / 最终鉴权结果。
 */
- (void)authenticate:(NSString *)service completion:(TSDeviceAICompletionBlock)completion;
/** @brief Receive the actual remote authentication result. @chinese 接收设备最终鉴权结果。
 * @param service Service identifier / 服务标识。 @param success Device result / 设备结果。
 */
- (void)completeService:(NSString *)service success:(BOOL)success;
/** @brief Settle outstanding operations before detach. @chinese 解绑时结清全部未完成操作。 */
- (void)invalidate;
@end
NS_ASSUME_NONNULL_END
