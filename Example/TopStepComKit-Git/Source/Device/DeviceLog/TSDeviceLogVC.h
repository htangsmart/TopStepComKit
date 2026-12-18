//
//  TSDeviceLogVC.h
//  TopStepComKit-Git_Example
//
//  Created by 磐石 on 2026/5/15.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSBaseVC.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Device log files and realtime capture for the current connection.
 * @chinese 当前连接的历史日志文件和实时日志抓取页面。
 */
@interface TSDeviceLogVC : TSBaseVC

/**
 * @brief Check whether the log provider exposes the realtime query and capture methods.
 * @chinese 检查日志接口是否提供实时能力查询、启动和停止方法。
 * @param peripheralLog EN: Current log provider. CN: 当前设备的日志接口。
 * @return EN: YES if the methods are available. Device support still requires a query.
 *         CN: 方法齐备时返回 YES，设备支持情况还需查询。
 */
+ (BOOL)canQueryRealtimeLog:(nullable id<TSPeripheralLogInterface>)peripheralLog;

@end

NS_ASSUME_NONNULL_END
