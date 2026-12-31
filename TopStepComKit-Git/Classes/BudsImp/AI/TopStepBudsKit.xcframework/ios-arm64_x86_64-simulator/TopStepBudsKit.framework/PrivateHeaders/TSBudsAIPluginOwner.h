#import "TSBudsOfflineSpeechAuthorization.h"
#import <TopStepToolKit/TSStarBurstConnectionPlugin.h>

NS_ASSUME_NONNULL_BEGIN
/** @brief Original device fact changed. @chinese 原连接设备事实发生变化。 */
FOUNDATION_EXPORT NSNotificationName const TSBudsConnectionFactChanged;
/** @brief A ready route was published or withdrawn. @chinese 蓝牙完成就绪提交或撤下原尝试。 */
FOUNDATION_EXPORT NSNotificationName const TSBudsConnectionRouteChanged;
/** @brief Immutable physical attempt with revocable plugin routes. @chinese 原物理尝试及其可撤销插件路由。 */
@interface TSBudsAIPluginOwner : NSObject
/** @brief Original attempt. @chinese 安装前分配的尝试号。 */
@property (nonatomic, copy, readonly) NSUUID *attemptID;
/** @brief Connection generation. @chinese 物理连接代次。 */
@property (nonatomic, copy, readonly) NSUUID *connectionID;
/** @brief Bound device. @chinese 原设备对象。 */
@property (nonatomic, strong, readonly) id<AIBudsDeviceConvertible> device;
/** @brief Per-attempt speech state. @chinese 本次连接独享的语音事务。 */
@property (nonatomic, strong, readonly) TSBudsOfflineSpeechAuthorization *speech;
/** @brief Original handshake observer. @chinese 原握手观察器。 */
@property (nonatomic, strong, readonly, nullable) TSStarBurstConnectionPlugin *starBurst;
/** @brief Create a route before connecting. @chinese 连接前安装路由。
 * @param device Physical device / 物理设备。
 * @return A fresh attempt / 新尝试。
 */
+ (instancetype)prepareDevice:(id<AIBudsDeviceConvertible>)device;
/** @brief Resolve a live route by object identity. @chinese 按对象身份查找有效路由。
 * @param device Physical device / 原设备。
 * @return Live owner or nil / 原持有人或空。
 */
+ (nullable instancetype)ownerForDevice:(id<AIBudsDeviceConvertible>)device;
/** @brief Bind the original ready transition. @chinese 绑定本次握手的就绪代次。
 * @param epoch BLE ready generation / 蓝牙就绪代次。
 */
- (void)markReadyAtEpoch:(NSUInteger)epoch;
/** @brief Verify slot ownership and generation. @chinese 核验槽位及连接代次。
 * @param epoch BLE ready generation / 蓝牙就绪代次。
 * @return Validity / 是否有效。
 */
- (BOOL)isReadyAtEpoch:(NSUInteger)epoch;
/** @brief Withdraw only this attempt. @chinese 只撤下本次尝试。 */
- (void)invalidate;
@end
NS_ASSUME_NONNULL_END
