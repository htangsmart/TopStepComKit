#import <Foundation/Foundation.h>

#import "TSAIDeviceCommandRequest.h"
@class TSAIChatContent;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Optional source of neutral device commands
 * @chinese 可选的中立设备指令来源
 */
@protocol TSAIDeviceCommandSource <NSObject>

/**
 * @brief Receives each parsed command on the main thread
 * @chinese 在主线程接收每次解析后的指令
 * @discussion
 * [EN]: Core validates Context and device before execution.
 * [CN]: 执行前由 Core 校验 Context 与设备。
 * @note
 * [EN]: Nil disables forwarding, not the cloud's spoken claims.
 * [CN]: nil 关闭转发，不代表云端停止播报执行声明。
 */
@property (nonatomic, copy, nullable) void (^deviceCommandHandler)(TSAIDeviceCommandRequest *request);

/**
 * @brief Verify the command's source task before device execution
 * @chinese 执行设备动作前检查指令的来源任务
 * @param taskIdentifier
 * EN: Source task to verify.
 * CN: 要校验的来源任务。
 * @return
 * EN: YES only for the active task.
 * CN: 仅活动任务返回 YES。
 */
- (BOOL)isDeviceCommandTaskActive:(NSString *)taskIdentifier;

/**
 * @brief Check an already accepted command's source authorization
 * @chinese 检查已受理指令的来源授权是否仍有效
 * @param taskIdentifier
 * EN: Previously active source task.
 * CN: 接收时活动的来源任务。
 * @return
 * EN: YES while active or normally completed, but not explicitly cancelled.
 * CN: 活动或正常完成且未明确取消时返回 YES。
 */
- (BOOL)isDeviceCommandTaskAuthorized:(NSString *)taskIdentifier;

@optional
/** @brief Opt into host execution for this activation. Defaults to automatic execution.
 *  @chinese 本次激活是否由宿主领取命令，未实现时沿用自动执行。 */
@property (nonatomic, readonly) BOOL delegatesDeviceCommandsToHost;

@end

/** @brief Source that explicitly delegates provider-verified hardware intents to a host.
 *  @chinese 显式委托宿主执行已确认原轮设备意图的来源。 */
@protocol TSAIClaimedDeviceCommandSource <NSObject>
/** @brief Bind activation and device at recognition time. @chinese 识别时绑定激活和设备身份。 */
@property (atomic, copy, nullable) BOOL (^bindDeviceCommandReceipt)(TSAIDeviceCommandRequest *request);
/** @brief Look up a recognized receipt. @chinese 查询已登记的原始识别收据。
 *  @param content Recognized content / 识别内容。 @return Receipt or nil / 收据或空。 */
- (nullable TSAIDeviceCommandRequest *)deviceCommandReceiptForContent:(TSAIChatContent *)content;
/** @brief Verify receipt and source round. @chinese 核实收据和原轮授权。
 *  @param request Receipt / 收据。 @param accepted Already admitted / 是否已受理。
 *  @return Source authorization / 来源授权状态。 */
- (BOOL)authorizesDeviceCommandReceipt:(TSAIDeviceCommandRequest *)request accepted:(BOOL)accepted;
@optional
/** @brief Pause or resume normal chat timers for an admitted shutter command.
 *  @chinese 普通拍照获准执行或结算时，暂停或恢复原轮的常规对话计时。
 *  @param pending Whether the command is in flight / 设备命令是否正在执行。
 *  @param receipt Original provider receipt / 提供方签发的原始收据。 */
- (void)setPhotoCapturePending:(BOOL)pending forReceipt:(TSAIDeviceCommandRequest *)receipt;
/** @brief Allow a provider-issued receipt without a vendor question ID for a specific action.
 *  @chinese 指定动作可使用来源已登记但缺少题号的收据，默认仍要求题号。
 *  @param type Device action / 设备动作。
 *  @return Whether this source supports such receipts / 来源是否支持该类收据。 */
- (BOOL)supportsDeviceCommandWithoutQuestionIdentifier:(TSAIDeviceCommandType)type;
@end

NS_ASSUME_NONNULL_END
