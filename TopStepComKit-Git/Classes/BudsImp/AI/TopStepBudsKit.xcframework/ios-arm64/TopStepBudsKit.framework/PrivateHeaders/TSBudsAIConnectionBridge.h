#import <TopStepInterfaceKit/TSDeviceAIBridgeBase.h>
#import "TSBudsKitInit.h"

NS_ASSUME_NONNULL_BEGIN
/** @brief A single native Buds connection. @chinese 单一 Buds 连接的设备交互。 */
@interface TSBudsAIConnectionBridge : TSDeviceAIBridgeBase
/** @brief Owning runtime. @chinese 持有本连接的运行时。 */
@property (nonatomic, strong, readonly) TSBudsKitInit *core;
/** @brief Bound vendor device. @chinese 本次绑定的原生设备。 */
@property (nonatomic, strong, readonly) id<AIBudsDeviceConvertible> device;
/** @brief Physical connection generation. @chinese 物理连接代次。 */
@property (nonatomic, assign, readonly) NSUInteger epoch;
/** @brief Platform initialization at publication. @chinese 发布此桥时的平台初始化代次。 */
@property (nonatomic, assign, readonly) NSUInteger initialization;
/** @brief Freeze an already-ready physical connection. @chinese 绑定已就绪的物理连接。
 * @param core Initialized runtime / 已初始化的运行时。
 * @param device Ready vendor device / 真实就绪设备。
 * @param epoch Physical generation / 连接代次。
 * @param initialization Platform initialization count / 平台初始化代次。
 * @return Bridge pinned to that device and epoch / 对应原设备及原连接的桥。
 */
- (instancetype)initWithCore:(TSBudsKitInit *)core device:(id<AIBudsDeviceConvertible>)device
                       epoch:(NSUInteger)epoch initialization:(NSUInteger)initialization;
@end
NS_ASSUME_NONNULL_END
