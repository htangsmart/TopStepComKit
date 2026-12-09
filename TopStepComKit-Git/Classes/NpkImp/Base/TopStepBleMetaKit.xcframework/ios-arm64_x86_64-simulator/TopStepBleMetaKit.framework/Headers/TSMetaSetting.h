//
//  TSMetaSetting.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/8/28.
//

#import "TSBusinessBase.h"
#import "PbConfigParam.pbobjc.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Decoded vibration configuration or an error.
 *  @chinese 震动配置解码结果或错误。
 *  @param config Valid levels / 有效档位信息。
 *  @param error Failure reason / 失败原因。 */
typedef void (^TSMetaVibrationConfigResult)(TSMetaVibrationConfig * _Nullable config, NSError * _Nullable error);

@interface TSMetaSetting : TSBusinessBase

/** @brief Read vibration levels from the bound device.
 *  @chinese 获取指定连接的震动档位信息。
 *  @param context Original physical connection / 原始物理连接。
 *  @param completion Decoded levels or failure / 档位信息或错误。 */
+ (void)getVibrationConfigWithContext:(TSBleWriteContext *)context completion:(TSMetaVibrationConfigResult)completion;

/** @brief Set the vibration level on the bound device.
 *  @chinese 设置指定连接的震动档位。
 *  @param level Zero-based level, zero selects mute / 从零起算的档位，零为静音。
 *  @param context Original physical connection / 原始物理连接。
 *  @param completion Device acknowledgement or failure / 设备应答结果。 */
+ (void)setVibrationLevel:(int32_t)level context:(TSBleWriteContext *)context completion:(TSMetaCompletionBlock)completion;

/** @brief Observe device-initiated vibration configuration changes.
 *  @chinese 注册设备主动上报的震动配置监听。
 *  @param handler Decoded configuration or failure / 更新的配置或错误。 */
+ (void)registerVibrationConfigDidChange:(TSMetaVibrationConfigResult)handler;

/** @brief Stop observing vibration configuration changes.
 *  @chinese 取消设备震动配置监听。 */
+ (void)unregisterVibrationConfigDidChange;

/**
 * @brief Set function configuration
 * @chinese 设置功能配置
 *
 * @param config 
 * EN: Function configuration message (e.g., flags bytes)
 * CN: 功能配置消息（如标志位字节）
 *
 * @param completion 
 * EN: Completion callback with success status and error information
 * CN: 完成回调，包含成功状态和错误信息
 */
+ (void)setFunctionConfig:(TSMetaFunctionModel *)config completion:(void(^)(BOOL isSuccess, NSError * _Nullable error))completion;

/**
 * @brief Get function configuration
 * @chinese 获取功能配置
 *
 * @param completion 
 * EN: Completion callback with function configuration and error
 * CN: 完成回调，包含功能配置与错误信息
 */
+ (void)getFunctionConfig:(void(^)(TSMetaFunctionModel * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief Set DND (Do Not Disturb) configuration
 * @chinese 设置勿扰模式配置
 *
 * @param config 
 * EN: DND configuration message containing enable state, mode, and time period
 * CN: 勿扰配置消息，包含启用状态、模式和时间段
 *
 * @param completion 
 * EN: Completion callback with success status and error information
 * CN: 完成回调，包含成功状态和错误信息
 */
+ (void)setDndConfig:(TSMetaDndModel *)config completion:(void(^)(BOOL isSuccess, NSError * _Nullable error))completion;

/**
 * @brief Get DND (Do Not Disturb) configuration
 * @chinese 获取勿扰模式配置
 *
 * @param completion 
 * EN: Completion callback with DND configuration and error
 * CN: 完成回调，包含勿扰配置与错误信息
 */
+ (void)getDndConfig:(void(^)(TSMetaDndModel * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief Register DND (Do Not Disturb) configuration change notification
 * @chinese 注册勿扰配置变化通知
 *
 * @param completion
 * EN: Completion callback with updated DND configuration and error
 * CN: 完成回调，返回变更后的勿扰配置与错误信息
 */
+ (void)registerDndConfigDidChange:(void(^)(TSMetaDndModel * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief Set raise to wake configuration
 * @chinese 设置抬腕亮屏配置
 *
 * @param config 
 * EN: Raise to wake configuration message containing enable state and time period
 * CN: 抬腕亮屏配置消息，包含启用状态和时间段
 *
 * @param completion 
 * EN: Completion callback with success status and error information
 * CN: 完成回调，包含成功状态和错误信息
 */
+ (void)setRaiseWakeupConfig:(TSMetaRaiseWakeupModel *)config completion:(void(^)(BOOL isSuccess, NSError * _Nullable error))completion;

/**
 * @brief Get raise to wake configuration
 * @chinese 获取抬腕亮屏配置
 *
 * @param completion 
 * EN: Completion callback with raise to wake configuration and error
 * CN: 完成回调，包含抬腕亮屏配置与错误信息
 */
+ (void)getRaiseWakeupConfig:(void(^)(TSMetaRaiseWakeupModel * _Nullable config, NSError * _Nullable error))completion;

/**
 * @brief Register raise to wake configuration change notification
 * @chinese 注册抬腕亮屏配置变化通知
 *
 * @param completion
 * EN: Completion callback with updated raise to wake configuration and error
 * CN: 完成回调，返回变更后的抬腕亮屏配置与错误信息
 */
+ (void)registerRaiseWakeupConfigDidChange:(void(^)(TSMetaRaiseWakeupModel * _Nullable config, NSError * _Nullable error))completion;

@end

NS_ASSUME_NONNULL_END


