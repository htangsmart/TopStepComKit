//
//  TSMetaMonitor.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/9/3.
//

#import "TSBusinessBase.h"
#import "PbConfigParam.pbobjc.h"

@class TSMetaHeartRateAlarm;

NS_ASSUME_NONNULL_BEGIN

typedef void(^TSMetaHeartRateConfigCompletion)(TSMetaHeartRateConfig * _Nullable config, NSError * _Nullable error);
typedef void(^TSMetaBloodPressureConfigCompletion)(TSMetaBloodPressureConfig * _Nullable config, NSError * _Nullable error);
typedef void(^TSMetaBloodOxygenConfigCompletion)(TSMetaBloodOxygenConfig * _Nullable config, NSError * _Nullable error);
typedef void(^TSMetaStressConfigCompletion)(TSMetaStressConfig * _Nullable config, NSError * _Nullable error);

typedef void(^TSMetaHRVConfigCompletion)(TSMetaHRVConfig * _Nullable config, NSError * _Nullable error);

@interface TSMetaMonitor : TSBusinessBase

/** @brief Read HRV settings for a connection. @chinese 获取指定连接的 HRV 配置。
 * @param generation Original connection / 原连接代次。 @param completion Result / 结果。 */
+ (void)fetchHRVConfigForGeneration:(NSUInteger)generation completion:(TSMetaHRVConfigCompletion)completion;
/** @brief Write complete HRV settings for a connection. @chinese 向原连接写入完整 HRV 配置。
 * @param config Settings / 配置。 @param generation Original connection / 原连接代次。 @param completion Result / 结果。 */
+ (void)pushHRVConfig:(TSMetaHRVConfig *)config generation:(NSUInteger)generation completion:(TSMetaCompletionBlock)completion;
/** @brief Observe settings notifications. @chinese 注册表端配置通知。 @param completion Updated settings / 最新配置。 */
+ (void)registerHRVConfigDidChanged:(TSMetaHRVConfigCompletion)completion;
/** @brief Stop observing settings. @chinese 取消 HRV 配置通知。 */
+ (void)unregisterHRVConfigDidChanged;

/**
 * @brief 获取心率监测配置信息
 * @chinese 获取心率监测配置信息
 *
 * @param completion
 * [EN]: Completion callback returning heart rate monitor config and error info.
 * [CN]: 完成回调，返回心率监测配置与错误信息。
 *
 * @discussion
 * [EN]: Reads the device-side heart rate monitoring configuration, including
 *       base monitor (enable/start/end/interval), exercise and resting alarms,
 *       and max HR threshold if supported.
 * [CN]: 读取设备端的心率监测配置，包括基础监测（开关/开始/结束/间隔）、
 *       运动与静息报警、以及最大心率阈值（若设备支持）。
 *
 * @note
 * [EN]: The returned fields depend on device capability and firmware version.
 * [CN]: 返回字段取决于设备能力与固件版本。
 */
+ (void)fetchHeartRateConfigWithCompletion:(nullable TSMetaHeartRateConfigCompletion)completion;

/**
 * @brief 推送心率监测配置信息
 * @chinese 推送心率监测配置信息
 *
 * @param config
 * [EN]: Heart rate monitor configuration to push to the device.
 * [CN]: 要推送到设备的心率监测配置。
 *
 * @param completion
 * [EN]: Completion callback indicating whether the operation succeeded and error info.
 * [CN]: 完成回调，指示操作是否成功与错误信息。
 */
+ (void)pushHeartRateConfig:(TSMetaHeartRateConfig *)config
                 completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Register heart rate configuration change notification
 * @chinese 注册心率监测配置变化通知
 *
 * @param completion
 * [EN]: Completion callback returning updated heart rate config and error info.
 * [CN]: 完成回调，返回变更后的心率监测配置与错误信息。
 */
