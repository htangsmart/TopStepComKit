#import "TSFitBaseDataSync.h"

@class TSFitSyncRawResult;

NS_ASSUME_NONNULL_BEGIN

@interface TSFitSportDataSync : TSFitBaseDataSync

/**
 * @brief Insert the workouts and GPS records returned together by the device.
 * @chinese 将设备一起返回的运动与 GPS 配对入库。
 * @param records 本轮的运动主记录和 GPS 记录
 * @param rawResult 本轮固定的用户和设备信息
 * @param completion 入库结果
 */
+ (void)insertDataIntoDBWithRecords:(NSArray<FitCloudManualSyncRecordObject *> *)records
                          rawResult:(nullable TSFitSyncRawResult *)rawResult
                         completion:(void (^)(BOOL succeed, NSError * _Nullable error))completion;

@end

NS_ASSUME_NONNULL_END
