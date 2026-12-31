#import "TSAIServiceContract.h"
#import "TSAIChatConfig.h"
#import "TSAIAudioRecordConfig.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief TSAICommandDecision @chinese 宿主仅提供业务决定 */
typedef NS_ENUM(NSInteger, TSAICommandDecision) {
    TSAICommandDecisionInvalid = 0,
    TSAICommandDecisionDenied = 1,
    TSAICommandDecisionConfirmed = 2,
    TSAICommandDecisionAuthorized = 3,
};

/** @brief TSAIOperationReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAIOperationReply)(id<TSAITransaction> _Nullable value, NSError * _Nullable error);
/** @brief Streaming support @chinese 流式合成能力三态 */
typedef void (^TSAIStreamReply)(TSDeviceAISupport support, NSError * _Nullable error);
/** @brief Chat service @chinese 启动前先登记操作，按原事务处理回调 */
@protocol TSAIChatTransactionService <NSObject>
/** @brief Prepare chat operation for config
 * @chinese 先登记调用，固定原令牌和来源后再提交
 * @param config Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)prepareChatOperationForConfig:(TSAIChatConfig *)config completion:(TSAIOperationReply)completion;
/** @brief Observe chat transaction
 * @chinese 启动前安装，原子回放已发生的失效
 * @param operation Original business operation / 原业务操作凭证
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeChatTransaction:(id<TSAITransaction>)operation handler:(TSAITransactionReply)handler;
/** @brief Preflight chat input for config
 * @chinese 预检无副作用，执行前重查
 * @param config Value bound to this call / 本次调用绑定的值
 * @param request Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)preflightChatInputForConfig:(TSAIChatConfig *)config request:(nullable id<TSAITransaction>)request completion:(TSAudioAvailabilityHandler)completion;
/** @brief Stop chat for operation
 * @chinese 仅原任务取得一次停止责任
 * @param operation Original business operation / 原业务操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)stopChatForOperation:(id<TSAITransaction>)operation completion:(TSAITransactionReply)completion;
/** @brief Execute claimed device command
 * @chinese 仅授权已领取意图，不能传入设备写闭包
 * @param executionID Value bound to this call / 本次调用绑定的值
 * @param decision Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)executeClaimedDeviceCommand:(NSUUID *)executionID decision:(TSAICommandDecision)decision completion:(TSAITransactionReply)completion;
@end

/** @brief Recording ownership @chinese 按原凭证控制开录、详情和停录，禁止无参停止 */
@protocol TSAIRecordingTransactionService <NSObject>
/** @brief Recording admission for coordination
 * @chinese 只读原子快照，不等待主队列
 * @param coordination Value bound to this call / 本次调用绑定的值
 * @return Result for this request / 本次请求结果
 */
- (TSDeviceAISupport)recordingAdmissionForCoordination:(TSAIDeviceCoordination *)coordination;
/** @brief Observe recording events for scope
 * @chinese 先装停止、中断、失效
 * @param contextID Value bound to this call / 本次调用绑定的值
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeRecordingEventsForScope:(NSUUID *)contextID handler:(TSAITransactionReply)handler;
/** @brief Observe recording details for scope
 * @chinese 最后安装详情，完成后才可重放
 * @param contextID Value bound to this call / 本次调用绑定的值
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeRecordingDetailsForScope:(NSUUID *)contextID handler:(TSAIOperationReply)handler;
/** @brief Prepare recording operation for scope
 * @chinese 设备路径取详情绑定的原操作，主动路径新建
 * @param contextID Value bound to this call / 本次调用绑定的值
 * @param request Value bound to this call / 本次调用绑定的值
 * @param error Value bound to this call / 本次调用绑定的值
 * @return Result for this request / 本次请求结果
 */
- (nullable id<TSAITransaction>)prepareRecordingOperationForScope:(NSUUID *)contextID request:(nullable id<TSAITransaction>)request error:(NSError * _Nullable * _Nullable)error;
/** @brief Stop recording for operation
 * @chinese 编排队列取得原任务唯一停止责任，重复只加入等待
 * @param operation Original business operation / 原业务操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)stopRecordingForOperation:(id<TSAITransaction>)operation completion:(TSAITransactionReply)completion;
@end

/** @brief Media stream ownership @chinese 按原服务和原轮次处理媒体 */
@protocol TSAIMediaTransactionService <NSObject>
/** @brief Observe output for operation
 * @chinese 按原操作安装输出，取消不证明播放完成
 * @param operation Original business operation / 原业务操作凭证
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeOutputForOperation:(id<TSAITransaction>)operation handler:(TSAIServiceFrameHandler)handler;
/** @brief Streaming support for operation
 * @chinese 返回三态能力值
 * @param operation Original business operation / 原业务操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)streamingSupportForOperation:(id<TSAITransaction>)operation completion:(TSAIStreamReply)completion;
/** @brief Cancel stream for operation
 * @chinese 仅取消原流，已正常完成则不二次发送
 * @param operation Original business operation / 原业务操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)cancelStreamForOperation:(id<TSAITransaction>)operation completion:(TSDeviceAICompletionBlock)completion;
/** @brief Confirm playback for operation
 * @chinese 核实原任务播放释放后才准结束
 * @param operation Original business operation / 原业务操作凭证
 * @param evidence Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)confirmPlaybackForOperation:(id<TSAITransaction>)operation evidence:(TSDeviceAIEvidence)evidence completion:(TSDeviceAICompletionBlock)completion;
@end


NS_ASSUME_NONNULL_END
