#import <TopStepInterfaceKit/TSSportGPSItem.h>

@class FitCloudGPSRecordObject;

NS_ASSUME_NONNULL_BEGIN

@interface TSSportGPSItem (Fit)

/**
 * @brief Convert the samples of a FitCloud GPS record to database rows.
 * @chinese 将 GPS 记录的有效采样点转换为入库字典。
 * @param record GPS 记录
 * @param sportID 配对运动的本地标识
 * @param userID 本轮同步的用户标识
 * @param macAddress 本轮同步的设备地址
 * @return 带本地运动标识的采样点数组
 */
+ (NSArray<NSDictionary *> *)gpsRowsFromRecord:(FitCloudGPSRecordObject *)record
                                       sportID:(NSNumber *)sportID
                                        userID:(NSString *)userID
                                    macAddress:(NSString *)macAddress;

/**
 * @brief Convert ordered GPS rows to workout samples.
 * @chinese 将按采样顺序排列的数据库记录转换为轨迹点。
 * @param rows 同一场运动的 GPS 行
 * @return 公共轨迹点数组
 */
+ (NSArray<TSSportGPSItem *> *)gpsItemsFromRows:(NSArray<NSDictionary *> *)rows;

@end

NS_ASSUME_NONNULL_END
