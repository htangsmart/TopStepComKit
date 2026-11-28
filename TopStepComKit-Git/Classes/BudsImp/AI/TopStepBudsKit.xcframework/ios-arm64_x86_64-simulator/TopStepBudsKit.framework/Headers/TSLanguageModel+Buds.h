//
//  TSLanguageModel+Buds.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/27.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Conversion utilities between TSLanguageModel and AIBudsDeviceLanguage
 * @chinese TSLanguageModel 与 AIBudsDeviceLanguage 互转工具
 *
 * @discussion
 * [EN]: All language conversion logic between the SDK-facing TSLanguageModel
 *       and the buds-side AIBudsDeviceLanguage enum lives in this category,
 *       so business code (TSBudsLanguage) does not have to deal with the
 *       enum mapping itself.
 * [CN]: SDK 对外的 TSLanguageModel 与耳机底层 AIBudsDeviceLanguage 枚举之间的
 *       所有转换逻辑统一收敛在该 Category 内，业务层（TSBudsLanguage）只需调用
 *       转换方法，不用关心具体枚举映射。
 */
@interface TSLanguageModel (Buds)

/**
 * @brief Convert TSLanguageModel to AIBudsDeviceLanguage
 * @chinese 将 TSLanguageModel 转换为 AIBudsDeviceLanguage
 *
 * @param tsModel
 * EN: TSLanguageModel object to be converted
 * CN: 需要转换的 TSLanguageModel 对象
 *
 * @return
 * EN: Corresponding AIBudsDeviceLanguage value, returns AIBudsDeviceLanguageUnknown
 *     if tsModel is nil or its type is not supported by the buds device
 * CN: 对应的 AIBudsDeviceLanguage 值；当 tsModel 为 nil 或耳机不支持该类型时
 *     返回 AIBudsDeviceLanguageUnknown
 */
+ (AIBudsDeviceLanguage)budsLanguageFromTSLanguageModel:(nullable TSLanguageModel *)tsModel NS_SWIFT_NAME(budsLanguage(from:));

/**
 * @brief Convert AIBudsDeviceLanguage to TSLanguageModel
 * @chinese 将 AIBudsDeviceLanguage 转换为 TSLanguageModel
 *
 * @param budsLanguage
 * EN: AIBudsDeviceLanguage enum value reported by the device
 * CN: 设备上报的 AIBudsDeviceLanguage 枚举值
 *
 * @return
 * EN: Corresponding TSLanguageModel instance, nil if the value cannot be mapped
 * CN: 对应的 TSLanguageModel 实例；无法映射时返回 nil
 */
+ (nullable TSLanguageModel *)tsLanguageModelFromBudsLanguage:(AIBudsDeviceLanguage)budsLanguage NS_SWIFT_NAME(tsLanguageModel(fromBudsLanguage:));

/**
 * @brief Convert array of AIBudsDeviceLanguage raw values to TSLanguageModel array
 * @chinese 将 AIBudsDeviceLanguage 原始值数组转换为 TSLanguageModel 数组
 *
 * @param rawValues
 * EN: Array of NSNumber wrapping AIBudsDeviceLanguage raw values, as exposed
 *     by AIBudsDeviceInfoAPI.supportedLanguages
 * CN: 包含 AIBudsDeviceLanguage 原始值的 NSNumber 数组，对应
 *     AIBudsDeviceInfoAPI.supportedLanguages 的返回结构
 *
 * @return
 * EN: Array of TSLanguageModel objects, items that cannot be mapped are dropped;
 *     returns empty array if rawValues is nil or empty
 * CN: 转换得到的 TSLanguageModel 数组，无法映射的元素会被丢弃；
 *     当 rawValues 为 nil 或为空时返回空数组
 */
+ (NSArray<TSLanguageModel *> *)tsLanguageModelsFromBudsRawValues:(nullable NSArray<NSNumber *> *)rawValues NS_SWIFT_NAME(tsLanguageModels(fromBudsRawValues:));

@end

NS_ASSUME_NONNULL_END
