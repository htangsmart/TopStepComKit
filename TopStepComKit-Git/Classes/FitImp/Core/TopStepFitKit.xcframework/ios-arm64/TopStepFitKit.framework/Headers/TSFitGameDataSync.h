#import <TopStepInterfaceKit/TSGameRecordHistory.h>
@class FitCloudManualSyncRecordObject;

NS_ASSUME_NONNULL_BEGIN

/** @brief Persist consumed FitCloud game batches. @chinese 接收并保存 FitCloud 整批同步附带的游戏。 */
@interface TSFitGameDataSync : TSGameRecordHistory
/** @brief Capability or batch error. @chinese 设备能力或批次失败原因。 */
@property (nonatomic, strong, nullable) NSError *gameError;
/** @brief Create a session for a request. @chinese 固定本次 Fit 设备能力和查询窗口。
 * @param config Request configuration. @return Game session.
 */
- (instancetype)initWithConfig:(TSDataSyncConfig *)config;
/** @brief Detect an owner change before consuming device data. @chinese 整批读取前确认身份未发生切换。
 * @return Whether the originally captured owner has changed.
 */
- (BOOL)hasOwnerChanged;
/** @brief Accept a successful vendor callback. @chinese 保存成功回调携带的游戏。
 * @param records Vendor records. @param userID Vendor callback owner when provided.
 */
- (void)acceptBatch:(nullable NSArray<FitCloudManualSyncRecordObject *> *)records vendorUser:(nullable NSString *)userID;
/** @brief Retry uncommitted batches with their original keys. @chinese 用原键重试未写入批次。 */
- (void)retryPendingBatches;
/** @brief Finish accepted writes and retain failed batches for a later request.
 * @chinese 完成当前写入，将仍未提交的批次保留到同身份的下次请求。
 */
- (void)finishAcceptedBatches;
/** @brief Query game sessions for the captured user, device and time range.
 * @chinese 按本次请求的用户、设备和时间范围查询逐局记录。
 * @param completion Receives ordered sessions or an error. 返回有序记录或错误。
 */
- (void)queryDataFromDBWithCompletion:(void (^)(NSArray<TSGameRecordModel *> *records, NSError * _Nullable error))completion;
@end

NS_ASSUME_NONNULL_END
