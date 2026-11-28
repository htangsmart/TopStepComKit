//
//  TSPeripheral+Buds.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/5/8.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBuds/AIBuds.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSPeripheral (Buds)

/**
 * @brief Create TSPeripheral from a discovered AIBuds device
 * @chinese 将扫描发现的 AIBudsFoundDeviceConvertible 转换为 TSPeripheral
 *
 * @param device The discovered device / 扫描发现的设备
 * @return TSPeripheral instance / TSPeripheral 实例
 */
+ (TSPeripheral *)peripheralFromFoundDevice:(id<AIBudsFoundDeviceConvertible>)device;

/**
 * @brief Create TSPeripheral from a stored AIBuds device
 * @chinese 将已存储的 AIBudsDeviceConvertible 转换为 TSPeripheral
 *
 * @param device The stored device / 已存储的设备
 * @return TSPeripheral instance / TSPeripheral 实例
 */
+ (TSPeripheral *)peripheralFromDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Request all AIBuds peripheral information and settings
 * @chinese 请求所有 AIBuds 外设信息和设置
 *
 * @param completion
 * EN: Callback that returns the updated peripheral with AIBuds information
 * CN: 返回更新了 AIBuds 信息的外设对象的回调
 *
 * @discussion
 * [EN]: This method performs a full information refresh from the currently
 *       connected AIBuds device:
 *       - System / project information (firmware, SN, model, project no.)
 *       - Device capabilities (which API protocols the device conforms to)
 *       - Device limitations (earbuds have no alarms / dials / world clocks
 *         etc., so all counts are zero)
 *       The method is asynchronous; completion is called on the main queue
 *       once the peripheral object has been refreshed.
 *
 * [CN]: 此方法对当前已连接的 AIBuds 设备执行一次完整信息刷新：
 *       - 系统/项目信息（固件版本、SN、型号、项目号）
 *       - 设备能力（依据设备实现了哪些 API 协议判断）
 *       - 设备限制（耳机不存在闹钟、表盘、世界时钟等，全部置 0）
 *       该方法异步执行，刷新完成后在主队列回调 completion。
 */
- (void)requestBudsPeripheralInfoCompletion:(void (^)(TSPeripheral *))completion;

/**
 * @brief Refresh information from an explicit device snapshot.
 * @chinese 从指定设备构建信息快照，避免读取其他连接的全局缓存。
 *
 * @param device
 * EN: Device that owns this peripheral.
 * CN: 当前外设对应的设备对象。
 *
 * @param completion
 * EN: Completion invoked once on the main queue.
 * CN: 在主队列调用一次的完成回调。
 */
- (void)requestBudsPeripheralInfoWithDevice:(id<AIBudsDeviceConvertible>)device
                               completion:(void (^)(TSPeripheral *))completion;

@end

NS_ASSUME_NONNULL_END
