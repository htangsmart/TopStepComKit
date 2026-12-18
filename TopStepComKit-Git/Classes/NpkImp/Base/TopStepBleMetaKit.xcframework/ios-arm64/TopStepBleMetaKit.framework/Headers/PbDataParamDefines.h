//
//  PbDataParamDefines.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2026/2/6.
//

#ifndef PbDataParamDefines_h
#define PbDataParamDefines_h

// MARK: - 活动数据相关宏定义
// Activity related macro definitions

/** 活动数据步数数组最大数量 */
#define kActivityStepsCount 48

/** 活动数据卡路里数组最大数量 */
#define kActivityCaloriesCount 48

/** 活动数据距离数组最大数量 */
#define kActivityDistanceCount 48

/** 活动数据时长数组最大数量 */
#define kActivityDurationCount 48

/** 活动数据运动时长数组最大数量 */
#define kActivitySportDurationCount 48

/** 活动数据活动次数数组最大数量 */
#define kActivityNumberCount 48

// MARK: - 心率数据相关宏定义
// Heart rate related macro definitions

/** 心率手动数据最大数量 */
#define kHeartRateManualDataCount 200

/** 心率自动数据最大字节数 */
#define kHeartRateAutoDataSize 288

/** 心率静息数据最大数量 */
#define kHeartRateRestingDataCount 10

/** 心率最大最小值数据最大数量 */
#define kHeartRateMaxMinDataCount 2

/** HRV 日包的自动槽数和时间极值条数上限。 */
#define kHRVAutoDataSize 288
#define kHRVMaxMinDataCount 2

// MARK: - 压力数据相关宏定义
// Stress related macro definitions

/** 压力手动数据最大数量 */
#define kStressManualDataCount 200

/** 压力自动数据最大字节数 */
#define kStressAutoDataSize 288

/** 压力最大最小值数据最大数量 */
#define kStressMaxMinDataCount 2

// MARK: - 血氧数据相关宏定义
// Blood oxygen related macro definitions

/** 血氧手动数据最大数量 */
#define kBloodOxygenManualDataCount 200

/** 血氧自动数据最大字节数 */
#define kBloodOxygenAutoDataSize 288

/** 血氧最大最小值数据最大数量 */
#define kBloodOxygenMaxMinDataCount 2

// MARK: - 血压数据相关宏定义
// Blood pressure related macro definitions

/** 血压手动数据最大数量 */
#define kBloodPressureManualDataCount 200

/** 血压自动数据最大字节数 */
#define kBloodPressureAutoDataSize 576

/** 血压最大最小值数据最大数量 */
#define kBloodPressureMaxMinDataCount 2

// MARK: - 睡眠数据相关宏定义
// Sleep related macro definitions

/** 睡眠数据项最大数量 */
#define kSleepItemsCount 100

// MARK: - 运动数据相关宏定义
// Sport related macro definitions

/** 有序运动显示项 ID 列表的最大字节数 */
#define kSportDisplayConfigsSize 48

/** 运动记录详情文件名最大长度 */
#define kSportFileDetailLength 31

#endif /* PbDataParamDefines_h */
