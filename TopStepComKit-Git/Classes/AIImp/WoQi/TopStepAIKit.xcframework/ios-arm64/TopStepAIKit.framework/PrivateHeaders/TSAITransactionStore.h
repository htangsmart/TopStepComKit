#import "TSAIServiceContract.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Provider-specific validation before activation. @chinese 仅在装配期间核对供应商配置。 */
@protocol TSAIProviderConfigurationValidating <NSObject>
/** @brief Verify authorization inputs. @chinese 核对业务配置与原认领的设备声明。
 * @param configuration Provider values / 业务配置副本
 * @param parameters Hardware facts / 设备侧声明
 * @param managed Managed service / 设备托管
 * @return Whether the inputs agree / 是否一致
 */
- (BOOL)validateConfiguration:(id)configuration authenticationParameters:(NSDictionary *)parameters managed:(BOOL)managed;
@optional
/** @brief Request raw authentication transport. @chinese 明确声明当前服务需要原始鉴权帧透传。
 * @param configuration Provider values / 本次业务配置
 * @return Whether the service requires the transport / 是否需透传
 */
- (BOOL)requiresAuthenticationTransportForConfiguration:(id)configuration;
@end

/** @brief Scoped authorization output. @chinese 仅能请求原服务的鉴权。 */
@protocol TSAIProviderAuthenticationIO <TSAIBusinessIO>
/** @brief Send an authentication frame. @chinese 交给原上下文校验后发送。
 * @param payload Authentication data / 鉴权帧
 * @param completion Result / 结果
 */
- (void)sendAuthenticationPayload:(NSData *)payload completion:(TSDeviceAICompletionBlock)completion;
/** @brief Request managed authorization. @chinese 请求托管鉴权。
 * @param completion Result / 请求结果
 */
- (void)requestManagedAuthenticationWithCompletion:(TSDeviceAICompletionBlock)completion;
@end

/** @brief Business values for one activation. @chinese 仅本次激活有效的业务值，不持有装配对象或原桥。 */
@interface TSAIProviderValues : NSObject <TSAIProviderInput>
/** @brief Is this generation still valid? @chinese 本代是否仍有效。 */
@property (atomic, assign, readonly) BOOL valid;
/** @brief Provider value copy. @chinese 业务配置副本。 */
@property (nonatomic, copy, readonly, nullable) id<NSCopying> providerConfiguration;
/** @brief Binding identity. @chinese 本轮绑定标识。 */
@property (nonatomic, copy, readonly, nullable) NSString *bindingIdentifier;
/** @brief Authorized subject. @chinese 经装配校验的授权主体。 */
@property (nonatomic, copy, readonly, nullable) NSString *authorizationSubject;
/** @brief Local recording is allowed. @chinese 可使用本地录音。 */
@property (nonatomic, assign, readonly) BOOL allowsLocalRecording;
/** @brief Host decisions are supported. @chinese 可交由宿主决策。 */
@property (nonatomic, assign, readonly) BOOL allowsHostIntents;
/** @brief Automatic commands can be routed to the original bridge. @chinese 原桥具备自动命令执行入口，实际指令仍需预检。 */
@property (nonatomic, assign, readonly) BOOL allowsAutomaticDeviceCommands;
/** @brief System-selected output. @chinese 使用系统选路。 */
@property (nonatomic, assign, readonly) BOOL systemSelectedOutput;
/** @brief Managed authorization. @chinese 允许托管鉴权。 */
@property (nonatomic, assign, readonly) BOOL managedAuthentication;
@end

/** @brief Revocable serial delivery. @chinese 撤销完成后不再投递旧队列事件。 */
@interface TSAIObservation : NSObject <TSDeviceAISubscription>
/** @brief Register a cleanup action. @chinese 登记原订阅的清理动作。
 * @param cleanup Cleanup / 清理动作
 * @return Original subscription / 原订阅
 */
