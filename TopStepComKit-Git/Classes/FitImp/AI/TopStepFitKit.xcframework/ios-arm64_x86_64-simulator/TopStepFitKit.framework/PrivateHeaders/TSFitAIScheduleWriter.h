#import <TopStepInterfaceKit/TSDeviceAIScheduleIntegration.h>
@class TSFitAlarmTransactionCoordinator;

NS_ASSUME_NONNULL_BEGIN
/** @brief Return the real list capacity for this firmware.
 * @chinese 读取当前固件可容纳的记录数。
 * @param kind List type / 列表类型。 @return Maximum record count / 最大数量。
 */
FOUNDATION_EXPORT NSInteger TSFitAIScheduleCapacity(TSDeviceAIScheduleKind kind);
/** @brief Append to a device list using the same transaction as the App's alarm editor.
 * @chinese 使用与 App 闹钟入口相同的独占读改写事务，等设备回执后完成。
 * @param coordinator Device transaction owner / 设备事务队列。
 * @param kind Record type / 列表类型。 @param entries Dated records / 带日期的记录。
 * @param timeZone Interpretation time zone / 解析时区。
 * @param capacity Current maximum / 实际容量。 @param validation Live request check / 原请求校验。
 * @param completion Main-thread receipt / 主线程回执。
 */
FOUNDATION_EXPORT void TSFitAppendAIScheduleEntries(TSFitAlarmTransactionCoordinator *coordinator,
    TSDeviceAIScheduleKind kind, NSArray<NSDictionary<NSString *, id> *> *entries, NSTimeZone *timeZone,
    NSInteger (^capacity)(void), BOOL (^validation)(void), TSDeviceAICompletionBlock completion);
NS_ASSUME_NONNULL_END
