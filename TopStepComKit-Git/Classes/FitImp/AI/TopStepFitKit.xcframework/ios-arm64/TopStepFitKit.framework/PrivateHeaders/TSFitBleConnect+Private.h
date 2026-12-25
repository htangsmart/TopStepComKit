//
//  TSFitBleConnect+Private.h
//  TopStepFitKit
//

#import <TopStepFitKit/TSFitBleConnect.h>

@class TSFitBleScanSession;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Posted on the main queue with the expired business session as its object.
 * @chinese 业务会话失效后在主队列发送，通知对象为已失效的会话标识。
 */
FOUNDATION_EXPORT NSNotificationName const TSFitBusinessSessionDidEndNotification;

/** @brief Login fallback phases. @chinese 登录转重绑的互斥阶段。 */
typedef NS_ENUM(NSUInteger, TSFitBleFallbackPhase) {
    /** @brief No fallback. @chinese 没有登录转重绑任务。 */
    TSFitBleFallbackPhaseNone,
    /** @brief Await identity confirmation. @chinese 等待身份失效通知确认。 */
    TSFitBleFallbackPhaseAwaitingIdentity,
    /** @brief Await old connection exit. @chinese 已确认失效，等待旧连接退出。 */
    TSFitBleFallbackPhaseWaitingForDisconnect,
    /** @brief Await a new binding opportunity. @chinese 等待蓝牙、保护时间、扫描或收尾完成。 */
    TSFitBleFallbackPhaseWaitingForPeripheral,
    /** @brief Binding attempt in progress. @chinese 本层已经发起本轮绑定。 */
    TSFitBleFallbackPhaseBinding,
};

/** @brief Physical disconnect phases. @chinese 物理断开的互斥处理阶段。 */
typedef NS_ENUM(NSUInteger, TSFitBleDisconnectPhase) {
    /** @brief No pending disconnect. @chinese 没有等待物理断开。 */
    TSFitBleDisconnectPhaseNone,
    /** @brief Switch connections. @chinese 退出旧连接后继续当前连接请求。 */
    TSFitBleDisconnectPhaseSwitchingConnection,
    /** @brief Drain old connection events. @chinese 失败或主动断开后，等待旧连接通知排空。 */
    TSFitBleDisconnectPhaseCleaningUp,
};

/** @brief Shared internal connection state. @chinese 主实现及通知适配共享的私有声明。 */
@interface TSFitBleConnect ()

/** @brief Latest queued central edge. @chinese 最近入队的中心状态变化，用于跳过过时的开启动作。 */
@property (atomic, strong, nullable) NSObject *centralEdge;
/** @brief Last observed power loss. @chinese 本轮是否已处理蓝牙关闭。 */
@property (nonatomic, assign) BOOL handledPowerLoss;
/** @brief Operation identity. @chinese 请求更替、断开或注销时更换的标识。 */
@property (nonatomic, strong, nullable) NSObject *connectionOperation;
/** @brief Unclaimed restored connection. @chinese 系统已恢复但尚未核实归属的链路。 */
@property (nonatomic, assign) BOOL unclaimedConnection;
/** @brief Identity evidence timer. @chinese 等待本次恢复外设和身份的截止时间。 */
@property (nonatomic, strong, nullable) NSTimer *identityTimer;
/** @brief Frozen account. @chinese 当前请求已核实的用户。 */
@property (nonatomic, copy, nullable) NSString *requestedUser;
/** @brief Frozen device address. @chinese 当前请求规范化后的设备地址。 */
@property (nonatomic, copy, nullable) NSString *requestedAddress;
/** @brief Frozen device identifier. @chinese 由入参或已核实历史记录独立确定的设备标识。 */
@property (nonatomic, strong, nullable) NSUUID *requestedIdentifier;
/** @brief Quarantine after a failed release. @chinese 旧链释放超时后的隔离状态。 */
@property (nonatomic, assign) BOOL awaitingLinkRelease;
/** @brief Pending remote unbind. @chinese 当前解绑操作独立的完成回调。 */
@property (nonatomic, copy, nullable) TSCompletionBlock unbindCompletion;
/** @brief Unbind identity. @chinese 解绑异步结果的操作归属。 */
@property (nonatomic, strong, nullable) NSObject *unbindOperation;
/** @brief Waiting for an initial restore. @chinese 本次显式请求仍在等待初始中心状态，尚未发送连接命令。 */
@property (nonatomic, assign) BOOL checkingInitialRestore;
/** @brief Recovery verification timer. @chinese 在厂商通知缺失时重新核实是否需要继续。 */
@property (nonatomic, strong, nullable) NSTimer *recoveryCheckTimer;
/** @brief Actual reconnect attempts. @chinese 本次异常断开后实际发起的历史回连次数。 */
@property (nonatomic, assign) NSUInteger recoveryAttempts;
/** @brief Expects a recovery action. @chinese 已授权且正在等中心恢复或厂商回连。 */
@property (nonatomic, assign) BOOL recoveryPending;
/** @brief Peripheral from the current loss or failure event, for observation only.
 *  @chinese 本轮断链或失败通知中的外设，仅供观察静默重连，不作已连接凭据。 */
