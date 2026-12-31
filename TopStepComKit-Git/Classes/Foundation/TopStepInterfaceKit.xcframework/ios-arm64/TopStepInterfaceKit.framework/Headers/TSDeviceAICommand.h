#import <TopStepInterfaceKit/TSDeviceAIConnection.h>
#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief TSDeviceAIAction @chinese 命令动作 */
typedef NS_ENUM(NSInteger, TSDeviceAIAction) {
    TSDeviceAIActionInvalid = 0,
    TSDeviceAIActionMusic = 1,
    TSDeviceAIActionVolume = 2,
    TSDeviceAIActionPowerOff = 3,
    TSDeviceAIActionBattery = 4,
    TSDeviceAIActionAlarm = 5,
    TSDeviceAIActionItinerary = 6,
    TSDeviceAIActionFind = 7,
    TSDeviceAIActionPhoto = 8,
    TSDeviceAIActionUnderstandPhoto = 9,
    TSDeviceAIActionVideoStart = 10,
    TSDeviceAIActionVideoStop = 11,
    TSDeviceAIActionAudioStart = 12,
    TSDeviceAIActionAudioStop = 13,
    TSDeviceAIActionLocation = 14,
};

/** @brief TSDeviceAICommandPhase @chinese 设备报告 */
typedef NS_ENUM(NSInteger, TSDeviceAICommandPhase) {
    TSDeviceAICommandPhaseUnknown = 0,
    TSDeviceAICommandPhasePreflight = 1,
    TSDeviceAICommandPhaseSubmitted = 2,
    TSDeviceAICommandPhaseAck = 3,
    TSDeviceAICommandPhaseProgress = 4,
    TSDeviceAICommandPhaseState = 5,
    TSDeviceAICommandPhaseData = 6,
    TSDeviceAICommandPhaseItem = 7,
    TSDeviceAICommandPhaseEnded = 8,
};

/** @brief TSDeviceAICommandCancellation @chinese 撤销证据 */
typedef NS_ENUM(NSInteger, TSDeviceAICommandCancellation) {
    TSDeviceAICommandCancellationUnconfirmed = 0,
    TSDeviceAICommandCancellationCancelled = 1,
    TSDeviceAICommandCancellationExecuted = 2,
};

/** @brief TSAudioResourceUsage @chinese 独占用途 */
typedef NS_ENUM(NSInteger, TSAudioResourceUsage) {
    TSAudioResourceUsageInvalid = 0,
    TSAudioResourceUsageRing = 1,
    TSAudioResourceUsageCapture = 2,
    TSAudioResourceUsagePlayback = 3,
    TSAudioResourceUsageDuplex = 4,
};

/** @brief TSAudioPermissionNeed @chinese 系统授权需求 */
typedef NS_ENUM(NSInteger, TSAudioPermissionNeed) {
    TSAudioPermissionNeedUnknown = 0,
    TSAudioPermissionNeedRequired = 1,
    TSAudioPermissionNeedNotRequired = 2,
};

/** @brief TSDeviceAICommandScope @chinese 会话与独立操作二选一 */
@protocol TSDeviceAICommandScope <TSDeviceAIOperationOwner>
/** @brief claimID @chinese 会话原认领 */
@property (nonatomic, copy, readonly, nullable) NSUUID *claimID;
/** @brief sessionID @chinese 原会话号 */
@property (nonatomic, copy, readonly, nullable) NSString *sessionID;
/** @brief transactionID @chinese 原请求事务 */
@property (nonatomic, copy, readonly, nullable) NSUUID *transactionID;
/** @brief operation @chinese 独立操作或单次交接凭证 */
@property (nonatomic, strong, readonly, nullable) id<TSDeviceAIOperationToken> operation;
/** @brief contextID @chinese 原上下文 */
@property (nonatomic, copy, readonly, nullable) NSUUID *contextID;
/** @brief providerEpoch @chinese 原服务代次 */
@property (nonatomic, copy, readonly, nullable) NSUUID *providerEpoch;
/** @brief taskID @chinese 业务任务 */
@property (nonatomic, copy, readonly, nullable) NSString *taskID;
/** @brief turnID @chinese 轮次 */
@property (nonatomic, copy, readonly, nullable) NSUUID *turnID;
/** @brief questionID @chinese 提问编号 */
@property (nonatomic, copy, readonly, nullable) NSString *questionID;
@end

