#import <TopStepBudsKit/TSBudsComKit.h>
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIConnection.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief AI operations on the ready Buds device. @chinese 当前就绪 Buds 设备的 AI 接口。 */
@interface TSBudsComKit (AI) <TSDeviceAIConnectionProviding>

/** @brief Bridge shared by direct and ComKit access to this connection.
 * @chinese 直连与 ComKit 共用此连接的同一设备桥。初始化或连接尚未就绪时为空。
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIBridgeInterface> aiBridge;

@end
NS_ASSUME_NONNULL_END