- (instancetype)initWithCleanup:(dispatch_block_t)cleanup;
/** @brief Queue an event. @chinese 按登记顺序投递事件。
 * @param event Callback / 回调
 */
- (void)deliver:(dispatch_block_t)event;
@end

/** @brief Per-context ledger. @chinese 按原上下文隔离的操作与终态。 */
@interface TSAITransactionStore : NSObject
/** @brief Create a store. @chinese 固定本代所有者，纯服务不持有设备身份。
 * @param input Activation / 激活输入
 * @param contextID Context / 上下文
 * @param connection Connection / 原桥
 * @param claimID Claim / 认领
 * @return Store / 事务记录
 */
- (instancetype)initWithInput:(id<TSAIActivationInput>)input contextID:(NSUUID *)contextID
                   connection:(nullable id<TSDeviceAIConnection>)connection claimID:(nullable NSUUID *)claimID;
/** @brief Issue a unique operation. @chinese 首发固定来源，重复查询不会续期。
 * @param origin Policy / 来源
 * @param request Original device request / 设备原请求
 * @param token Chat token / 对话交接凭证
 * @param coordination Direction / 协同参数
 * @param deadline Monotonic seconds / 单调绝对秒
 * @param error Failure / 失败原因
 * @return Operation / 已登记操作
 */
- (nullable id<TSAITransaction>)issueForOrigin:(TSAIStartOriginPolicy)origin request:(nullable TSAIStartRequest *)request
                                       token:(nullable NSString *)token coordination:(nullable TSAIDeviceCoordination *)coordination
                                    deadline:(NSTimeInterval)deadline error:(NSError **)error;
/** @brief Issue one device request with a fixed claim limit.
 * @chinese 在首次登记时固定设备领取截止，只有录音另有提交确认预算。
 * @param request Original request / 原设备请求
 * @param token Chat token / 对话交接凭证
 * @param pendingDeadline Monotonic claim limit / 领取绝对截止秒
 * @param error Failure / 失败原因
 * @return Original operation or nil / 已登记操作，失败返回空
 */
- (nullable id<TSAITransaction>)issueDeviceRequest:(TSAIStartRequest *)request token:(nullable NSString *)token
                                pendingDeadline:(NSTimeInterval)pendingDeadline error:(NSError **)error;
/** @brief Record the first recording submission before queuing work.
 * @chinese 在录音进入异步队列前一次性登记提交，不能据此延长领取期限。
 * @param operation Original operation / 原录音操作
 * @return Whether submission was accepted / 是否首次有效提交
 */
- (BOOL)submitRecordingOperation:(id<TSAITransaction>)operation;
/** @brief Return the current phase deadline for startup.
 * @chinese 领取前和同步时读取对应阶段的单调截止，不修改凭证的硬截止。
 * @param operation Issued operation / 原操作
 * @return Absolute seconds, zero for unknown operations / 单调绝对秒，未知操作返回零
 */
- (NSTimeInterval)startDeadlineForOperation:(id<TSAITransaction>)operation;
/** @brief Issue a media operation. @chinese 仅供本上下文独立媒体任务使用。
 * @param deadline Absolute monotonic deadline / 单调绝对秒
 * @return Registered operation / 已签发操作
 */
- (nullable id<TSAITransaction>)issueMediaOperationWithDeadline:(NSTimeInterval)deadline;
/** @brief Finish an unbound media parent. @chinese 结束未绑定子任务的媒体父操作。
 * @param operation Original operation / 原操作
 * @param source Terminal source / 终因
 * @param error Failure / 原始错误
 */
- (void)finishMediaOperation:(id<TSAITransaction>)operation source:(TSAITerminalSource)source error:(nullable NSError *)error;
/** @brief Find by identity. @chinese 按原对象取已签发操作。
 * @param request Original request / 原请求
 * @return Operation / 操作
 */
