#import <TopStepInterfaceKit/TSDeviceAIConnection.h>
#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief TSDeviceAIAuthState @chinese 授权状态语义，不直接转换厂商码 */
typedef NS_ENUM(NSInteger, TSDeviceAIAuthState) {
    TSDeviceAIAuthStateUnknown = 0,
    TSDeviceAIAuthStateDenied = 1,
    TSDeviceAIAuthStatePending = 2,
    TSDeviceAIAuthStateAuthorized = 3,
    TSDeviceAIAuthStateRecoverable = 4,
};

/** @brief TSDeviceAIAuthStream @chinese 独立握手中的流向 */
typedef NS_ENUM(NSInteger, TSDeviceAIAuthStream) {
    TSDeviceAIAuthStreamInvalid = 0,
    TSDeviceAIAuthStreamDeviceToCloud = 1,
    TSDeviceAIAuthStreamCloudToDevice = 2,
    TSDeviceAIAuthStreamSpeechResult = 3,
    TSDeviceAIAuthStreamPaymentResult = 4,
};

/** @brief TSDeviceAISetting @chinese 设置字段 */
typedef NS_ENUM(NSInteger, TSDeviceAISetting) {
    TSDeviceAISettingInvalid = 0,
    TSDeviceAISettingWakeMode = 1,
    TSDeviceAISettingImageResolution = 2,
    TSDeviceAISettingKeyBinding = 3,
};

/** @brief TSDeviceAISettingSource @chinese 证据来源 */
typedef NS_ENUM(NSInteger, TSDeviceAISettingSource) {
    TSDeviceAISettingSourceUnknown = 0,
    TSDeviceAISettingSourceAck = 1,
    TSDeviceAISettingSourceCache = 2,
    TSDeviceAISettingSourceFreshRead = 3,
    TSDeviceAISettingSourceReport = 4,
};

/** @brief TSDeviceAIMetric @chinese 逐项授权的最小数据 */
typedef NS_ENUM(NSInteger, TSDeviceAIMetric) {
    TSDeviceAIMetricInvalid = 0,
    TSDeviceAIMetricSleep = 1,
    TSDeviceAIMetricHeartRateVariability = 2,
    TSDeviceAIMetricActivity = 3,
};

/** @brief TSDeviceAIIdentity @chinese 原认领上的服务尝试 */
@protocol TSDeviceAIIdentity <NSObject>
/** @brief claimID @chinese 原认领 */
@property (nonatomic, copy, readonly) NSUUID *claimID;
/** @brief serviceID @chinese 原服务标识 */
@property (nonatomic, copy, readonly) NSString *serviceID;
/** @brief attemptID @chinese 鉴权尝试 */
@property (nonatomic, copy, readonly) NSUUID *attemptID;
/** @brief revision @chinese 源端版本 */
@property (nonatomic, assign, readonly) NSUInteger revision;
@end

/** @brief TSDeviceAIAuthEvent @chinese 在线身份及载荷 */
@protocol TSDeviceAIAuthEvent <NSObject>
/** @brief identity @chinese 原尝试 */
@property (nonatomic, strong, readonly) id<TSDeviceAIIdentity> identity;
/** @brief status @chinese 授权阶段 */
@property (nonatomic, assign, readonly) TSDeviceAIAuthState status;
/** @brief data @chinese 仅原服务使用的数据 */
@property (nonatomic, copy, readonly, nullable) NSData *data;
@end

/** @brief TSDeviceAIEarState @chinese 同代耳机状态 */
@protocol TSDeviceAIEarState <NSObject>
/** @brief claimID @chinese 原认领 */
@property (nonatomic, copy, readonly) NSUUID *claimID;
/** @brief revision @chinese 观察版本 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief leftWorn @chinese 左耳佩戴三态 */
@property (nonatomic, assign, readonly) TSDeviceAISupport leftWorn;
/** @brief rightWorn @chinese 右耳佩戴三态 */
@property (nonatomic, assign, readonly) TSDeviceAISupport rightWorn;
@end

