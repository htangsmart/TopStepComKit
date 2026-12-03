#import <Foundation/Foundation.h>
#import "TSAIDeviceCommandResult.h"

@class TSAIContext;
@class TSAIChatContent;
@protocol TSAIDeviceBridge;

NS_ASSUME_NONNULL_BEGIN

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
- (instancetype)initWithContext:(TSAIContext *)context deviceBridge:(id<TSAIDeviceBridge>)deviceBridge;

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
/** @brief Preserve an admitted recording start across its own chat stop.
 *  @chinese 在本次录制主动停聊时保留已受理的录音或录像收据。
 *  @param request Original receipt / 原始收据。
 *  @return Whether this exact handoff was armed / 是否已登记该原始交接。 */
- (BOOL)prepareRecordingHandoff:(TSAIDeviceCommandRequest *)request;
/** @brief Execute on behalf of an explicitly delegated source. @chinese 为委托来源执行设备命令。
 * @param request Receipt / 收据。 @param validation Host ownership / 宿主归属。
 * @param execute Transport / 设备通道。 @param completion Result / 真实回执。 */
- (void)handleClaimedCommand:(TSAIDeviceCommandRequest *)request validation:(BOOL (^)(void))validation
                     execute:(TSAIDeviceCommandExecution)execute completion:(void (^)(TSAIDeviceCommandResult *))completion;
@end

NS_ASSUME_NONNULL_END
