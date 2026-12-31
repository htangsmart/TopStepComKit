#import <TopStepInterfaceKit/TSDeviceAICommand.h>
#import "TSAITransaction.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief TSAIActivationInput @chinese 激活参数的最小只读视图 */
@protocol TSAIActivationInput <NSObject>
/** @brief activationID @chinese 本次激活 */
@property (nonatomic, copy, readonly) NSUUID *activationID;
/** @brief accountEpoch @chinese 账号代次 */
@property (nonatomic, copy, readonly) NSUUID *accountEpoch;
/** @brief providerEpoch @chinese 服务代次 */
@property (nonatomic, copy, readonly) NSUUID *providerEpoch;
/** @brief serviceID @chinese 服务 */
@property (nonatomic, copy, readonly) NSString *serviceID;
/** @brief authorizationID @chinese 已取得的授权引用 */
@property (nonatomic, copy, readonly, nullable) NSUUID *authorizationID;
/** @brief audioArbiter @chinese 宿主注入的唯一音频实例 */
@property (nonatomic, strong, readonly) id<TSAudioResourceArbitrating> audioArbiter;
@end

/** @brief TSAIServiceCapabilities @chinese 受限业务快照，不含物理对象 */
@protocol TSAIServiceCapabilities <NSObject>
/** @brief revision @chinese 原版本 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief serviceOnly @chinese 显式纯服务 */
@property (nonatomic, assign, readonly) BOOL serviceOnly;
/** @brief allowedUseCases @chinese 已授权用途 */
@property (nonatomic, copy, readonly) NSIndexSet *allowedUseCases;
/** @brief inputKinds @chinese 允许的输入 */
@property (nonatomic, copy, readonly) NSIndexSet *inputKinds;
/** @brief outputKinds @chinese 允许的输出 */
@property (nonatomic, copy, readonly) NSIndexSet *outputKinds;
@end

/** @brief TSAIServiceFrame @chinese 限定一次服务操作的业务帧 */
@protocol TSAIServiceFrame <NSObject>
/** @brief operationID @chinese 原操作的业务别名 */
@property (nonatomic, copy, readonly) NSUUID *operationID;
/** @brief sequence @chinese 序号 */
@property (nonatomic, assign, readonly) NSUInteger sequence;
/** @brief signal @chinese 事件 */
@property (nonatomic, assign, readonly) TSAIBusinessSignal signal;
/** @brief text @chinese 业务文本 */
@property (nonatomic, copy, readonly, nullable) NSString *text;
/** @brief pcm @chinese 当前位置的音频 */
@property (nonatomic, copy, readonly, nullable) NSData *pcm;
/** @brief sourceLanguage @chinese 源语言 */
@property (nonatomic, copy, readonly, nullable) NSString *sourceLanguage;
/** @brief targetLanguage @chinese 目标语言 */
@property (nonatomic, copy, readonly, nullable) NSString *targetLanguage;
@end

/** @brief TSAIServiceFrameHandler @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAIServiceFrameHandler)(id<TSAIServiceFrame> _Nullable value, NSError * _Nullable error);
/** @brief Scoped business input and output @chinese 仅限本服务的输入与输出，不开放任意设备动作 */
@protocol TSAIBusinessIO <NSObject>
/** @brief Observe input for operation
 * @chinese 仅接原操作业务输入
 * @param operationID Value bound to this call / 本次调用绑定的值
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeInputForOperation:(NSUUID *)operationID handler:(TSAIServiceFrameHandler)handler;
/** @brief Deliver output
 * @chinese 仅向原上下文交业务结果
 * @param frame Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)deliverOutput:(id<TSAIServiceFrame>)frame completion:(TSDeviceAICompletionBlock)completion;
@end

/** @brief TSAIProviderInput @chinese 独立的服务配置值，禁止透传装配对象 */
@protocol TSAIProviderInput <NSObject>
/** @brief providerEpoch @chinese 原服务代次 */
@property (nonatomic, copy, readonly) NSUUID *providerEpoch;
/** @brief serviceID @chinese 已选服务 */
@property (nonatomic, copy, readonly) NSString *serviceID;
/** @brief authorizationID @chinese 限当前业务的授权引用 */
@property (nonatomic, copy, readonly, nullable) NSUUID *authorizationID;
@end