/** @brief TSDeviceAICommandItem @chinese 按动作选择参数，冲突一律拒绝 */
@protocol TSDeviceAICommandItem <NSObject>
/** @brief itemID @chinese 逐项事务 */
@property (nonatomic, copy, readonly) NSUUID *itemID;
/** @brief target @chinese 已声明的目标 */
@property (nonatomic, copy, readonly) NSString *target;
/** @brief value @chinese 音量、相机模式或控制值 */
@property (nonatomic, copy, readonly, nullable) NSNumber *value;
/** @brief relative @chinese 相对调节 */
@property (nonatomic, assign, readonly) BOOL relative;
/** @brief date @chinese 绝对执行时间 */
@property (nonatomic, copy, readonly, nullable) NSDate *date;
/** @brief content @chinese 日程、音乐动作或位置文本 */
@property (nonatomic, copy, readonly, nullable) NSString *content;
/** @brief timeZone @chinese 解释时区 */
@property (nonatomic, copy, readonly, nullable) NSTimeZone *timeZone;
/** @brief recordingID @chinese 普通录制停止所需原目标 */
@property (nonatomic, copy, readonly, nullable) NSUUID *recordingID;
@end

/** @brief TSDeviceAICommand @chinese 原动作和参数不可变 */
@protocol TSDeviceAICommand <NSObject>
/** @brief commandID @chinese 命令标识 */
@property (nonatomic, copy, readonly) NSUUID *commandID;
/** @brief action @chinese 动作 */
@property (nonatomic, assign, readonly) TSDeviceAIAction action;
/** @brief items @chinese 逐项参数 */
@property (nonatomic, copy, readonly) NSArray<id<TSDeviceAICommandItem>> *items;
/** @brief deadline @chinese 单调截止秒 */
@property (nonatomic, assign, readonly) NSTimeInterval deadline;
@end

/** @brief TSDeviceAICommandEvent @chinese 唯一设备结果流，不能使用通用状态代替 */
@protocol TSDeviceAICommandEvent <NSObject>
/** @brief commandID @chinese 命令号 */
@property (nonatomic, copy, readonly) NSUUID *commandID;
/** @brief scope @chinese 原作用域 */
@property (nonatomic, strong, readonly) id<TSDeviceAICommandScope> scope;
/** @brief sequence @chinese 原始事件顺序 */
@property (nonatomic, assign, readonly) NSUInteger sequence;
/** @brief phase @chinese 阶段 */
@property (nonatomic, assign, readonly) TSDeviceAICommandPhase phase;
/** @brief itemID @chinese 子目标标识 */
@property (nonatomic, copy, readonly, nullable) NSUUID *itemID;
/** @brief source @chinese 原始证据类型 */
@property (nonatomic, copy, readonly) NSString *source;
/** @brief data @chinese 仅原命令的媒体 */
@property (nonatomic, copy, readonly, nullable) NSData *data;
/** @brief value @chinese 数值结果或进度 */
@property (nonatomic, copy, readonly, nullable) NSNumber *value;
/** @brief state @chinese 目标状态或失败分类 */
@property (nonatomic, copy, readonly, nullable) NSString *state;
/** @brief available @chinese 当前条件是否允许 */
@property (nonatomic, assign, readonly) TSDeviceAISupport available;
/** @brief requiresHandoff @chinese 需要先结束原会话 */
@property (nonatomic, assign, readonly) BOOL requiresHandoff;
/** @brief error @chinese 设备或单项错误 */
@property (nonatomic, copy, readonly, nullable) NSError *error;
@end

/** @brief TSDeviceAICommandReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAICommandReply)(id<TSDeviceAICommandEvent> _Nullable value, NSError * _Nullable error);
/** @brief Cancellation receipt @chinese 取消结果及错误 */
typedef void (^TSDeviceAICancelReply)(TSDeviceAICommandCancellation status, NSError * _Nullable error);
/** @brief Scoped device commands @chinese 同一命令先预检再订阅再执行 */
@protocol TSDeviceAICommandExecuting <TSDeviceAIOperationProviding>
/** @brief Preflight command
 * @chinese 只读硬件条件，不持有资源
 * @param command Immutable command / 不可变命令
 * @param scope Original execution scope / 原执行归属
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)preflightCommand:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope completion:(TSDeviceAICommandReply)completion;
/** @brief Prepare command handoff
 * @chinese 在释放认领前原子登记单次交接
 * @param command Immutable command / 不可变命令
 * @param scope Original execution scope / 原执行归属
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)prepareCommandHandoff:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope completion:(TSDeviceAIOperationReply)completion;
/** @brief Observe command
 * @chinese 非空返回保证已安装，拒绝返回空
 * @param command Immutable command / 不可变命令
 * @param scope Original execution scope / 原执行归属
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeCommand:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope handler:(TSDeviceAICommandReply)handler;
/** @brief Execute command
 * @chinese 仅确认提交，最终状态走已安装订阅
 * @param command Immutable command / 不可变命令
 * @param scope Original execution scope / 原执行归属
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)executeCommand:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope completion:(TSDeviceAICompletionBlock)completion;
/** @brief Cancel command
 * @chinese 取消原命令并返回可核实的物理结果
 * @param command Immutable command / 不可变命令
 * @param scope Original execution scope / 原执行归属
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)cancelCommand:(id<TSDeviceAICommand>)command scope:(id<TSDeviceAICommandScope>)scope completion:(TSDeviceAICancelReply)completion;

@optional
/** @brief Read the confirmed stop target once when the original command is recognized.
 * @chinese 认领停止意图时同步读取原连接的录制或空闲状态标识。预检和执行均须核对该标识，禁止替换为后续录制。
 * @param action Audio or video stop action / 普通录音或录像停止动作
 * @param claimID Original chat claim / 原对话认领
 * @return Immutable target identifier, or nil if unavailable / 当前状态的不可变标识，无法确认时返回空
 */