/** @brief TSDeviceAIAuthHandler @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIAuthHandler)(id<TSDeviceAIAuthEvent> _Nullable value, NSError * _Nullable error);
/** @brief TSDeviceAIEarHandler @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIEarHandler)(id<TSDeviceAIEarState> _Nullable value, NSError * _Nullable error);
/** @brief Online transport @chinese 仅原认领的在线鉴权与播放控制 */
@protocol TSDeviceAIAuthenticationTransport <TSDeviceAIConnection>
/** @brief Observe authentication for claim
 * @chinese 原子订阅并重放快照和间隙事件
 * @param claimID Original claim / 原认领
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeAuthenticationForClaim:(NSUUID *)claimID handler:(TSDeviceAIAuthHandler)handler;
/** @brief Send authentication data
 * @chinese 验证服务、尝试和认领后发送
 * @param event Input fixed at entry / 调用时固定的输入
 * @param claimID Original claim / 原认领
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)sendAuthenticationData:(id<TSDeviceAIAuthEvent>)event forClaim:(NSUUID *)claimID completion:(TSDeviceAICompletionBlock)completion;
/** @brief Authenticate service
 * @chinese 托管鉴权只启动同次尝试一次
 * @param identity Input fixed at entry / 调用时固定的输入
 * @param claimID Original claim / 原认领
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)authenticateService:(id<TSDeviceAIIdentity>)identity forClaim:(NSUUID *)claimID completion:(TSDeviceAICompletionBlock)completion;
/** @brief Set provider managed playback
 * @chinese 设置当前播放归属
 * @param enabled Input fixed at entry / 调用时固定的输入
 * @param claimID Original claim / 原认领
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)setProviderManagedPlayback:(BOOL)enabled forClaim:(NSUUID *)claimID completion:(TSDeviceAICompletionBlock)completion;
/** @brief Query earbuds for claim
 * @chinese 只读原认领的佩戴状态
 * @param claimID Original claim / 原认领
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)queryEarbudsForClaim:(NSUUID *)claimID completion:(TSDeviceAIEarHandler)completion;
/** @brief Observe earbuds for claim
 * @chinese 仅取消本次观察
 * @param claimID Original claim / 原认领
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeEarbudsForClaim:(NSUUID *)claimID handler:(TSDeviceAIEarHandler)handler;
@end

/** @brief TSDeviceAIOfflineEvent @chinese 来源从进入原队列时固定 */
@protocol TSDeviceAIOfflineEvent <NSObject>
/** @brief operation @chinese 原消费者 */
@property (nonatomic, strong, readonly) id<TSDeviceAIOperationToken> operation;
/** @brief handshakeID @chinese 原握手 */
@property (nonatomic, copy, readonly) NSUUID *handshakeID;
/** @brief sequence @chinese 流内去重序号 */
@property (nonatomic, assign, readonly) NSUInteger sequence;
/** @brief stream @chinese 方向及消费者 */
@property (nonatomic, assign, readonly) TSDeviceAIAuthStream stream;
/** @brief payload @chinese 仅限传输层 */
@property (nonatomic, copy, readonly, nullable) NSData *payload;
/** @brief status @chinese 本次授权证据 */
@property (nonatomic, assign, readonly) TSDeviceAIAuthState status;
/** @brief newlyAuthorized @chinese 本次明确新增 */
@property (nonatomic, assign, readonly) BOOL newlyAuthorized;
@end

