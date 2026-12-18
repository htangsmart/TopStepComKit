#import "TSGameRecordModel.h"
#import "TSDataSyncConfig.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Provider storage context for one game history request.
 * @chinese 一次游戏历史请求的内部存储上下文，固定身份和时间窗。
 */
@interface TSGameRecordHistory : NSObject
/** @brief User at the start of the request. @chinese 请求发起时的用户标识。 */
@property (nonatomic, copy, readonly, nullable) NSString *userID;
/** @brief Normalized device address for the request. @chinese 请求发起时的规范化设备地址。 */
@property (nonatomic, copy, readonly, nullable) NSString *macAddress;
/** @brief Inclusive Unix start. @chinese 起点（Unix 秒）。 */
@property (nonatomic, assign, readonly) NSTimeInterval startTime;
/** @brief Inclusive Unix end. @chinese 终点（Unix 秒）。 */
@property (nonatomic, assign, readonly) NSTimeInterval endTime;
/** @brief Capture request scope. @chinese 固定请求身份及时间。
 * @param userID User. @param macAddress Device. @param platform Provider. @param config Request.
 * @return A session-scoped store.
 */
- (instancetype)initWithUser:(nullable NSString *)userID macAddress:(nullable NSString *)macAddress
                    platform:(NSString *)platform config:(TSDataSyncConfig *)config;
/** @brief Check the active identity. @chinese 检查当前身份。
 * @param userID User. @param macAddress Device. @return Whether both match.
 */
- (BOOL)matchesUser:(nullable NSString *)userID macAddress:(nullable NSString *)macAddress;
/** @brief Save an entire batch. @chinese 保存一批带来源键的记录。
 * @param records Sessions. @param keys Stable source keys. @return Storage error, if any.
 */
- (nullable NSError *)saveRecords:(NSArray<TSGameRecordModel *> *)records sourceKeys:(NSArray<NSString *> *)keys;
/** @brief Convert ordered rows to individual game sessions.
 * @chinese 将已排序的记录转换为逐局游戏明细。
 * @param rows Ordered rows. 已排序的记录。
 * @return One model per row in the original order. 按原顺序返回逐局模型。
 */
+ (NSArray<TSGameRecordModel *> *)recordsFromRows:(NSArray<NSDictionary *> *)rows;
/** @brief Commit the incremental cursor after successful delivery. @chinese 成功交付后提交增量游标。 */
- (void)advanceAnchor;
/** @brief Storage key for the captured game cursor. @chinese 按固定身份取得游戏游标键。
 * @param userID User. @param macAddress Device. @param platform Provider.
 * @return Key, or nil for an incomplete identity.
 */
+ (nullable NSString *)anchorKeyForUser:(nullable NSString *)userID macAddress:(nullable NSString *)macAddress platform:(NSString *)platform;
/** @brief Clear a device cursor on unbind. @chinese 解绑时清除此身份的游戏游标。
 * @param userID User. @param macAddress Device. @param platform Provider.
 */
+ (void)clearAnchorForUser:(NSString *)userID macAddress:(NSString *)macAddress platform:(NSString *)platform;
@end
NS_ASSUME_NONNULL_END
