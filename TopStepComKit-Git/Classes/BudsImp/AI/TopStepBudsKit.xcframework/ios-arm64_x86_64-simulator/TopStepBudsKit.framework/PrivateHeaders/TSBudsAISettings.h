#import "TSBudsAIConnectionBridge.h"
#import <TopStepInterfaceKit/TSDeviceAIIndependent.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Independent offline speech and settings on the original Buds bridge.
 * @chinese 在原 Buds 连接上提供独立离线语音与设置，不占用会话代理。
 */
@interface TSBudsAIConnectionBridge (TSBudsAISettings) <TSDeviceAIOfflineAuthorizing, TSDeviceAISettingsProviding>

/**
 * @brief Bind the configuration instance that receives reports for this connection.
 * @chinese 发布前绑定本连接实际接收设备通知的配置实例。
 * @param configuration Configuration owned by the original runtime / 原运行时配置实例。
 * @return No return value / 无返回值。
 */
- (void)bindSettingsConfiguration:(nullable id<TSBudsConfigInterface>)configuration;

/**
 * @brief Stop only the original operation and report whether its transport drained.
 * @chinese 仅撤销原操作的等待与订阅，报告物理发送是否已结清。
 * @param operation Original operation token / 原操作凭证。
 * @param completion One receipt on the bridge queue / 桥队列单次回执。
 * @return No return value / 无返回值。
 */
- (void)drainSettingsOperation:(id<TSDeviceAIOperationToken>)operation
                    completion:(TSDeviceAICompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