- (nullable id<TSAITransaction>)operationForRequest:(TSAIStartRequest *)request;
/** @brief Recover the bound request. @chinese 获取已绑定的原业务请求。
 * @param operation Issued operation / 原操作
 * @return Request / 业务请求
 */
- (nullable TSAIStartRequest *)requestForOperation:(id<TSAITransaction>)operation;
/** @brief Bind the local request once. @chinese 仅绑定本次操作的原请求。
 * @param request Candidate / 候选
 * @param operation Issued operation / 已签发操作
 * @return Accepted / 是否绑定
 */
- (BOOL)bindRequest:(TSAIStartRequest *)request toOperation:(id<TSAITransaction>)operation;
/** @brief Claim once. @chinese 在编排器队列内执行最终领取。
 * @param operation Original / 原操作
 * @param origin Policy / 来源
 * @param request Candidate / 本次候选
 * @param pending Reserved / 当前占位
 * @return Failure or nil / 失败原因或空
 */
- (nullable NSError *)claimOperation:(id<TSAITransaction>)operation origin:(TSAIStartOriginPolicy)origin
                            request:(TSAIStartRequest *)request pending:(nullable TSAIStartRequest *)pending;
/** @brief Read an immutable report. @chinese 查询不可变报告。
 * @param operation Operation / 原操作
 * @return Report / 报告
 */
- (nullable id<TSAITransactionReport>)reportForOperation:(id<TSAITransaction>)operation;
/** @brief Observe including initial state. @chinese 订阅并取得原子初值。
 * @param operation Operation / 原操作
 * @param handler Receiver / 接收方
 * @return Subscription / 撤销凭证
 */
- (nullable id<TSDeviceAISubscription>)observeOperation:(id<TSAITransaction>)operation handler:(TSAITransactionReply)handler;
/** @brief Commit one transition. @chinese 保留首次终因和独立释放证据。
 * @param operation Original / 原操作
 * @param stage Stage / 阶段
 * @param signal Event / 事件
 * @param source Cause / 来源
 * @param evidence Release / 释放
 * @param error Failure / 错误
 * @return Snapshot / 快照
 */
- (nullable id<TSAITransactionReport>)advanceOperation:(id<TSAITransaction>)operation stage:(TSAIClaimStage)stage
                                               signal:(TSAIBusinessSignal)signal source:(TSAITerminalSource)source
                                             evidence:(TSDeviceAIEvidence)evidence error:(nullable NSError *)error;
/** @brief Record hardware release without ending business work. @chinese 仅补原任务的物理证据，不关闭业务。
 * @param operation Original / 原操作
 * @param evidence Device evidence / 设备证据
 * @param source First cause / 首次来源
 * @param error Failure / 错误
 * @return Snapshot / 原操作快照
 */
- (nullable id<TSAITransactionReport>)recordReleaseForOperation:(id<TSAITransaction>)operation
    evidence:(TSDeviceAIEvidence)evidence source:(TSAITerminalSource)source error:(nullable NSError *)error;
/** @brief Bind returned identifiers. @chinese 按原操作追加关联标识，拒绝覆盖。
 * @param operation Original / 原操作
 * @param sessionID Hardware session / 会话
 * @param taskID Task / 任务
 * @param reservationID Reservation / 预约
 * @return Accepted / 是否登记
 */
- (BOOL)bindOperation:(id<TSAITransaction>)operation sessionID:(nullable NSString *)sessionID
               taskID:(nullable NSString *)taskID reservationID:(nullable NSUUID *)reservationID;
/** @brief List unresolved operations. @chinese 含准备和待确认清退。
 * @param contextID Context / 上下文
 * @return Original operations / 原操作列表
 */
- (NSArray<id<TSAITransaction>> *)inFlightSnapshotForContext:(NSUUID *)contextID;
/** @brief Stop new claims. @chinese 阻止新签发与新领取，保留原任务收尾。 */
- (void)freeze;
@end

NS_ASSUME_NONNULL_END
