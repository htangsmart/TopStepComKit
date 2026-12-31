#import "TSAIKitAudioRecordAdapter.h"
#import "TSAITaskContract.h"

NS_ASSUME_NONNULL_BEGIN

@class TSAIAudioRecordInputReadiness;

/** @brief Internal handoff after issuance. @chinese 首发登记后的内部交接。 */
@interface TSAIKitAudioRecordAdapter (RecordingHandoff)
/** @brief Publish the original request only once. @chinese 只交接一次设备首发的原请求。
 * @param request Original request / 设备首发请求
 * @return Whether the handoff was registered / 是否已登记交接
 */
- (BOOL)publishRecordingRequest:(TSAIStartRequest *)request;
@end

/** @brief One registered recording. @chinese 一次录音与原事务的本地绑定。 */
@interface TSAIRecordingOperation : NSObject
/** @brief Original token. @chinese 首发操作。 */
@property (nonatomic, strong, readonly) id<TSAITransaction> transaction;
/** @brief Original request, including ID-only devices. @chinese 含仅凭证号路径的原请求。 */
@property (nonatomic, strong, nullable) TSAIStartRequest *request;
/** @brief Provider identity. @chinese 本地采音身份。 */
@property (nonatomic, strong, readonly) TSAIAudioRecordInputReadiness *readiness;
/** @brief Observation on the ledger. @chinese 原事务订阅。 */
@property (nonatomic, strong, nullable) id<TSDeviceAISubscription> observation;
/** @brief Original event subscriber. @chinese 原事务登记时的事件订阅，撤销后不转投新订阅。 */
@property (nonatomic, weak, nullable) id<TSDeviceAISubscription> eventSubscription;
/** @brief Last event forwarded. @chinese 已交给原事件流的最新修订。 */
@property (nonatomic, assign) NSUInteger forwardedRevision;
/** @brief Registered before start. @chinese 已获取唯一启动登记。 */
@property (nonatomic, assign) BOOL prepared;
/** @brief Original attempt submitted. @chinese 原任务发起过启动。 */
@property (nonatomic, assign) BOOL submitted;
/** @brief Stop owner acquired. @chinese 已取得本次停止责任。 */
@property (nonatomic, assign) BOOL stopping;
/** @brief Stop deadline. @chinese 首次停录的单调截止，重复停止不得延长。 */
@property (nonatomic, assign) NSTimeInterval stopDeadline;
/** @brief Local recording has finished. @chinese 已收到原录音的本地终态。 */
@property (nonatomic, assign) BOOL providerEnded;
/** @brief First local failure. @chinese 原录音本地终止的首个错误。 */
@property (nonatomic, strong, nullable) NSError *providerError;
/** @brief Original stop replies. @chinese 仅本任务等待者。 */
@property (nonatomic, strong, readonly) NSMutableArray<TSAITransactionReply> *waiters;
/** @brief Bind a transaction. @chinese 在跨队列前绑定原操作。
 * @param transaction Original ledger token / 事务原凭证
 * @return Local binding / 本地绑定
 */
- (instancetype)initWithTransaction:(id<TSAITransaction>)transaction;
/** @brief Validate identity before claim. @chinese 领取前核验来源与设备原请求。
 * @param config Immutable configuration snapshot / 本次配置副本
 * @return YES if every expected field matches / 预期完整一致才允许
 */
- (BOOL)matchesConfiguration:(TSAIAudioRecordConfig *)config;
/** @brief Redact device ownership. @chinese 构造不带设备和事务凭据的服务配置。
 * @param config Original config / 原始配置
 * @return Business values only / 仅业务值
 */
+ (TSAIAudioRecordConfig *)providerConfiguration:(TSAIAudioRecordConfig *)config;
@end

NS_ASSUME_NONNULL_END
