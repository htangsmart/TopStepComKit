#import <Foundation/Foundation.h>
#import "TSAITaskContract.h"
#import "TSAIDeviceCommandCoordinator.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Verified chat and capability snapshot. @chinese 由原编排器核实的聊天与能力快照。 */
@interface TSAICommandOrigin : NSObject <NSCopying>
/** @brief Exact source transaction. @chinese 原聊天事务，保留对象身份。 */
@property (nonatomic, strong) id<TSAITransaction> operation;
/** @brief Public session. @chinese 本次会话公开编号。 */
@property (nonatomic, copy) NSString *sessionID;
/** @brief Original task. @chinese 本次业务任务。 */
@property (nonatomic, copy) NSString *taskID;
/** @brief Original turn. @chinese 原任务轮次。 */
@property (nonatomic, copy) NSUUID *turnID;
/** @brief Confirmed ordinary recording. @chinese 同类普通录制停止的已确认目标。 */
@property (nonatomic, copy, nullable) NSUUID *recordingID;
/** @brief Three-state album delivery requirement. @chinese 原装配的传图要求，未知时拒绝普通快门。 */
@property (nonatomic, assign) TSDeviceAISupport photoTransferRequired;
/** @brief Provider has a numeric volume channel. @chinese 原厂商使用数字音量通道。 */
@property (nonatomic, assign) BOOL usesTypedVolumeChannel;
/** @brief Explicit no-input route on the original operation. @chinese 原操作已明确指定无输入。 */
@property (nonatomic, assign) BOOL explicitlyNoInput;
/** @brief Check input closure against the registered route. @chinese 按原路由判定输入关闭凭证。
 * @param evidence Original input closure / 原输入关闭证明。
 * @return Whether closure is established / 是否已证明关闭。 */
- (BOOL)acceptsInputEvidence:(TSDeviceAIEvidence)evidence;
@end

/** @brief Context-bound command authority. @chinese 只读原身份并异步合并原停聊的内部接点。 */
@protocol TSAICommandEnvironment <NSObject>
/** @brief Exact original bridge. @chinese 原连接的设备命令桥。 */
@property (nonatomic, strong, readonly, nullable) id<TSDeviceAICommandExecuting, TSDeviceAIScopedSession> commandBridge;
/** @brief Capture the recognized turn. @chinese 从原收据取得已认领的本轮快照。
 * @param request Verified receipt / 已核验收据。
 * @return Current origin or nil / 有效快照或空。 */
- (nullable TSAICommandOrigin *)commandOriginForRequest:(TSAIDeviceCommandRequest *)request;
/** @brief Read the authority snapshot without waiting. @chinese 非阻塞核验原连接、账号、轮次和交接独占性。
 * @param origin Original task / 原任务。
 * @param afterHandoff Permit only its own stop / 只准原交接引起的停聊。
 * @return Whether the authority still holds / 当前是否有效。 */
- (BOOL)isCommandOriginCurrent:(TSAICommandOrigin *)origin afterHandoff:(BOOL)afterHandoff;
/** @brief Coalesce only the registered stop. @chinese 合并原任务停止，待预期终态和清退齐备再一次回报。
 * @param origin Original task / 原任务。
 * @param deadline Monotonic stop deadline / 停聊绝对单调截止。
 * @param completion Final drain evidence / 唯一清退报告。 */
- (void)drainChatForCommand:(TSAICommandOrigin *)origin deadline:(NSTimeInterval)deadline completion:(TSAIDrainReply)completion;
@end

/** @brief One accepted command and its cleanup. @chinese 一个命令的执行与原资源清退，全程在主队列归并。 */
@interface TSAICommandHandoff : NSObject
/** @brief Frozen command. @chinese 预检、登记与执行共用的命令。 */
@property (nonatomic, strong, readonly, nullable) id<TSDeviceAICommand> command;
/** @brief Still lacks cleanup evidence. @chinese 清退未确认，冻结后续冲突操作。 */
@property (nonatomic, assign, readonly) BOOL cleanupPending;
/** @brief Initialize a single receipt. @chinese 用唯一收据构造单次执行。
 * @param request Verified receipt / 来源收据。
 * @param origin Source transaction / 原事务。
 * @param environment Authority for this activation / 原激活的权限接点。
 * @param understandPhoto Deliver image to this turn / 本轮为识图请求。
 * @param acceptedAt Monotonic admission before dispatch / 入队前单调时间。
 * @param clock Monotonic seconds / 进程单调秒。
 * @return One command / 单次执行实例。 */
- (instancetype)initWithRequest:(TSAIDeviceCommandRequest *)request origin:(TSAICommandOrigin *)origin
                   environment:(id<TSAICommandEnvironment>)environment understandPhoto:(BOOL)understandPhoto
                    acceptedAt:(NSTimeInterval)acceptedAt clock:(NSTimeInterval (^)(void))clock;
/** @brief Preflight and submit once. @chinese 在原截止内只预检及提交一次。
 * @param validation Recheck original source / 复核原来源，转换后只保留原激活校验。
 * @param completion One device outcome / 唯一设备结果。 */
- (void)startWithValidation:(BOOL (^)(BOOL afterHandoff))validation
                 completion:(void (^)(TSAIDeviceCommandResult *result))completion;
/** @brief Revoke the original command. @chinese 撤销原命令并单独确认撤订和凭证清退。 */
- (void)cancel;
@end

NS_ASSUME_NONNULL_END
