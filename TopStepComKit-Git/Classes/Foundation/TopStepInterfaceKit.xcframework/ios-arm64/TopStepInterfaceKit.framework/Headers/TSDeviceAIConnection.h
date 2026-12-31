#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief TSDeviceAIPurpose @chinese 独立操作的最小授权用途 */
typedef NS_ENUM(NSInteger, TSDeviceAIPurpose) {
    TSDeviceAIPurposeInvalid = 0,
    TSDeviceAIPurposeOfflineSpeech = 1,
    TSDeviceAIPurposePayment = 2,
    TSDeviceAIPurposeSettings = 3,
    TSDeviceAIPurposeIndependentCamera = 4,
    TSDeviceAIPurposeHandoff = 5,
    TSDeviceAIPurposeGuidance = 6,
};

/** @brief TSDeviceAIConnection @chinese 同一原桥的最小连接视图，无会话要求 */
@protocol TSDeviceAIConnection <NSObject>
/** @brief connectionID @chinese 物理连接代次 */
@property (nonatomic, copy, readonly) NSUUID *connectionID;
/** @brief bridgeID @chinese 实例代次 */
@property (nonatomic, copy, readonly) NSUUID *bridgeID;
/** @brief attemptID @chinese 建立连接的原尝试 */
@property (nonatomic, copy, readonly) NSUUID *attemptID;
/** @brief platformIdentifier @chinese 平台标识 */
@property (nonatomic, copy, readonly) NSString *platformIdentifier;
/** @brief state @chinese 连接状态 */
@property (nonatomic, assign, readonly) TSDeviceAIBridgeState state;
@end

/** @brief TSDeviceAIAccountScope @chinese 装配层提供且仅原桥校验的业务代次 */
@protocol TSDeviceAIAccountScope <NSObject>
/** @brief connectionID @chinese 原连接 */
@property (nonatomic, copy, readonly) NSUUID *connectionID;
/** @brief bridgeID @chinese 原桥 */
@property (nonatomic, copy, readonly) NSUUID *bridgeID;
/** @brief accountEpoch @chinese 账号或游客会话代次 */
@property (nonatomic, copy, readonly) NSUUID *accountEpoch;
/** @brief ownerID @chinese 调用方身份 */
@property (nonatomic, copy, readonly) NSUUID *ownerID;
/** @brief deadline @chinese 单调时钟绝对秒，必须有限 */
@property (nonatomic, assign, readonly) NSTimeInterval deadline;
@end

/** @brief Cancellable subscription @chinese 撤销只停止投递，不回滚物理动作 */
@protocol TSDeviceAISubscription <NSObject>
/** @brief Cancel with completion
 * @chinese 排空后返回成功，未确认排空返回 1011
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)cancelWithCompletion:(TSDeviceAICompletionBlock)completion;
@end
/** @brief TSDeviceAIOperationToken @chinese 仅在原桥凭证表中可验证，不按字段重建 */
@protocol TSDeviceAIOperationToken <TSDeviceAIAccountScope>
/** @brief operationID @chinese 操作号 */
@property (nonatomic, copy, readonly) NSUUID *operationID;
/** @brief purpose @chinese 签发用途 */
@property (nonatomic, assign, readonly) TSDeviceAIPurpose purpose;
/** @brief commandID @chinese 限定命令号 */
@property (nonatomic, copy, readonly, nullable) NSUUID *commandID;
/** @brief handshakeID @chinese 原共享握手 */
@property (nonatomic, copy, readonly, nullable) NSUUID *handshakeID;
@end

/** @brief Original operation owner @chinese 签发时原子绑定原持有人 */
@protocol TSDeviceAIOperationOwner <TSDeviceAIAccountScope>
/** @brief Operation
 * @chinese 连接或账号失效、到期时主动通知一次
 * @param operation Original operation token / 原独立操作凭证
 * @param error Input fixed at entry / 调用时固定的输入
 */
- (void)operation:(id<TSDeviceAIOperationToken>)operation didInvalidateWithError:(NSError *)error;
@end
/** @brief TSDeviceAIOperationReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIOperationReply)(id<TSDeviceAIOperationToken> _Nullable value, NSError * _Nullable error);
/** @brief Independent operation authority @chinese 不占用会话代理的原桥操作 */
@protocol TSDeviceAIOperationProviding <TSDeviceAIConnection>
/** @brief Begin operation for purpose
 * @chinese 验证用途、代次、来源与权限后签发，禁止直接申领交接用途
 * @param purpose Input fixed at entry / 调用时固定的输入
 * @param owner Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)beginOperationForPurpose:(TSDeviceAIPurpose)purpose owner:(id<TSDeviceAIOperationOwner>)owner completion:(TSDeviceAIOperationReply)completion;
/** @brief Cancel operation
 * @chinese 撤销原操作，未确认时隔离
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)cancelOperation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAICompletionBlock)completion;
/** @brief Finish operation
 * @chinese 正常交还原操作，保留其他使用者
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)finishOperation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAICompletionBlock)completion;
@end
/** @brief TSDeviceAIConnectionReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIConnectionReply)(id<TSDeviceAIConnection> _Nullable value, NSError * _Nullable error);
/** @brief Current connection @chinese 装配层只读取得原对象，订阅原子返回当前值及后续变化 */
@protocol TSDeviceAIConnectionProviding <NSObject>
/** @brief Current published connection
 * @chinese 尚未发布时为空
 * @return Result for this request / 本次请求结果
 */
