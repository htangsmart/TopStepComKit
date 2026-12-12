//
//  TSBatteryModel+Buds.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/5/8.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSBatteryModel (Buds)

/**
 * @brief Convert AIBudsBatteryStatusModel to TSBatteryModel for the specified component
 * @chinese 将 AIBudsBatteryStatusModel 中指定组件的电池信息转换为 TSBatteryModel
 *
 * @param statusModel
 * EN: The battery status model returned by AIBuds SDK, containing all battery units
 * CN: AIBuds SDK 返回的电池状态模型，包含所有电池单元信息
 *
 * @param component
 * EN: The target battery component (e.g. left earbud, right earbud, charging case)
 * CN: 目标电池组件（如左耳、右耳、充电仓等）
 *
 * @return
 * EN: A new TSBatteryModel instance, or nil if the component is absent or input is invalid
 * CN: 转换后的 TSBatteryModel 实例；输入无效或组件不存在时返回 nil
 */
+ (nullable instancetype)modelWithBudsBatteryStatus:(nullable AIBudsBatteryStatusModel *)statusModel
                                          component:(AIBudsBatteryComponent)component;

/**
 * @brief Pick a representative battery model for the device overview
 * @chinese 选取设备总览展示用的代表电池模型
 *
 * @param statusModel
 * EN: The battery status model returned by AIBuds SDK
 * CN: AIBuds SDK 返回的电池状态模型
 *
 * @return
 * EN: For dual-battery glasses, the available temple with the lowest percentage.
 *     For other devices, the first available part in priority order. Returns nil if none is available.
 * CN: 双电池眼镜返回可用镜腿中电量较低的一侧，其他设备按优先级返回第一个可用部件。
 *     没有可用读数时返回 nil。
 */
+ (nullable instancetype)representativeModelWithBudsBatteryStatus:(nullable AIBudsBatteryStatusModel *)statusModel;

/**
 * @brief Convert all available parts to TSBatteryModel array
 * @chinese 将所有可用部件转换为 TSBatteryModel 数组
 *
 * @param statusModel
 * EN: The battery status model returned by AIBuds SDK
 * CN: AIBuds SDK 返回的电池状态模型
 *
 * @return
 * EN: Array of battery models for every available part, ordered by priority
 *     (left earbud, right earbud, case, glass, main speaker, side speaker, headphones, main device,
 *     left glasses temple, right glasses temple).
 *     Empty array if statusModel is nil or no part is available.
 * CN: 所有可用部件对应的电池模型数组，顺序与优先级一致（左耳 -> 右耳 -> 充电仓
 *     -> 眼镜本体 -> 主扬声器 -> 副扬声器 -> 头戴耳机 -> 主设备 -> 左镜腿 -> 右镜腿）。
 *     statusModel 为空或无可用部件时返回空数组。
 */
+ (NSArray<TSBatteryModel *> *)modelsWithBudsBatteryStatus:(nullable AIBudsBatteryStatusModel *)statusModel;

@end

NS_ASSUME_NONNULL_END
