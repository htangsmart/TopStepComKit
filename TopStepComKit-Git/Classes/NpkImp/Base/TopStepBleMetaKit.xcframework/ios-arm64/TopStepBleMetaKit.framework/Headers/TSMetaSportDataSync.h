//
//  TSMetaSportDataSync.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/7/30.
//

#import "TSMetaBaseDataSync.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSMetaSportDataSync : TSMetaBaseDataSync

/**
 * @brief Convert a watch UI index to a unified sport type.
 * @chinese 将手表 UI 编号转换为统一运动类型，已转换的类型不得再次传入。
 * @param type Watch UI index from 0 to 171. 手表 UI 编号，范围为 0 至 171。
 * @return The index times four plus one, or the original value outside the range.
 *         编号乘 4 加 1，超出范围则保留原值。
 */
+ (int32_t)sportUITypeTo16Type:(int32_t)type;

@end

NS_ASSUME_NONNULL_END
