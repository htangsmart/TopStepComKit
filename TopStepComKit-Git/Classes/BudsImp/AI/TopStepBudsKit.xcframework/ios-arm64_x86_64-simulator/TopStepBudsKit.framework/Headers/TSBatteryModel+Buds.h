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
 * @brief Identify a split-battery glasses report before filtering invalid readings.
 * @chinese 根据原始部件识别双电池眼镜，读数无效时也保留设备类型。
 *
 * @param statusModel
 * EN: Battery status reported by the device.
 * CN: 设备上报的电量状态。
 *
 * @return
 * EN: YES if either glasses temple is present.
 * CN: 包含任一镜腿部件时返回 YES。
 */
+ (BOOL)hasTempleBatteriesInBudsStatus:(nullable AIBudsBatteryStatusModel *)statusModel;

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
 * EN: Dual-battery glasses return the temple with the lowest valid level (left on ties).
 *     Other devices return the first valid part in the order below. Returns nil if none is valid.
 * CN: 双电池眼镜返回有效电量较低的镜腿，相同电量优先左侧。
 *     其他设备按下方部件顺序返回首个有效读数，无有效读数时返回 nil。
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
 * EN: Valid temples in left-to-right order for dual-battery glasses. Other devices use
 *     left earbud, right earbud, case, glasses body, main speaker, side speaker,
 *     headphones, then main device.
 *     Returns an empty array if no reading is valid.
 * CN: 双电池眼镜按左、右镜腿返回有效读数，其他设备按左耳、右耳、充电仓、
 *     眼镜本体、主扬声器、副扬声器、头戴耳机、主设备排列。无有效读数时返回空数组。
 */
+ (NSArray<TSBatteryModel *> *)modelsWithBudsBatteryStatus:(nullable AIBudsBatteryStatusModel *)statusModel;

@end

NS_ASSUME_NONNULL_END
