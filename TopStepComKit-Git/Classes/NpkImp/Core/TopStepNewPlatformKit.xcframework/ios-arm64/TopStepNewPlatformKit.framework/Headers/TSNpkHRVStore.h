#import <TopStepBleMetaKit/TopStepBleMetaKit.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
@class TSNpkSyncContext;

NS_ASSUME_NONNULL_BEGIN
/** @brief Maps device-day snapshots to HRV history. @chinese 保存并查询设备的 HRV 日快照。 */
@interface TSNpkHRVStore : NSObject
/** @brief Commit a batch of HRV days atomically. @chinese 原子写入本批 HRV 日包。
 * @param days Decoded snapshots / 日包。 @param context Owner / 会话。
 * @param latest Latest stored Unix timestamp / 已保存的最晚 Unix 时间。 @return Storage or format error / 存储或格式错误。
 */
+ (nullable NSError *)saveDays:(NSArray<TSMetaHRVDay *> *)days context:(TSNpkSyncContext *)context latest:(NSTimeInterval * _Nullable)latest;
/** @brief Read HRV values for an inclusive interval. @chinese 查询闭区间内的 HRV 数据。
 * @param context Owner and granularity / 归属和粒度。 @param start Unix seconds / 开始时间。
 * @param end Unix seconds / 结束时间。 @param error Query failure / 查询错误。 @return Raw or daily models / 明细或日模型。
 */
+ (nullable NSArray *)queryContext:(TSNpkSyncContext *)context start:(NSTimeInterval)start end:(NSTimeInterval)end error:(NSError **)error;
@end
NS_ASSUME_NONNULL_END
