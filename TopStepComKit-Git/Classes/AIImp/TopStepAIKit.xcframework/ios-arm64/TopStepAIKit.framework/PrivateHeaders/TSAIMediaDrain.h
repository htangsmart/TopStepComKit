#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>
#import "TSAITransactionStore.h"
#import "TSAITaskContract.h"

@class TSAIContext, TSAITTSConfig;
NS_ASSUME_NONNULL_BEGIN
/** @brief One exact translation operation and its physical write scope.
 * @chinese 仅原翻译事务持有本次设备写入范围。 */
@interface TSAIMediaDrain : NSObject <TSAIMediaTransactionService>
/** @brief Advance only a live original translation to Provider submission.
 * @chinese 仅原翻译在未撤销时可提交服务。
 * @param request Exact request / 原请求
 * @param store Owning store / 原表
 * @return Active operation or nil / 原操作或空 */
+ (nullable id<TSAITransaction>)beginProviderForRequest:(TSAIStartRequest *)request store:(TSAITransactionStore *)store;
/** @brief Record local business completion without manufacturing release evidence.
 * @chinese 只结算本地业务，硬件释放须另取原凭据。
 * @param operation Original operation / 原操作
 * @param store Owning store / 原表
 * @param error Business failure / 业务失败 */
+ (void)finishProvider:(nullable id<TSAITransaction>)operation store:(TSAITransactionStore *)store error:(nullable NSError *)error;
/** @brief Retrieve one service for this context. @chinese 仅取原上下文的媒体服务。
 * @param context Source context / 原上下文
 * @return Scoped service / 专属服务 */
+ (instancetype)serviceForContext:(TSAIContext *)context;
/** @brief Start a translated utterance on an observed operation. @chinese 在已订阅事务上合成译音。
 * @param text Original text / 原文
 * @param configuration Speech configuration / 语音配置
 * @param operation Original operation / 原操作
 * @param completion Terminal receipt / 终态 */
- (void)synthesizeTranslation:(NSString *)text configuration:(TSAITTSConfig *)configuration
                    operation:(id<TSAITransaction>)operation completion:(TSDeviceAICompletionBlock)completion;
/** @brief Original claim. @chinese 原始认领。 */
@property (nonatomic, copy, readonly) NSUUID *claimID;
/** @brief Physical session identifier. @chinese 原设备会话号。 */
@property (nonatomic, copy, readonly) NSString *sessionID;
/** @brief Original operation. @chinese 原事务。 */
@property (nonatomic, strong, readonly) id<TSAITransaction> operation;
/** @brief Check the exact scene and direction. @chinese 校验原场景及方向。
 * @param request Exact request / 原请求
 * @param context Original context / 原上下文
 * @return Supported and authorized / 能力与授权均通过 */
+ (BOOL)allowsRequest:(TSAIStartRequest *)request context:(TSAIContext *)context;
/** @brief Capture a bound operation. @chinese 固定已绑定的原事务。
 * @param request Source request / 原请求
 * @param store Original store / 原上下文事务表
 * @param bridge Original connection / 原连接
 * @param claimID Original claim / 原凭证
 * @return Scope or nil / 绑定范围或空 */
+ (nullable instancetype)scopeForRequest:(TSAIStartRequest *)request store:(TSAITransactionStore *)store
                                 bridge:(id<TSDeviceAIScopedSession, TSDeviceAICapabilityProviding>)bridge claimID:(NSUUID *)claimID;
/** @brief Revalidate identity immediately before delivery. @chinese 临交付复核原归属。
 * @return Still valid / 仍有效 */
- (BOOL)isCurrent;
@end
NS_ASSUME_NONNULL_END
