#import <TopStepFitKit/TSFitComKit.h>
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIConnection.h>

NS_ASSUME_NONNULL_BEGIN
/** @brief AI access for this initialized Fit platform. @chinese 已初始化 Fit 平台的设备 AI 入口。 */
@interface TSFitComKit (AI) <TSDeviceAIConnectionProviding>
/** @brief Bridge for the current ready connection. @chinese 当前就绪连接的桥，断连后原实例失效。 */
@property (nonatomic, readonly, nullable) id<TSAIBridgeInterface> aiBridge;
@end
NS_ASSUME_NONNULL_END
