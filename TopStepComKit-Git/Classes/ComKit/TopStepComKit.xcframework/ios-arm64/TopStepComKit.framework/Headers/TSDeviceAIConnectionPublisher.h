#import <TopStepInterfaceKit/TSDeviceAIConnection.h>
#if __has_include(<TopStepComKit/TopStepComKit.h>)
#import <TopStepComKit/TopStepComKit.h>
#endif

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Publishes the selected platform's authenticated original connection.
 * @chinese 在装配层串行发布当前平台完成握手的连接原对象。
 */
@interface TSDeviceAIConnectionPublisher : NSObject <TSDeviceAIConnectionProviding, TSDeviceAIConnectionPublishing>

/**
 * @brief Observe only the platform selected by the latest initialization.
 * @chinese 仅允许最新一次初始化成功的平台交付连接。
 * @param provider Selected platform / 选中平台
 * @param generation Monotonic initialization sequence / 单调递增的初始化序号
 */
- (void)bindProvider:(id<TSDeviceAIConnectionProviding>)provider generation:(NSUInteger)generation;

/**
 * @brief Revoke publication before changing the selected platform.
 * @chinese 平台切换前停止发布，取出原对象等待退役。
 * @param generation Incoming initialization sequence / 下一次初始化序号
 * @return The exact connection awaiting retirement / 等待退役的原连接
 */
- (nullable id<TSDeviceAIConnection>)detachBeforeGeneration:(NSUInteger)generation;
/** @brief Create a publisher limited to the original FW initialization.
 * @chinese 生成只接受本次 FW 初始化代次、仅具有指导能力的显式发布入口。
 * @param generation SDK initialization sequence / SDK 初始化序号
 * @return Binding or nil when no longer selected / 原装配入口或已失效时的空值
 */
- (nullable id<TSDeviceAIConnectionPublishing>)fwPublisherForGeneration:(NSUInteger)generation;
@end

#if __has_include(<TopStepComKit/TopStepComKit.h>)
/** @brief Explicit assembly for optional FW support. @chinese 可选 FW 设备的显式装配入口。 */
@interface TopStepComKit (AIAssembly)
/** @brief Connect the selected FW instance before starting BLE.
 * @chinese 只允许成功初始化的原 FW 实例在连接前取得本次发布入口。
 * @param kit Initialized platform instance / 已初始化平台原实例
 * @return A publisher scoped to this initialization / 本次初始化的发布者
 */
- (nullable id<TSDeviceAIConnectionPublishing>)fwPublisherForKit:(id)kit;
@end
#endif

NS_ASSUME_NONNULL_END