+ (void)registerHeartRateConfigDidChanged:(void(^)(TSMetaHeartRateConfig * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief Observe heart rate alarms reported by the device on the main queue.
 * @chinese 在主队列接收设备主动上报的心率报警。
 * @param completion Parsed alarm or receive error / 解析后的报警或接收错误。
 * @return Identifier for removing this observation / 用于移除此监听的标识。
 */
+ (NSString *)observeHeartRateAlarms:(void (^)(TSMetaHeartRateAlarm * _Nullable alarm, NSError * _Nullable error))completion;

/**
 * @brief Remove one heart rate alarm observer.
 * @chinese 移除指定的心率报警监听。
 * @param identifier Identifier returned by observeHeartRateAlarms: / 注册时返回的监听标识。
 */
+ (void)removeHeartRateAlarmObserver:(NSString *)identifier;

/**
 * @brief 获取血压监测配置信息
 * @chinese 获取血压监测配置信息
 *
 * @param completion
 * [EN]: Completion callback returning blood pressure monitor config and error info.
 * [CN]: 完成回调，返回血压监测配置与错误信息。
 */
+ (void)fetchBloodPressureConfigWithCompletion:(nullable TSMetaBloodPressureConfigCompletion)completion;

/**
 * @brief 推送血压监测配置信息
 * @chinese 推送血压监测配置信息
 *
 * @param config
 * [EN]: Blood pressure monitor configuration to push to the device.
 * [CN]: 要推送到设备的血压监测配置。
 *
 * @param completion
 * [EN]: Completion callback indicating whether the operation succeeded and error info.
 * [CN]: 完成回调，指示操作是否成功与错误信息。
 */
+ (void)pushBloodPressureConfig:(TSMetaBloodPressureConfig *)config
                    completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Register blood pressure configuration change notification
 * @chinese 注册血压监测配置变化通知
 *
 * @param completion
 * [EN]: Completion callback returning updated blood pressure config and error info.
 * [CN]: 完成回调，返回变更后的血压监测配置与错误信息。
 */
+ (void)registerBloodPressureConfigDidChanged:(void(^)(TSMetaBloodPressureConfig * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief 获取血氧监测配置信息
 * @chinese 获取血氧监测配置信息
 *
 * @param completion
 * [EN]: Completion callback returning blood oxygen monitor config and error info.
 * [CN]: 完成回调，返回血氧监测配置与错误信息。
 */
+ (void)fetchBloodOxygenConfigWithCompletion:(nullable TSMetaBloodOxygenConfigCompletion)completion;

/**
 * @brief 推送血氧监测配置信息
 * @chinese 推送血氧监测配置信息
 *
 * @param config
 * [EN]: Blood oxygen monitor configuration to push to the device.
 * [CN]: 要推送到设备的血氧监测配置。
 *
 * @param completion
 * [EN]: Completion callback indicating whether the operation succeeded and error info.
 * [CN]: 完成回调，指示操作是否成功与错误信息。
 */
+ (void)pushBloodOxygenConfig:(TSMetaBloodOxygenConfig *)config
                   completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Register blood oxygen configuration change notification
 * @chinese 注册血氧监测配置变化通知
 *
 * @param completion
 * [EN]: Completion callback returning updated blood oxygen config and error info.
 * [CN]: 完成回调，返回变更后的血氧监测配置与错误信息。
 */
+ (void)registerBloodOxygenConfigDidChanged:(void(^)(TSMetaBloodOxygenConfig * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief 获取压力监测配置信息
 * @chinese 获取压力监测配置信息
 *
 * @param completion
 * [EN]: Completion callback returning stress monitor config and error info.
 * [CN]: 完成回调，返回压力监测配置与错误信息。
 */
+ (void)fetchStressConfigWithCompletion:(nullable TSMetaStressConfigCompletion)completion;

/**
 * @brief 推送压力监测配置信息
 * @chinese 推送压力监测配置信息
 *
 * @param config
 * [EN]: Stress monitor configuration to push to the device.
 * [CN]: 要推送到设备的压力监测配置。
 *
 * @param completion
 * [EN]: Completion callback indicating whether the operation succeeded and error info.
 * [CN]: 完成回调，指示操作是否成功与错误信息。
 */
+ (void)pushStressConfig:(TSMetaStressConfig *)config
              completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Register stress configuration change notification
 * @chinese 注册压力监测配置变化通知
 *
 * @param completion
 * [EN]: Completion callback returning updated stress config and error info.
 * [CN]: 完成回调，返回变更后的压力监测配置与错误信息。
 */
+ (void)registerStressConfigDidChanged:(void(^)(TSMetaStressConfig * _Nullable config, NSError * _Nullable error))completion;

@end

NS_ASSUME_NONNULL_END