@property (nonatomic, strong, nullable) CBPeripheral *recoveryPeripheral;
/** @brief Consecutive passive checks, separate from active attempts.
 *  @chinese 连续观察静默回连的次数，不占主动重试额度。 */
@property (nonatomic, assign) NSUInteger passiveReviewCount;
/** @brief Waiting for an obsolete attempt. @chinese 等待旧连接退出的最晚时间。 */
@property (nonatomic, assign) NSTimeInterval residualBusyDeadline;
/** @brief In-flight operation timeout. @chinese 当前连接流程无终态时退出等待。 */
@property (nonatomic, strong, nullable) NSTimer *operationTimer;
/** @brief Binding acknowledged. @chinese 本次绑定已成功但尚未提交资料。 */
@property (nonatomic, assign) BOOL bindingConfirmed;
/** @brief Unverified binding. @chinese 上轮确认仍未核实，禁止重复弹框。 */
@property (nonatomic, assign) BOOL bindingUncertain;
/** @brief Temporary authorization limit. @chinese 首绑及重绑中断后的最晚续接时间。 */
@property (nonatomic, strong, nullable) NSTimer *authorizationTimer;
/** @brief Targeted scan identity. @chinese 当前连接定向扫描的所有者。 */
@property (nonatomic, strong, nullable) NSObject *targetScan;
/** @brief Previous binding timestamp. @chinese 发送绑定前该设备最后一次绑定的时间。 */
@property (nonatomic, copy, nullable) NSDate *previousBindTime;
/** @brief Queued vendor events. @chinese 保持排队中的厂商事件按先后顺序消费。 */
@property (nonatomic, assign) NSUInteger queuedVendorEvents;
/** @brief Awaiting safe upgrade exit. @chinese 升级期间等待安全退出的断开期限。 */
@property (nonatomic, strong, nullable) NSTimer *transferDisconnectTimer;
/** @brief DFU release deadline. @chinese 传输结束后等设备退出升级模式的截止时间。 */
@property (nonatomic, assign) NSTimeInterval dfuReleaseDeadline;
/** @brief Binding command in flight. @chinese 仅在当前实际下发的绑定命令内接收结果。 */
@property (nonatomic, assign) BOOL bindingInFlight;
/** @brief Successful login on this link. @chinese 本次物理连接已收到登录成功。 */
@property (nonatomic, assign) BOOL loginConfirmed;
/** @brief Diagnostic request sequence. @chinese 当前显式请求序号，仅用于匿名诊断。 */
@property (nonatomic, assign) NSUInteger requestSequence;
/** @brief Diagnostic link sequence. @chinese 当前物理连接序号，仅用于匿名诊断。 */
@property (nonatomic, assign) NSUInteger linkSequence;
/** @brief Interrupted history attempt. @chinese 蓝牙关闭打断的同用户历史连接仍待厂商释放。 */
@property (nonatomic, assign) BOOL interruptedHistoryAttempt;
/** @brief Target peripheral. @chinese 当前目标外设。 */
@property (nonatomic, strong, nullable) TSPeripheral *currentPeripheral;
/** @brief Connection parameters. @chinese 当前连接参数。 */
@property (nonatomic, strong, nullable) TSPeripheralConnectParam *connectParam;
/** @brief Request completion and identity. @chinese 本次请求回调，兼作独立请求身份。 */
@property (nonatomic, copy, nullable) TSCompletionBlock connectCompletionBlock;
/** @brief Persistent state listener. @chinese 持续连接状态监听。 */
@property (nonatomic, copy, nullable) TSBleConnectionStateBlock connectionStateDidChangedBlock;
/** @brief Last reported state. @chinese 最近一次对外上报的状态。 */
@property (nonatomic, assign) TSBleConnectionState currentConnectionState;
/** @brief Diagnostic start time. @chinese 仅用于诊断耗时的开始时间。 */
@property (nonatomic, assign) NSTimeInterval connectionDiagnosticStartTime;

