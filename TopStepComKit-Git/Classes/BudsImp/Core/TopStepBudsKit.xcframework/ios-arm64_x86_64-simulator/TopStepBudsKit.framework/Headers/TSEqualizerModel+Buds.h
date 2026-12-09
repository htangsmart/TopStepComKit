//
//  TSEqualizerModel+Buds.h
//  TopStepBudsKit
//
//  Created by Claude on 2026/4/28.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Conversion utilities between TSEqualizerModel and AIBudsEQSettingModel
 * @chinese TSEqualizerModel 与 AIBudsEQSettingModel 互转工具
 */
@interface TSEqualizerModel (Buds)

/**
 * @brief Convert AIBudsEQSettingModel to TSEqualizerModel
 * @chinese 将 AIBudsEQSettingModel 转换为 TSEqualizerModel
 *
 * @param budsEQSetting
 * EN: AIBuds equalizer model reported by the device
 * CN: 设备上报的 AIBuds 均衡器模型
 *
 * @return
 * EN: Corresponding TSEqualizerModel instance, nil if input is nil
 * CN: 对应的 TSEqualizerModel 实例；输入为 nil 时返回 nil
 */
+ (nullable TSEqualizerModel *)tsEqualizerModelFromBudsEQSetting:(nullable AIBudsEQSettingModel *)budsEQSetting;

/**
 * @brief Convert AIBudsEQSettingModel list to TSEqualizerModel list
 * @chinese 将 AIBudsEQSettingModel 数组转换为 TSEqualizerModel 数组
 *
 * @param budsEQSettings
 * EN: AIBuds equalizer model list
 * CN: AIBuds 均衡器模型列表
 *
 * @return
 * EN: Converted TSEqualizerModel list
 * CN: 转换后的 TSEqualizerModel 列表
 */
+ (NSArray<TSEqualizerModel *> *)tsEqualizerModelsFromBudsEQSettings:(nullable NSArray<AIBudsEQSettingModel *> *)budsEQSettings;

/**
 * @brief Convert TSEqualizerModel to AIBudsEQSettingModel
 * @chinese 将 TSEqualizerModel 转换为 AIBudsEQSettingModel
 *
 * @param tsEqualizerModel
 * EN: Equalizer model to convert
 * CN: 需要转换的均衡器模型
 *
 * @param availableSettings
 * EN: Available equalizer settings reported by device, used to preserve original mode values when possible
 * CN: 设备上报的可用均衡器列表，用于尽量保留原始 mode 值
 *
 * @return
 * EN: Corresponding AIBudsEQSettingModel instance, nil if conversion is not possible
 * CN: 对应的 AIBudsEQSettingModel 实例；无法转换时返回 nil
 */
+ (nullable AIBudsEQSettingModel *)budsEQSettingFromTSEqualizerModel:(nullable TSEqualizerModel *)tsEqualizerModel
                                                   availableSettings:(nullable NSArray<AIBudsEQSettingModel *> *)availableSettings;

@end

NS_ASSUME_NONNULL_END
