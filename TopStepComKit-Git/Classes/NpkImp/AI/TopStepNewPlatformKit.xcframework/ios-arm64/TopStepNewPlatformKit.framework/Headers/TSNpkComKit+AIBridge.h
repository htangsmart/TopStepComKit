#import <TopStepNewPlatformKit/TSNpkComKit.h>
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIConnection.h>

NS_ASSUME_NONNULL_BEGIN
/**
 * @brief Access to device AI on a directly integrated NPK platform.
 * @chinese 直接集成 NPK 平台时使用的设备 AI 入口。
 */
@interface TSNpkComKit (AIBridge) <TSDeviceAIConnectionProviding>
/**
 * @brief The bridge for the authenticated physical connection.
 * @chinese 当前已认证物理连接的桥，断连或未认证时为空。
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIBridgeInterface> aiBridge;
@end
NS_ASSUME_NONNULL_END
