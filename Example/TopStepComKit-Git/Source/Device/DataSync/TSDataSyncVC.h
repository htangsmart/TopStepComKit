//
//  TSDataSyncVC.h
//  TopStepComKit_Example
//
//  Created by 磐石 on 2025/2/28.
//  Copyright © 2025 rd@hetangsmart.com. All rights reserved.
//

#import "TSBaseVC.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSDataSyncVC : TSBaseVC

/**
 * @brief Log the game history returned by a Demo sync.
 * @chinese 打印 Demo 同步结果中的游戏历史。
 * @param results Per-type sync results. 各数据类型的同步结果。
 */
+ (void)logGameHistoryFromResults:(nullable NSArray<TSHealthData *> *)results;

@end

NS_ASSUME_NONNULL_END
