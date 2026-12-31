#import <TopStepInterfaceKit/TSDeviceAIBridgeBase.h>
#import <TopStepInterfaceKit/TSDeviceAIIndependent.h>
#import "TSFitAIEventListener.h"

NS_ASSUME_NONNULL_BEGIN
/** @brief Physical FitCloud bridge for one ready generation. @chinese 绑定到一次就绪连接的 FitCloud 设备桥。 */
@interface TSFitDeviceAIBridge : TSDeviceAIBridgeBase <TSDeviceAIHardwareProviding, TSDeviceAIAuthenticationTransport,
    TSDeviceAIOfflineAuthorizing, TSDeviceAISettingsProviding>
/** @brief Capture the ready generation. @chinese 绑定就绪代次。
 * @param generation Connection generation / 连接代次。 @return Device bridge / 设备桥。 */
- (instancetype)initWithGeneration:(NSUInteger)generation;
/** @brief Test the physical identity. @chinese 检查原连接身份。 @return Whether the original device is ready / 原设备是否仍就绪。 */
- (BOOL)hasCurrentDevice;
@end
NS_ASSUME_NONNULL_END
