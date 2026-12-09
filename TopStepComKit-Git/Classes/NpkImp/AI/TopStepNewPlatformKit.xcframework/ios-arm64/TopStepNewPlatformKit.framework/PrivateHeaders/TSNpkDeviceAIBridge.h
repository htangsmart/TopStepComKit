#import <TopStepInterfaceKit/TSDeviceAIBridgeBase.h>
@class TSNpkBleConnectionInformation;

NS_ASSUME_NONNULL_BEGIN
/** @brief NPK implementation bound to a single authenticated connection.
 * @chinese 只服务于一代已认证连接的 NPK 设备桥。 */
@interface TSNpkDeviceAIBridge : TSDeviceAIBridgeBase
/** @brief Bind a bridge to an authenticated connection. @chinese 以认证快照绑定一代设备连接。
 * @param information Original device connection. / 原始设备连接。
 * @return New bridge for this connection. / 本次连接的桥。 */
- (instancetype)initWithInformation:(TSNpkBleConnectionInformation *)information;
/** @brief Verify the physical connection and protocol owner. @chinese 校验物理代次和连接归属。
 * @param information Current native connection. / 当前原生连接。
 * @return YES for the same physical connection. / 同一物理连接时为 YES。 */
- (BOOL)matchesInformation:(nullable TSNpkBleConnectionInformation *)information;
@end
NS_ASSUME_NONNULL_END
