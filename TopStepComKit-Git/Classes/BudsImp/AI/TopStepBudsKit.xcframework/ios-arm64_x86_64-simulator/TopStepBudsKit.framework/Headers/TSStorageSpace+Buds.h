//
//  TSStorageSpace+Buds.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/28.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Conversion utilities between TSStorageSpace and AIBudsStorageInfoModel
 * @chinese TSStorageSpace 与 AIBudsStorageInfoModel 互转工具
 *
 * @discussion
 * [EN]: AIBuds reports usedSpaceInMB / freeSpaceInMB; TS-side uses bytes for
 *       total / available. Conversion is centralized in this category.
 * [CN]: AIBuds 侧字段为 MB 单位的 usedSpaceInMB / freeSpaceInMB，TS 侧为字节单位
 *       的 total / available。单位换算与字段映射统一收敛在此 Category。
 */
@interface TSStorageSpace (Buds)

/**
 * @brief Convert AIBudsStorageInfoModel to TSStorageSpace
 * @chinese 将 AIBudsStorageInfoModel 转换为 TSStorageSpace
 *
 * @param budsStorageInfo
 * EN: Storage info reported by the buds device (in MB)
 * CN: 耳机端上报的存储信息（MB 单位）
 *
 * @return
 * EN: TSStorageSpace instance with total = (used + free) * 1MB,
 *     available = free * 1MB; nil if budsStorageInfo is nil
 * CN: 转换得到的 TSStorageSpace；总空间 = (已用 + 剩余) × 1MB，
 *     可用空间 = 剩余 × 1MB；budsStorageInfo 为 nil 时返回 nil
 */
+ (nullable TSStorageSpace *)tsStorageSpaceFromBudsStorageInfo:(nullable AIBudsStorageInfoModel *)budsStorageInfo;

@end

NS_ASSUME_NONNULL_END