- (nullable id<TSDeviceAIConnection>)currentConnection;
/** @brief Observe connection for owner
 * @chinese 首项为快照，撤下交原连接及错误，拒绝注册返回空
 * @param ownerID Input fixed at entry / 调用时固定的输入
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeConnectionForOwner:(NSUUID *)ownerID handler:(TSDeviceAIConnectionReply)handler;
@end
/** @brief Connection publisher @chinese 限定设备装配层，禁止由业务调用 */
@protocol TSDeviceAIConnectionPublishing <NSObject>
/** @brief Publish bridge
 * @chinese 仅就绪且原握手已完成时允许发布
 * @param bridge Input fixed at entry / 调用时固定的输入
 * @param connectionID Input fixed at entry / 调用时固定的输入
 * @param attemptID Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)publishBridge:(id<TSDeviceAIConnection>)bridge forConnection:(NSUUID *)connectionID attempt:(NSUUID *)attemptID completion:(TSDeviceAICompletionBlock)completion;
/** @brief Withdraw bridge
 * @chinese 先禁写再撤下，仅影响原实例及代次
 * @param bridge Input fixed at entry / 调用时固定的输入
 * @param connectionID Input fixed at entry / 调用时固定的输入
 * @param reason Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)withdrawBridge:(id<TSDeviceAIConnection>)bridge forConnection:(NSUUID *)connectionID reason:(TSDeviceAIEndReason)reason completion:(TSDeviceAICompletionBlock)completion;
@end
/** @brief TSDeviceAICapabilitySnapshot @chinese 不可变事实，建议值不产生授权 */
@protocol TSDeviceAICapabilitySnapshot <NSObject>
/** @brief connectionID @chinese 原物理连接 */
@property (nonatomic, copy, readonly) NSUUID *connectionID;
/** @brief bridgeID @chinese 原桥身份 */
@property (nonatomic, copy, readonly) NSUUID *bridgeID;
/** @brief deviceID @chinese 不透明设备标识 */
@property (nonatomic, copy, readonly) NSString *deviceID;
/** @brief platform @chinese 平台 */
@property (nonatomic, copy, readonly) NSString *platform;
/** @brief project @chinese 项目 */
@property (nonatomic, copy, readonly) NSString *project;
/** @brief firmware @chinese 固件 */
@property (nonatomic, copy, readonly) NSString *firmware;
/** @brief revision @chinese 本代递增版本 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief rawBits @chinese 原始声明 */
@property (nonatomic, copy, readonly) NSData *rawBits;
/** @brief validBits @chinese 有效位 */
@property (nonatomic, copy, readonly) NSData *validBits;
/** @brief recommendedProvider @chinese 推荐服务 */
@property (nonatomic, copy, readonly, nullable) NSString *recommendedProvider;
/** @brief speech @chinese 语音总开关 */
@property (nonatomic, assign, readonly) TSDeviceAISupport speech;
/** @brief appScenes @chinese 按场景的启动三态 */
@property (nonatomic, copy, readonly) NSDictionary<NSNumber *, NSNumber *> *appScenes;
/** @brief deviceScenes @chinese 按场景的接受三态 */
@property (nonatomic, copy, readonly) NSDictionary<NSNumber *, NSNumber *> *deviceScenes;
/** @brief inputs @chinese 输入路由三态 */
@property (nonatomic, copy, readonly) NSDictionary<NSNumber *, NSNumber *> *inputs;
/** @brief outputs @chinese 输出路由三态 */
@property (nonatomic, copy, readonly) NSDictionary<NSNumber *, NSNumber *> *outputs;
/** @brief callActive @chinese 是否通话 */
@property (nonatomic, assign, readonly) TSDeviceAISupport callActive;
/** @brief occupied @chinese 是否占用 */
@property (nonatomic, assign, readonly) TSDeviceAISupport occupied;
/** @brief routeRevision @chinese 路由版本 */
@property (nonatomic, assign, readonly) NSUInteger routeRevision;
/** @brief permits @chinese 分用途许可三态，运行时重验 */
@property (nonatomic, copy, readonly) NSDictionary<NSNumber *, NSNumber *> *permits;
@end

/** @brief TSDeviceAISnapshotReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAISnapshotReply)(id<TSDeviceAICapabilitySnapshot> _Nullable value, NSError * _Nullable error);
/** @brief Capability reads @chinese 读取同代事实，不触发会话 */
@protocol TSDeviceAICapabilityProviding <TSDeviceAIConnection>
/** @brief Snapshot for connection
 * @chinese 按原代查不可变快照，不支持与未知分开
 * @param connectionID Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)snapshotForConnection:(NSUUID *)connectionID completion:(TSDeviceAISnapshotReply)completion;
/** @brief Observe changes for connection
 * @chinese 注册成功即锁定原代，按版本交初值与变化
 * @param connectionID Input fixed at entry / 调用时固定的输入
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeChangesForConnection:(NSUUID *)connectionID handler:(TSDeviceAISnapshotReply)handler;
@end

NS_ASSUME_NONNULL_END