- (nullable NSUUID *)recordingTargetForAction:(TSDeviceAIAction)action forClaim:(NSUUID *)claimID;
@end
/** @brief TSAudioResourceSnapshot @chinese 当前占用与输入需求 */
@protocol TSAudioResourceSnapshot <NSObject>
/** @brief revision @chinese 路由代次 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief available @chinese 空闲三态 */
@property (nonatomic, assign, readonly) TSDeviceAISupport available;
/** @brief permissionNeed @chinese 最终输入对应权限 */
@property (nonatomic, assign, readonly) TSAudioPermissionNeed permissionNeed;
/** @brief route @chinese 当前输入与输出 */
@property (nonatomic, copy, readonly, nullable) TSAIAudioRouteConfiguration *route;
/** @brief ownerID @chinese 查询者 */
@property (nonatomic, copy, readonly) NSUUID *ownerID;
/** @brief driverReleased @chinese 底层释放 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence driverReleased;
/** @brief tailReleased @chinese 播放尾音清退 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence tailReleased;
@end

/** @brief TSAudioResourceLease @chinese 同一资源的不可重用凭证 */
@protocol TSAudioResourceLease <NSObject>
/** @brief leaseID @chinese 唯一占用 */
@property (nonatomic, copy, readonly) NSUUID *leaseID;
/** @brief ownerID @chinese 原操作 */
@property (nonatomic, copy, readonly) NSUUID *ownerID;
/** @brief usage @chinese 原用途 */
@property (nonatomic, assign, readonly) TSAudioResourceUsage usage;
/** @brief routeRevision @chinese 取用时路由代次 */
@property (nonatomic, assign, readonly) NSUInteger routeRevision;
@end

/** @brief TSAudioLeaseReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAudioLeaseReply)(id<TSAudioResourceLease> _Nullable value, NSError * _Nullable error);
/** @brief TSAudioAvailabilityHandler @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAudioAvailabilityHandler)(id<TSAudioResourceSnapshot> _Nullable value, NSError * _Nullable error);
/** @brief Shared audio arbitration @chinese 同一实例仲裁设备以外的系统音频资源 */
@protocol TSAudioResourceArbitrating <NSObject>
/** @brief Snapshot for owner
 * @chinese 同步只读预检，无副作用
 * @param ownerID Input fixed at entry / 调用时固定的输入
 * @return Result for this request / 本次请求结果
 */
- (id<TSAudioResourceSnapshot>)snapshotForOwner:(NSUUID *)ownerID;
/** @brief Observe availability for owner
 * @chinese 通知后再次按原请求查询
 * @param ownerID Input fixed at entry / 调用时固定的输入
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeAvailabilityForOwner:(NSUUID *)ownerID handler:(TSAudioAvailabilityHandler)handler;
/** @brief Acquire for owner
 * @chinese 仅在期限和互斥复核通过后交付凭证
 * @param ownerID Input fixed at entry / 调用时固定的输入
 * @param usage Input fixed at entry / 调用时固定的输入
 * @param deadline Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)acquireForOwner:(NSUUID *)ownerID usage:(TSAudioResourceUsage)usage deadline:(NSTimeInterval)deadline completion:(TSAudioLeaseReply)completion;
/** @brief Release lease
 * @chinese 原占用及底层释放证据一致才交还
 * @param lease Input fixed at entry / 调用时固定的输入
 * @param evidence Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)releaseLease:(id<TSAudioResourceLease>)lease evidence:(id<TSAudioResourceSnapshot>)evidence completion:(TSDeviceAICompletionBlock)completion;
@end


NS_ASSUME_NONNULL_END
