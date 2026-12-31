#if DEBUG
#import <Foundation/Foundation.h>

@class TSDeviceConnectionSnapshot;
@class TSAIWatchFaceSnapshot;
@protocol TSPeripheralDialInterface;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Validates AI watch face behavior on the bound device in debug builds.
 * @chinese 在调试构建中核验绑定设备的 AI 表盘功能。
 */
@interface TSAIWatchFaceProbe : NSObject

/**
 * @brief Create a probe only when validation is requested at launch.
 * @chinese 仅在本次启动显式启用自检时创建实例。
 *
 * @return
 * EN: The probe if validation is enabled, or nil otherwise.
 * CN: 已启用自检时返回自检实例，否则返回 nil。
 */
+ (nullable instancetype)launchProbe;

/**
 * @brief Check the connected device against the binding recorded at launch.
 * @chinese 对照启动时的绑定信息核验当前连接的设备。
 *
 * @param connection
 * EN: The current connection snapshot, including the device and its readiness.
 * CN: 当前连接快照，包含设备信息和就绪状态。
 *
 * @param dial
 * EN: The connected device's watch face interface, or nil if unavailable.
 * CN: 当前设备的表盘接口，不可用时为 nil。
 */
- (void)recordConnection:(TSDeviceConnectionSnapshot *)connection
                    dial:(nullable id<TSPeripheralDialInterface>)dial;

/**
 * @brief Record selected watch face status fields without images or identifiers.
 * @chinese 仅记录选定的表盘状态字段，省略图片和标识。
 *
 * @param snapshot
 * EN: The AI watch face snapshot delivered to the observer.
 * CN: 订阅者收到的 AI 表盘快照。
 */
- (void)recordSnapshot:(TSAIWatchFaceSnapshot *)snapshot;

/**
 * @brief Stop validation for the rest of this launch.
 * @chinese 停止自检，本次启动期间不再恢复。
 */
- (void)stop;

@end
NS_ASSUME_NONNULL_END
#endif
