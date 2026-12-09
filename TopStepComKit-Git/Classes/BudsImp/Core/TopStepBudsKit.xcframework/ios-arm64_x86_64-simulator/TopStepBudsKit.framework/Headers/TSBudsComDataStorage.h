//
//  TSBudsComDataStorage.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/24.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBuds/AIBuds.h>
NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Notification after the ready-device snapshot changes.
 * @chinese 就绪设备快照变更后通知，用于结束旧设备会话的业务请求。
 */
FOUNDATION_EXPORT NSNotificationName const TSBudsReadyDeviceDidChangeNotification;

@interface TSBudsComDataStorage : NSObject<TSComDataStorageInterface>

/**
 * @brief Connection request wait from the last successful initialization, in seconds.
 * @chinese 最近一次成功初始化采用的连接请求等待秒数。
 */
@property (atomic, assign) NSInteger defaultConnectTimeout;

@property (atomic, assign) BOOL isBtConnected;

@property (atomic, strong, nullable) id<AIBudsDeviceConvertible> curDevice;

/**
 * @brief Last observed system Bluetooth state.
 * @chinese 最近观察到的系统蓝牙状态。
 * @discussion
 * [EN]: Updated by the Buds runtime on the main queue.
 * [CN]: 由 Buds 运行时在主队列更新。
 * @note
 * [EN]: Defaults to CBManagerStateUnknown.
 * [CN]: 默认为 CBManagerStateUnknown。
 */
@property (atomic, assign) CBManagerState bluetoothState;

/**
 * @brief Clear the active connection snapshot while preserving binding data.
 * @chinese 清理当前连接快照，保留绑定和同步记录。
 */
- (void)clearConnectionSnapshot;

/**
 * @brief Commit the ready device and its connection snapshot together.
 * @chinese 同步提交就绪设备及其连接快照。
 * @param device
 * [EN]: Ready SDK device.
 * [CN]: SDK 已就绪设备。
 * @param peripheral
 * [EN]: Device information built from this device.
 * [CN]: 使用该设备构建的信息。
 * @param param
 * [EN]: Parameters owned by the current session.
 * [CN]: 当前会话持有的参数。
 */
- (void)commitReadyDevice:(id<AIBudsDeviceConvertible>)device
               peripheral:(TSPeripheral *)peripheral
                    param:(TSPeripheralConnectParam *)param;

@end

NS_ASSUME_NONNULL_END
