//
//  TSDeviceMenuBuilder.h
//  TopStepComKit_Example
//
//  Created by Codex on 2026/8/30.
//

#import <Foundation/Foundation.h>

@class TSDeviceConnectionSnapshot;
@class TSValueModel;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Builds device menu models from one connection snapshot
 * @chinese 根据统一连接快照构建设备菜单模型
 */
@interface TSDeviceMenuBuilder : NSObject

/**
 * @brief Build feature, settings, custom and danger menu sections
 * @chinese 构建功能、设置、定制功能与危险操作菜单分组
 *
 * @param snapshot
 * EN: Current immutable device connection snapshot.
 * CN: 当前不可变设备连接快照。
 *
 * @return
 * EN: Four menu sections (features, settings, custom, danger) containing TSValueModel items.
 * CN: 包含 TSValueModel 的四个菜单分组（设备功能、系统设置、定制功能、危险操作）。
 */
+ (NSArray<NSArray<TSValueModel *> *> *)sectionDataWithSnapshot:(TSDeviceConnectionSnapshot *)snapshot;

/**
 * @brief Build menu sections using the current connection's realtime log capability.
 * @chinese 合并当前连接的实时日志能力与历史日志能力，构建设备菜单。
 *
 * @param snapshot EN: Current connection snapshot. CN: 当前连接快照。
 * @param realtimeLogSupported EN: Whether realtime reception is available. CN: 是否已确认可接收实时日志。
 * @return EN: All device menu sections. CN: 设备菜单的所有分组。
 */
+ (NSArray<NSArray<TSValueModel *> *> *)sectionDataWithSnapshot:(TSDeviceConnectionSnapshot *)snapshot
                                          realtimeLogSupported:(BOOL)realtimeLogSupported;

- (instancetype)init NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
