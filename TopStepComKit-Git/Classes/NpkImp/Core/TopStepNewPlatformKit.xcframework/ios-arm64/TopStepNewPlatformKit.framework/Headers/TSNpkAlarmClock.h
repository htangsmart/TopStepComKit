//
//  TSNpkAlarmClock.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2025/8/24.
//

#import "TSNpkKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief ID for a new alarm in setAllAlarmClocks:completion: only.
 * @chinese 仅在整表写入时使用的新增闹钟 ID 标记。
 *
 * @discussion
 * EN: Keep existing IDs. Each marked model receives the lowest free ID in list order
 *     after a successful write, before completion. Use a distinct model for each new alarm.
 * CN: 保留已有 ID。按列表顺序为各新增项分配最小空闲 ID，写入成功后在回调前回填。
 *     每个新增项需使用独立的模型对象。
 */
static const UInt8 TSNpkAlarmUnassignedId = UINT8_MAX;

@interface TSNpkAlarmClock : TSNpkKitBase<TSAlarmClockInterface>

@end

NS_ASSUME_NONNULL_END
