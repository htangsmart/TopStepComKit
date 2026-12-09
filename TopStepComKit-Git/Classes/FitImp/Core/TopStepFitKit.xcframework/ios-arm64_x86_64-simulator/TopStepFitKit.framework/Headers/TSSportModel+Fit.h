//
//  TSSportModel+Fit.h
//  TopStepFitKit
//
//  Created by 磐石 on 2025/3/2.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <FitCloudKit/FitCloudKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSSportModel (Fit)

/**
 * @brief Prepare the rows of a single workout sync.
 * @chinese 按厂商键将同轮 GPS 点配到运动，生成四张表各自的入库数据。
 * @param records 同轮收到的运动和轨迹
 * @param userID 用户标识
 * @param macAddress 设备地址
 * @param userAge 计算运动心率区间的年龄
 * @return 以表名为键的入库字典，运动主记录无效时返回 nil
 */
+ (nullable NSDictionary<NSString *, NSArray<NSDictionary *> *> *)sportRowsFromRecords:(NSArray<FitCloudManualSyncRecordObject *> *)records
                                                                                userID:(NSString *)userID
                                                                            macAddress:(NSString *)macAddress
                                                                               userAge:(NSInteger)userAge;

/**
 * @brief Assemble workouts from ordered database rows.
 * @chinese 按 sportID 将运动摘要、明细、心率和轨迹组装为公共运动模型。
 * @param rowsByTable 限定同一用户和设备的各表查询结果
 * @return 依摘要顺序排列的运动
 */
+ (NSArray<TSSportModel *> *)sportsFromRowsByTable:(NSDictionary<NSString *, NSArray *> *)rowsByTable;

/**
 * @brief Convert a workout with the identity captured for this sync.
 * @chinese 使用同步开始时的身份和年龄转换运动摘要、明细和心率。
 * @param sportRecord 运动记录
 * @param userID 用户标识
 * @param macAddress 设备地址
 * @param userAge 用于计算心率区间的年龄
 * @param completion 运动摘要、明细和心率字典
 */
+ (void)sportDictWithSportRecord:(FitCloudSportsRecordObject *)sportRecord
                          userID:(NSString *)userID
                      macAddress:(NSString *)macAddress
                         userAge:(NSInteger)userAge
                      completion:(void (^)(NSDictionary * _Nullable, NSArray<NSDictionary *> * _Nullable, NSArray<NSDictionary *> * _Nullable))completion;

+ (void)sportDictWithFitCloudManualSyncRecord:(FitCloudManualSyncRecordObject *)record
                                   completion:(void (^)(NSDictionary * _Nullable sportDict, NSArray<NSDictionary *> * _Nullable sportItemArray, NSArray<NSDictionary *> * _Nullable sportHrItemArray))completion;


/**
 * @brief Create a test FitCloudSportsRecordObject
 * @chinese 创建一个测试用的FitCloudSportsRecordObject对象
 *
 * @return 
 * EN: A FitCloudSportsRecordObject instance with test data
 * CN: 包含测试数据的FitCloudSportsRecordObject实例
 */
+ (FitCloudSportsRecordObject *)tempTestModel;

@end

NS_ASSUME_NONNULL_END
