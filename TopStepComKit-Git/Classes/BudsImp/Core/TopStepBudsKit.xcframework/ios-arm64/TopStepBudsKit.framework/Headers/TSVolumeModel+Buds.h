//
//  TSVolumeModel+Buds.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2026/4/28.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Converts device-reported AIBudsVolumesInfoModel to TSVolumeModel
 * @chinese 将耳机上报的 AIBudsVolumesInfoModel 转换为 TSVolumeModel
 *
 * @discussion
 * [EN]: This category maps the device-reported volume fields to the SDK model.
 * [CN]: 此分类将耳机上报的音量字段映射到 SDK 模型。
 */
@interface TSVolumeModel (Buds)

/**
 * @brief Convert AIBudsVolumesInfoModel to TSVolumeModel
 * @chinese 将 AIBudsVolumesInfoModel 转换为 TSVolumeModel
 *
 * @param budsVolumeInfo
 * EN: AIBuds volume model reported by the device
 * CN: 设备上报的 AIBuds 音量模型
 *
 * @return
 * EN: Corresponding TSVolumeModel instance, nil if budsVolumeInfo is nil
 * CN: 对应的 TSVolumeModel 实例；当 budsVolumeInfo 为 nil 时返回 nil
 */
+ (nullable TSVolumeModel *)tsVolumeModelFromBudsVolumeInfo:(nullable AIBudsVolumesInfoModel *)budsVolumeInfo;

@end

NS_ASSUME_NONNULL_END
