//
//  TSMetaReminder.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/7/30.
//

#import "TSBusinessBase.h"
#import "PbSettingParam.pbobjc.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief 提醒操作完成回调
 * @chinese 提醒操作完成时的回调
 *
 * @param reminderList 提醒列表数据，成功时不为nil
 *        EN: Reminder list data, not nil when successful
 *        CN: 提醒列表数据，成功时不为nil
 *
 * @param error 错误信息，成功时为nil
 *        EN: Error information, nil when successful
 *        CN: 错误信息，成功时为nil
 */
typedef void(^TSRemindersCompletionBlock)(TSMetaRemindList * _Nullable reminderList, NSError * _Nullable error);

@interface TSMetaReminder : TSBusinessBase

/**
 * @brief Replace the time points of a reminder without changing its mode.
 * @chinese 替换提醒的时间点，不改变提醒模式。
 * @param timePoints Ordered minutes since midnight. Nil or empty clears the list. 按顺序排列的零点起分钟数，传 nil 或空数组清空。
 * @param item Reminder to update. 待更新的提醒项。
 */
+ (void)setTimePoints:(nullable NSArray<NSNumber *> *)timePoints forItem:(TSMetaRemindItem *)item;

/**
 * @brief Read the time points in device order.
 * @chinese 按设备返回的顺序读取提醒时间点。
 * @param item Reminder to read. 待读取的提醒项。
 * @return Minutes since midnight, including duplicates. 零点起的分钟数，保留重复值。
 */
+ (NSArray<NSNumber *> *)timePointsForItem:(TSMetaRemindItem *)item;

/**
 * @brief 获取提醒列表
 * @chinese 从设备获取当前设置的提醒列表
 *
 * @param completion 完成回调，返回提醒列表或错误信息
 *        EN: Completion callback with reminder list or error information
 *        CN: 完成回调，返回提醒列表或错误信息
 *
 * @discussion
 * EN: Retrieves the current reminder list from the connected device.
 *     The callback will return a RemindList object containing all configured reminders on success,
 *     or an error on failure.
 * CN: 从已连接的设备获取当前的提醒列表。
 *     成功时回调将返回包含所有已配置提醒的RemindList对象，失败时返回错误信息。
 */
+ (void)getRemindersCompletion:(TSRemindersCompletionBlock _Nullable)completion;

/**
 * @brief 设置提醒列表
 * @chinese 向设备设置提醒列表
 *
 * @param reminderList 要设置的提醒列表
 *        EN: Reminder list to be set
 *        CN: 要设置的提醒列表
 *
 * @param completion 完成回调，返回设置结果或错误信息
 *        EN: Completion callback with setting result or error information
 *        CN: 完成回调，返回设置结果或错误信息
 *
 * @discussion
 * EN: Sets the reminder list to the connected device.
 *     The device will replace existing reminders with the provided list.
 *     Use empty list to clear all reminders.
 * CN: 向已连接的设备设置提醒列表。
 *     设备将用提供的列表替换现有提醒。
 *     使用空列表可清除所有提醒。
 */
+ (void)setReminders:(TSMetaRemindList * _Nullable)reminderList completion:(TSMetaCompletionBlock _Nullable)completion;

/**
 * @brief Fetch the complete list using a frozen physical connection.
 * @chinese 使用冻结的物理连接读取完整列表。
 * @param context EN: Original connection, or nil for the current connection. CN: 原连接上下文，nil 使用当前连接。
 * @param completion EN: Complete list or error. CN: 完整列表或错误。
 */
+ (void)getRemindersWithContext:(nullable TSBleWriteContext *)context
                         completion:(nullable TSRemindersCompletionBlock)completion;

/**
 * @brief Replace the full list on the original physical connection.
 * @chinese 在原物理连接上替换完整列表。
 * @param list EN: Records to snapshot; nil clears the list. CN: 需要快照的记录，nil 表示清空。
 * @param context EN: Frozen target connection, or nil for current connection. CN: 冻结的目标连接，nil 使用当前连接。
 * @param completion EN: Device result or failure. CN: 设备执行结果或错误。
 */
+ (void)setReminders:(nullable TSMetaRemindList *)list
                    context:(nullable TSBleWriteContext *)context
                 completion:(nullable TSMetaCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
