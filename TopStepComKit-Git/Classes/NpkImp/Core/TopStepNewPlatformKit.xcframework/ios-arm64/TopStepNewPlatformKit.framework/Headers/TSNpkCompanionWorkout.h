//
//  TSNpkCompanionWorkout.h
//  TopStepNewPlatformKit
//

#import "TSNpkKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief NPK companion workout adapter @chinese NPK 互联运动适配器 */
@interface TSNpkCompanionWorkout : TSNpkKitBase <TSCompanionWorkoutInterface>

/**
 * @brief Read the maximum linked workout duration advertised by the device.
 * @chinese 读取设备声明的互联运动时长上限。
 * @return Minutes, defaulting to 360 if unspecified. 时长上限（分钟），未指定时为 360。
 */
- (NSInteger)sportLinkMaxMinutes;

/**
 * @brief Query the ordered display item IDs for a workout, even when idle.
 * @chinese 按运动类型查询实时显示项 ID 序列，空闲时也可查询。
 * @param workoutType Unified sport type. 统一运动类型。
 * @param completion Main-thread result, one byte per ID, or an error. 主线程返回每字节一个 ID 的数据或错误。
 * @return No return value. 无返回值。
 */
- (void)fetchDisplayConfigsForWorkoutType:(TSSportTypeEnum)workoutType
                              completion:(void (^)(NSData * _Nullable displayConfigs, NSError * _Nullable error))completion;

@end

NS_ASSUME_NONNULL_END