/** @brief Fallback phase. @chinese 登录转重绑阶段，代替三个可矛盾的布尔量。 */
@property (nonatomic, assign) TSFitBleFallbackPhase fallbackPhase;
/** @brief Binding synchronization cleanup. @chinese 完整绑定后需清理同步游标，也标记本轮绑定。 */
@property (nonatomic, assign) BOOL shouldClearSyncCursorAfterBind;
/** @brief Recovery timer. @chinese 首次保护等待或扫描续轮的定时任务。 */
@property (nonatomic, strong, nullable) NSTimer *fallbackBindTimer;
/** @brief Initial recovery deadline. @chinese 首次保护等待截止时间，蓝牙恢复时保留。 */
@property (nonatomic, assign) NSTimeInterval fallbackBindReadyTime;

/** @brief Pending disconnect phase. @chinese 统一管理内部切换与失败收尾门禁。 */
@property (nonatomic, assign) TSFitBleDisconnectPhase disconnectPhase;
/** @brief Cleanup peripheral identity. @chinese 正在收尾的外设 UUID。 */
@property (nonatomic, strong, nullable) NSUUID *failedConnectionIdentifier;
/** @brief Cleanup generation. @chinese 防止旧收尾回调影响新一轮连接的序号。 */
@property (nonatomic, assign) NSUInteger failedConnectionCleanupIdentifier;
/** @brief User disconnect intent. @chinese 用户主动断开标记。 */
@property (nonatomic, assign) BOOL isUserDisconnect;
/** @brief User unbind intent. @chinese 用户主动解绑标记。 */
@property (nonatomic, assign) BOOL isUserUnbinding;
/** @brief User disconnect completion. @chinese 主动断开完成回调。 */
@property (nonatomic, copy, nullable) TSCompletionBlock userDisconnectCompletionBlock;

/** @brief Bluetooth readiness intent. @chinese 等待蓝牙就绪的意图，可独立于 timer 存在。 */
@property (nonatomic, assign) BOOL waitingForBluetoothReady;
/** @brief Initial readiness timeout. @chinese 初始蓝牙就绪等待任务。 */
@property (nonatomic, strong, nullable) NSTimer *bluetoothReadyTimer;
/** @brief Scan readiness replay used. @chinese 扫描未就绪后是否已重放一次。 */
@property (nonatomic, assign) BOOL hasReplayedScanAfterBluetoothReady;

/** @brief Scan lifecycle owner. @chinese 独立管理扫描、过滤、去重及结束回调。 */
@property (nonatomic, strong) TSFitBleScanSession *scanSession;

/** @brief Cancellable info result receiver. @chinese 可取消的设备信息结果接收任务。 */
@property (nonatomic, copy, nullable) dispatch_block_t peripheralInfoCompletion;
/** @brief Device info completed. @chinese 当前连接的设备信息查询已完成。 */
@property (nonatomic, assign) BOOL hasLoadedPeripheralInfo;
/**
 * @brief Identity of the current business session.
 * @chinese 当前业务会话的唯一标识。
 *
 * @discussion
 * [EN]: A fresh identity is issued after device preparation, even when reconnecting to the same device.
 * [CN]: 设备资料准备完成后分配新标识，同一台设备重连也会重新分配。
 *
 * @note
 * [EN]: Nil while requests are suspended. Capture before dispatch and check isConnected on the main thread.
 * [CN]: 业务暂停时为 nil。跨线程投递前保存本次标识，执行前还需在主线程检查 isConnected。
 */
@property (atomic, strong, nullable) NSObject *businessSession;