/** @brief TSDeviceAIOfflineHandler @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIOfflineHandler)(id<TSDeviceAIOfflineEvent> _Nullable value, NSError * _Nullable error);
/** @brief Independent offline transport @chinese 独立收发，按消费用途分别失效 */
@protocol TSDeviceAIOfflineAuthorizing <TSDeviceAIOperationProviding>
/** @brief Begin offline authorization
 * @chinese 先绑定原接收者，成功返回后才能启动云端
 * @param operation Original operation token / 原独立操作凭证
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)beginOfflineAuthorization:(id<TSDeviceAIOperationToken>)operation handler:(TSDeviceAIOfflineHandler)handler;
/** @brief Send offline packet
 * @chinese 发送回执只证明本地受理
 * @param packet Input fixed at entry / 调用时固定的输入
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)sendOfflinePacket:(id<TSDeviceAIOfflineEvent>)packet operation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAICompletionBlock)completion;
/** @brief Read offline authorization
 * @chinese 读取当前离线授权
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)readOfflineAuthorization:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAIOfflineHandler)completion;
/** @brief Authorize offline speech
 * @chinese 等待原操作的新授权位，写入应答不能替代
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)authorizeOfflineSpeech:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAIOfflineHandler)completion;
@end

/** @brief Independent cloud transport @chinese 独立云端端口，不依赖设备实现 */
@protocol TSDeviceAIOfflineCloud <NSObject>
/** @brief Bind handshake
 * @chinese 按原握手和用途安装接收者
 * @param operation Original operation token / 原独立操作凭证
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)bindHandshake:(id<TSDeviceAIOperationToken>)operation handler:(TSDeviceAIOfflineHandler)handler;
/** @brief Start handshake
 * @chinese 同一握手只启动一次
 * @param handshakeID Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)startHandshake:(NSUUID *)handshakeID completion:(TSDeviceAICompletionBlock)completion;
/** @brief Receive device packet
 * @chinese 只接收本握手的有源数据
 * @param packet Input fixed at entry / 调用时固定的输入
 * @param handshakeID Input fixed at entry / 调用时固定的输入
 */
- (void)receiveDevicePacket:(id<TSDeviceAIOfflineEvent>)packet handshake:(NSUUID *)handshakeID;
/** @brief Cancel handshake
 * @chinese 最后使用者撤销后限时排空
 * @param handshakeID Input fixed at entry / 调用时固定的输入
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)cancelHandshake:(NSUUID *)handshakeID completion:(TSDeviceAICompletionBlock)completion;
@end

/** @brief TSDeviceAISettingIntent @chinese 串行写入的原意图 */
@protocol TSDeviceAISettingIntent <NSObject>
/** @brief field @chinese 字段 */
@property (nonatomic, assign, readonly) TSDeviceAISetting field;
/** @brief value @chinese 唤醒零或一，清晰度零至五，按键为已声明动作 */
@property (nonatomic, assign, readonly) NSInteger value;
/** @brief keyIdentifier @chinese 仅按键必填 */
@property (nonatomic, copy, readonly, nullable) NSString *keyIdentifier;
/** @brief manual @chinese 手动优先 */
@property (nonatomic, assign, readonly) BOOL manual;
/** @brief sequence @chinese 该字段的意图序号 */
@property (nonatomic, assign, readonly) NSUInteger sequence;
@end

/** @brief TSDeviceAISettingResult @chinese 区分实际读取和缓存 */
@protocol TSDeviceAISettingResult <NSObject>
/** @brief operationID @chinese 原操作 */
@property (nonatomic, copy, readonly) NSUUID *operationID;
/** @brief intent @chinese 原字段和目标 */
@property (nonatomic, strong, readonly) id<TSDeviceAISettingIntent> intent;
/** @brief source @chinese 证据来源 */
@property (nonatomic, assign, readonly) TSDeviceAISettingSource source;
/** @brief revision @chinese 原设备版本 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief value @chinese 实际值，未知为空 */
@property (nonatomic, copy, readonly, nullable) NSNumber *value;
/** @brief accepted @chinese 明确受理 */
@property (nonatomic, assign, readonly) BOOL accepted;
@end

