#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Scheduled records written by a device integration.
 * @chinese 设备可接受的定时记录。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIScheduleKind) {
    TSDeviceAIScheduleKindAlarm,
    TSDeviceAIScheduleKindItinerary,
};

/** @brief Native schedule execution for SDK integrations.
 * @chinese SDK 间使用的设备定时命令接口，使用原设备事务与实际写入回执。
 */
@protocol TSDeviceAIScheduleProviding <NSObject>
/** @brief Check this device's ability to append entries of the given kind.
 * @chinese 检查当前设备是否可追加指定类型的记录。
 * @param kind Schedule kind / 记录类型。
 * @return Whether the device can represent it / 设备能否表达该类型。
 */
- (BOOL)ts_supportsScheduleKind:(TSDeviceAIScheduleKind)kind;
/** @brief Append dated entries without replacing existing records.
 * @chinese 在原连接追加已解析的绝对日期与文本，保留设备已有记录。
 * @param entries Entries with NSDate date and NSString content / 含 date 日期和 content 文本的记录。
 * @param kind Schedule kind / 记录类型。
 * @param timeZone Original interpretation time zone / 原指令的解析时区。
 * @param validation Recheck ownership on the main thread before writing / 写入前在主线程复核任务归属。
 * @param completion Single main-thread device receipt / 主线程一次设备回执。
 */
- (void)ts_appendScheduleEntries:(NSArray<NSDictionary<NSString *, id> *> *)entries
                            kind:(TSDeviceAIScheduleKind)kind
                        timeZone:(NSTimeZone *)timeZone
                      validation:(BOOL (^)(void))validation
                      completion:(TSDeviceAICompletionBlock)completion;
@end

NS_ASSUME_NONNULL_END