/**
 * @brief Most recently accepted physical connection event.
 * @chinese 最近接收的有效物理连接事件。
 *
 * @discussion
 * [EN]: Compare notification identities to ignore repeated delivery of the same event.
 * [CN]: 通过通知对象身份识别同一事件的重复投递，避免把同一外设的重连误判为重复事件。
 *
 * @note
 * [EN]: Initially nil. The connector does not retain the notification or the peripheral it carries.
 * [CN]: 初始为 nil。此属性不持有通知或其中的外设对象。
 */
@property (nonatomic, weak, nullable) NSNotification *lastConnectionEvent;

/** @brief Physical peripheral snapshot. @chinese SDK 当前物理外设快照。 */
@property (nonatomic, strong, nullable) CBPeripheral *sdkConnectedPeripheral;
/** @brief Latest physical RSSI. @chinese 物理连接最近一次 RSSI。 */
@property (nonatomic, strong, nullable) NSNumber *sdkConnectedPeripheralRSSI;
/** @brief File transfer ownership. @chinese OTA 文件传输占用标记。 */
@property (nonatomic, assign) BOOL isFileTransfering;
/** @brief Preparation begin seen. @chinese 本条物理连接已收到同步准备开始通知。 */
@property (nonatomic, assign) BOOL hasSeenPreparationBegin;
/** @brief Rearm reconnect after cleanup. @chinese 无显式请求的准备失败收尾后需重新武装回连。 */
@property (nonatomic, assign) BOOL shouldRearmAfterCleanup;
/** @brief Auto reconnect retry timer. @chinese 连接失败后按退避重新回连的定时任务。 */
@property (nonatomic, strong, nullable) NSTimer *autoReconnectRetryTimer;
/** @brief Retry number. @chinese 连上前已安排的回连重试次数，用于计算后台退避。 */
@property (nonatomic, assign) NSUInteger autoReconnectRetryCount;
/** @brief Background entered time. @chinese 最近一次进入后台的系统运行时间，判断近期是否在前台。 */
@property (nonatomic, assign) NSTimeInterval appBackgroundEnteredTime;

@end

/** @brief Internal event routing. @chinese 主实现与通知分类之间的内部事件入口。 */
@interface TSFitBleConnect (ConnectionInternal)

/**
 * @brief Replace the request identity after a verified connection boundary.
 * @chinese 确认连接发生切换后更新请求标识，不改变蓝牙连接状态。
 */
- (void)updateBusinessSession;