/** @brief TSDeviceAISettingReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAISettingReply)(id<TSDeviceAISettingResult> _Nullable value, NSError * _Nullable error);
/** @brief Settings @chinese 单设备单字段串行 */
@protocol TSDeviceAISettingsProviding <TSDeviceAIOperationProviding>
/** @brief Read setting
 * @chinese 读指定字段
 * @param field Input fixed at entry / 调用时固定的输入
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)readSetting:(TSDeviceAISetting)field operation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAISettingReply)completion;
/** @brief Write setting
 * @chinese 写前复核最新意图及原操作
 * @param intent Input fixed at entry / 调用时固定的输入
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)writeSetting:(id<TSDeviceAISettingIntent>)intent operation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAISettingReply)completion;
/** @brief Observe setting
 * @chinese 仅回放当前代有效事实
 * @param field Input fixed at entry / 调用时固定的输入
 * @param operation Original operation token / 原独立操作凭证
 * @param handler Events until termination / 终止前按序交付
 * @return Subscription, or nil on rejection / 订阅凭证，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeSetting:(TSDeviceAISetting)field operation:(id<TSDeviceAIOperationToken>)operation handler:(TSDeviceAISettingReply)handler;
@end

/** @brief TSDeviceAIReadWindow @chinese 原时区内逐项请求，服务方复核授权 */
@protocol TSDeviceAIReadWindow <NSObject>
/** @brief metric @chinese 数据项 */
@property (nonatomic, assign, readonly) TSDeviceAIMetric metric;
/** @brief interval @chinese 左闭右开区间 */
@property (nonatomic, copy, readonly) NSDateInterval *interval;
/** @brief timeZone @chinese 请求时区 */
@property (nonatomic, copy, readonly) NSTimeZone *timeZone;
/** @brief grantID @chinese 原授权标识 */
@property (nonatomic, copy, readonly) NSUUID *grantID;
@end

/** @brief TSDeviceAIReadResult @chinese 最小只读摘要 */
@protocol TSDeviceAIReadResult <NSObject>
/** @brief window @chinese 对应请求 */
@property (nonatomic, strong, readonly) id<TSDeviceAIReadWindow> window;
/** @brief totalSleepDuration @chinese 首选夜间段或日汇总，单位秒 */
@property (nonatomic, copy, readonly, nullable) NSNumber *totalSleepDuration;
/** @brief deepSleepPercentage @chinese 深睡百分比 */
@property (nonatomic, copy, readonly, nullable) NSNumber *deepSleepPercentage;
/** @brief remPercentage @chinese 快速眼动百分比 */
@property (nonatomic, copy, readonly, nullable) NSNumber *remPercentage;
/** @brief remDuration @chinese 快速眼动秒数 */
@property (nonatomic, copy, readonly, nullable) NSNumber *remDuration;
/** @brief remCount @chinese 快速眼动次数 */
@property (nonatomic, copy, readonly, nullable) NSNumber *remCount;
/** @brief awakePercentage @chinese 清醒百分比 */
@property (nonatomic, copy, readonly, nullable) NSNumber *awakePercentage;
/** @brief avgValue @chinese 心率变异日均值 */
@property (nonatomic, copy, readonly, nullable) NSNumber *avgValue;
/** @brief baseline @chinese 同单位原基线 */
@property (nonatomic, copy, readonly, nullable) NSNumber *baseline;
/** @brief steps @chinese 活动步数 */
@property (nonatomic, copy, readonly, nullable) NSNumber *steps;
/** @brief exercisesDuration @chinese 锻炼时长秒数 */
@property (nonatomic, copy, readonly, nullable) NSNumber *exercisesDuration;
/** @brief calories @chinese 原始卡路里 */
@property (nonatomic, copy, readonly, nullable) NSNumber *calories;
/** @brief error @chinese 分项缺失或错误 */
@property (nonatomic, copy, readonly, nullable) NSError *error;
/** @brief sourceRevision @chinese 证据版本 */
@property (nonatomic, assign, readonly) NSUInteger sourceRevision;
@end

/** @brief TSDeviceAIReadReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIReadReply)(NSArray<id<TSDeviceAIReadResult>> * _Nullable value, NSError * _Nullable error);
/** @brief Read-only authorized inputs @chinese 不依赖会话，不更新同步游标 */
@protocol TSDeviceAIGuidanceProviding <TSDeviceAIOperationProviding>
/** @brief Read guidance inputs
 * @chinese 逐项鉴权取最小摘要，禁止同步副作用
 * @param windows Input fixed at entry / 调用时固定的输入
 * @param operation Original operation token / 原独立操作凭证
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)readGuidanceInputs:(NSArray<id<TSDeviceAIReadWindow>> *)windows operation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAIReadReply)completion;
@end


NS_ASSUME_NONNULL_END
