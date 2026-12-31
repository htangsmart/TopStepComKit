#import <Foundation/Foundation.h>
#import "TSAIDeviceCommandResult.h"
#import "TSAITaskContract.h"

@class TSAIContext;
@class TSAIChatContent;
@protocol TSAICommandEnvironment;

NS_ASSUME_NONNULL_BEGIN

/** @brief Request a stop for a registered command only.
 *  @chinese 仅为已登记命令发起原聊天停聊。 */
@protocol TSAICommandChatStopping <NSObject>
/** @brief Atomically check the source and request an actual provider stop.
 *  @chinese 核验原操作与停聊归属后实际请求供应商停聊。
 *  @param operation Original chat operation / 原聊天操作。
 *  @param completion Stop acceptance only / 仅表示停聊是否受理。 */
- (void)stopChatForCommandOperation:(id<TSAITransaction>)operation completion:(TSAITransactionReply)completion;
@end

/**
 * @brief Validates device command ownership before execution
 * @chinese 执行前校验设备指令所有权
 */
@interface TSAIDeviceCommandCoordinator : NSObject

/**
 * @brief Actual command result observer
 * @chinese 指令真实结果观察回调
 * @discussion
 * [EN]: Runs on the main thread.
 * [CN]: 在主线程执行。
 * @note
 * [EN]: Cloud reply text never counts as device success.
 * [CN]: 云端文本不作为设备成功依据。
 */
@property (nonatomic, copy, nullable) void (^onResult)(TSAIDeviceCommandResult *result);

/**
 * @brief Construct a coordinator for one activation
 * @chinese 为一次激活创建协调器
 * @param context
 * EN: Owning Context.
 * CN: 所属 Context。
 * @param deviceBridge
 * EN: Current device bridge.
 * CN: 当前设备桥。
 * @return
 * EN: New coordinator.
 * CN: 新协调器。
 */
- (instancetype)initWithContext:(TSAIContext *)context deviceBridge:(id<TSDeviceAIScopedSession, TSDeviceAICapabilityProviding>)deviceBridge;

/**
 * @brief Validate and execute a command
 * @chinese 校验并执行指令
 * @param request
 * EN: Source command.
 * CN: 来源指令。
 */
- (void)handleCommand:(TSAIDeviceCommandRequest *)request;

/** @brief Whether a source delegates commands in this activation. @chinese 当前来源是否委托设备命令。 */
@property (nonatomic, readonly) BOOL supportsClaimedDeviceCommands;
/** @brief Frozen automatic route for this activation. @chinese 当前激活是否使用自动执行通道。 */
@property (nonatomic, readonly) BOOL usesAutomaticDeviceCommands;
/** @brief Look up an original receipt. @chinese 获取在识别时签发的收据。
 * @param type Hardware action / 设备动作。 @param content Original recognition / 识别内容。
 * @return Verified receipt or nil / 已验证收据或空。 */
- (nullable TSAIDeviceCommandRequest *)prepareDeviceCommand:(TSAIDeviceCommandType)type forContent:(TSAIChatContent *)content;
/** @brief Verify the original recognition before ringing the phone locally.
 *  @chinese 在手机响铃前核实查找意图属于当前设备、激活代次与原轮。
 *  @param content Original recognition / 原始识别内容。
 *  @return Whether the source still authorizes this intent / 来源是否仍授权此意图。 */
- (BOOL)canHandleFindPhoneForContent:(TSAIChatContent *)content;
/** @brief Authority owned by the Context. @chinese 由 Context 持有的原桥与原任务接点。 */
@property (nonatomic, weak, nullable) id<TSAICommandEnvironment> commandEnvironment;
/** @brief Authorize a recognized action. @chinese 用领取号和业务决定执行原动作。
 * @param executionID Receipt UUID / 识别收据编号。
 * @param decision Host decision / 业务决定。
 * @param completion One terminal report / 唯一终态报告。 */
- (void)executeClaimedDeviceCommand:(NSUUID *)executionID decision:(TSAICommandDecision)decision
                         completion:(TSAITransactionReply)completion;
/** @brief Receive the original provider and business completion separately from device release.
 *  @chinese 独立接收原供应商及业务完成凭证，与设备释放凭证分开校验。
 *  @param operation Original chat operation / 原聊天操作。
 *  @param taskID Original public task identifier / 原公开任务号。
 *  @param inputClosed Confirmation from the original input / 原输入关闭证据。
 *  @param error Provider or business failure / 供应商或业务失败。 */
- (void)didFinishChatBusinessForOperation:(id<TSAITransaction>)operation taskID:(NSString *)taskID
                              inputClosed:(TSDeviceAIEvidence)inputClosed error:(nullable NSError *)error;
/** @brief Revoke pending commands on invalidation. @chinese 原激活失效时撤销全部待处理命令。 */
- (void)invalidateCommands;
@end

NS_ASSUME_NONNULL_END