/** @brief Route the current request. @chinese 按当前事实选择连接路径。 */
- (void)continueCurrentConnectionRequest;
/** @brief Begin confirmed fallback. @chinese 启动已确认身份失效的重绑恢复。 */
- (void)beginRebinding;
/** @brief Resume confirmed fallback. @chinese 推进当前重绑恢复阶段。 */
- (void)continueRebinding;
/** @brief Schedule initial protection. @chinese 按原截止时间安排首次保护等待。 */
- (void)scheduleInitialRebind;
/** @brief Query active recovery. @chinese 判断是否已确认进入重绑。 @return Recovery is active / 是否正在恢复。 */
- (BOOL)isRebinding;
/** @brief Advance central state. @chinese 处理蓝牙中心状态变化。 */
- (void)handleBluetoothStateChange;
/** @brief Consume an observed central state. @chinese 处理入队时的中心状态。 @param state Observed state / 已观察状态。 */
- (void)handleObservedBluetoothState:(FITCLOUDBLECENTRALSTATE)state;
/** @brief Route physical disconnection. @chinese 按当前收尾状态和用户意图处理物理断开。 */
- (void)handlePhysicalDisconnect;
/** @brief Review an interrupted connection. @chinese 在通知丢失时按当前状态复核。 */
- (void)scheduleRecoveryCheck;
/** @brief Bound a running attempt. @chinese 为真实在途任务设置最晚复核期限。 */
- (void)armOperationTimer;
/** @brief Recheck the link after the transfer releases it. @chinese 传输归还通道后复核链路。 */
- (void)reviewTransferExit;
/** @brief Advance binding result. @chinese 根据绑定结果推进恢复或失败。 @param success Success / 是否成功。 @param error Error / 底层错误。 */
- (void)handleBindingResult:(BOOL)success error:(nullable NSError *)error;
/** @brief Resolve central state error. @chinese 映射蓝牙中心错误。 @param state State / 中心状态。 @return Mapped error / 统一错误。 */
- (NSError *)errorForBluetoothCentralState:(FITCLOUDBLECENTRALSTATE)state;
/** @brief Apply a connection transition. @chinese 主线程内编排状态迁移、收尾及请求回调。 @param state State / 目标状态。 @param error Error / 变化原因。 */
- (void)transitionConnectionToState:(TSBleConnectionState)state error:(nullable NSError *)error;
/** @brief Rearm reconnect if pending. @chinese 失败收尾完成后按需重新武装同用户历史回连。 */
- (void)rearmAutoReconnectIfNeeded;
/** @brief Schedule a backoff reconnect. @chinese 按前后台退避安排一次同用户历史回连。 @param reason Reason / 触发原因。 */
- (void)scheduleAutoReconnectRetryWithReason:(NSString *)reason;
/** @brief Run a pending retry now. @chinese 回到前台时重置退避并立即执行待定回连。 */
- (void)fireAutoReconnectRetryNowIfPending;
/** @brief Foreground within recent window. @chinese 判断 App 当前或近期是否处于前台。 @return Foreground recently / 是否近期前台。 */
- (BOOL)isAppForegroundRecently;
/** @brief Fail and clean up a connection. @chinese 设置收尾门禁后结束失败连接。 @param error Error / 失败原因。 */
- (void)failCurrentConnectionWithError:(NSError *)error;
/** @brief Load info after preparation. @chinese 在底层准备完成后推进设备信息查询。 */
- (void)loadPeripheralInfoIfNeeded;
/** @brief Query SDK readiness. @chinese 判断底层认证及准备是否完成。 @return SDK is ready / 底层是否就绪。 */
- (BOOL)isSDKConnectionReady;
/** @brief Match the physical target. @chinese 检查当前物理连接是否属于目标设备。 @return Match / 是否匹配。 */
- (BOOL)isSDKConnectedToTarget;
/** @brief Verify request identity. @chinese 核对请求参数是否仍然有效。 @return Same identity / 身份仍然一致。 */
- (BOOL)hasCurrentRequestIdentity;
/** @brief Resolve the recovered link. @chinese 复核恢复外设，禁止误断其他账号的链路。 */
- (void)resolveRestoredConnection;
/** @brief Update the target from SDK data. @chinese 将 SDK 快照补充到当前目标。 */
- (void)updateCurrentPeripheralFromSDK;
/** @brief Clear the physical snapshot. @chinese 清理物理连接及设备信息就绪快照。 */
- (void)clearSDKConnectedPeripheralSnapshot;
/** @brief Publish AI state. @chinese 发布对应连接状态的 AI 事件。 @param state State / 连接状态。 */
- (void)publishAIEventForConnectionState:(TSBleConnectionState)state;
/** @brief Log connection facts. @chinese 记录连接诊断快照。 @param event Event / 事件。 @param error Error / 错误。 */
- (void)logConnectionEvent:(NSString *)event error:(nullable NSError *)error;

@end

/** @brief Connection notification adapter. @chinese 统一管理通知订阅、分发与连接状态发布。 */
@interface TSFitBleConnect (ConnectionNotifications)

/** @brief Register SDK notifications. @chinese 注册当前连接器接收的 SDK 通知。 */
- (void)registerConnectionNotifications;
/** @brief Remove notification observers. @chinese 移除当前连接器持有的通知观察者。 */
- (void)removeConnectionNotifications;
/** @brief Deliver a transition on the main thread. @chinese 将状态变化投递到主线程状态迁移入口。 @param state State / 目标状态。 @param error Error / 变化原因。 */
- (void)dispatchConnectionState:(TSBleConnectionState)state error:(nullable NSError *)error;
/** @brief Publish an applied state. @chinese 向监听者发布主类已经完成迁移的状态。 @param state State / 当前状态。 @param error Error / 变化原因。 */
- (void)publishConnectionState:(TSBleConnectionState)state error:(nullable NSError *)error;
/** @brief Publish transport reset. @chinese 连接建立或断开时发布传输上下文重置通知。 @param state State / 连接状态。 */
- (void)publishTransportResetForConnectionState:(TSBleConnectionState)state;

@end

NS_ASSUME_NONNULL_END