/** @brief Provider initialization surface @chinese 服务仅见受限业务输入 */
@protocol TSAIProviderInitialization <NSObject>
/** @brief Initialize with configuration
 * @chinese 按已授权业务能力初始化，不接触设备桥
 * @param configuration Value bound to this call / 本次调用绑定的值
 * @param capabilities Value bound to this call / 本次调用绑定的值
 * @param businessIO Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)initializeWithConfiguration:(id<TSAIProviderInput>)configuration capabilities:(id<TSAIServiceCapabilities>)capabilities businessIO:(id<TSAIBusinessIO>)businessIO completion:(TSDeviceAICompletionBlock)completion;
@end

/** @brief Published business service @chinese 宿主取得的服务视图，不转交物理桥 */
@protocol TSAIActivatedService <NSObject>
/** @brief contextID @chinese 原服务身份 */
@property (nonatomic, copy, readonly) NSUUID *contextID;
/** @brief serviceOnly @chinese 是否为纯服务 */
@property (nonatomic, assign, readonly) BOOL serviceOnly;
@end
/** @brief TSAIActivationReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAIActivationReply)(id<TSAIActivatedService> _Nullable value, NSError * _Nullable error);
/** @brief Explicit activation modes @chinese 设备和纯服务分入口，不允许隐式切换 */
@protocol TSAIActivating <NSObject>
/** @brief Activate context with configuration
 * @chinese 复核原桥与同代快照后发布
 * @param configuration Value bound to this call / 本次调用绑定的值
 * @param bridge Value bound to this call / 本次调用绑定的值
 * @param snapshot Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)activateContextWithConfiguration:(id<TSAIActivationInput>)configuration aiBridge:(id<TSDeviceAIScopedSession,TSDeviceAICapabilityProviding>)bridge snapshot:(id<TSDeviceAICapabilitySnapshot>)snapshot completion:(TSAIActivationReply)completion;
/** @brief Activate service only with configuration
 * @chinese 仅限已授权、明确支持的纯服务
 * @param configuration Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)activateServiceOnlyWithConfiguration:(id<TSAIActivationInput>)configuration completion:(TSAIActivationReply)completion;
@end

/** @brief Atomic admission @chinese 内部原子归属，禁止业务直接操作硬件 */
@protocol TSAIRequestCoordinating <NSObject>
/** @brief Prepare request from app candidate
 * @chinese 同一事务校验候选、来源、凭证及占用
 * @param candidate Value bound to this call / 本次调用绑定的值
 * @param origin Value bound to this call / 本次调用绑定的值
 * @param operation Original business operation / 原业务操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)prepareRequestFromAppCandidate:(id<TSAITransaction>)candidate origin:(TSAIStartOriginPolicy)origin operation:(id<TSAITransaction>)operation completion:(TSAITransactionReply)completion;
/** @brief Cancel request for operation
 * @chinese 原请求取消决定与清退结果分别单结
 * @param operation Original business operation / 原业务操作凭证
 * @param decision Value bound to this call / 本次调用绑定的值
 * @param cleanup Value bound to this call / 本次调用绑定的值
 */
- (void)cancelRequestForOperation:(id<TSAITransaction>)operation decision:(TSAITransactionReply)decision cleanup:(TSAITransactionReply)cleanup;
/** @brief In flight snapshot for context
 * @chinese 包含准备、活动与收尾任务
 * @param contextID Value bound to this call / 本次调用绑定的值
 * @return Result for this request / 本次请求结果
 */
- (NSArray<id<TSAITransaction>> *)inFlightSnapshotForContext:(NSUUID *)contextID;
@end

/** @brief Per-task drain @chinese 分别由录音和翻译接入同一收尾协议 */
@protocol TSAITaskDraining <NSObject>
/** @brief Drain task
 * @chinese 只清理原任务，从停领即计时
 * @param operation Original business operation / 原业务操作凭证
 * @param reason Value bound to this call / 本次调用绑定的值
 * @param deadline Value bound to this call / 本次调用绑定的值
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)drainTask:(id<TSAITransaction>)operation reason:(TSAITerminalSource)reason deadline:(NSTimeInterval)deadline completion:(TSAIDrainReply)completion;
@end


NS_ASSUME_NONNULL_END
