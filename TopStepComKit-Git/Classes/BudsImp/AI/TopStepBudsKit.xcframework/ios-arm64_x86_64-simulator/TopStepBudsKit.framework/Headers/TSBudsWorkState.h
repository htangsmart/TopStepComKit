#import "TSBudsKitBase.h"
@class TSBudsBleConnect;

NS_ASSUME_NONNULL_BEGIN
/**
 * @brief Buds Core work-state observation owner.
 * @chinese Buds Core 工作状态的统一维护者。
 */
@interface TSBudsWorkState : TSBudsKitBase <TSWorkStateInterface>
/**
 * @brief Connection runtime that owns snapshot identity.
 * @chinese 提供快照身份的连接运行时。
 * @discussion
 * [EN]: Assigned before the SDK starts delivering events.
 * [CN]: 在 SDK 开始发送事件之前设置。
 * @note
 * [EN]: Weak reference; owned by the ComKit instance pool.
 * [CN]: 弱引用；生命周期由 ComKit 实例池持有。
 */
@property (nonatomic, weak, nullable) TSBudsBleConnect *connector;
/**
 * @brief Accept a source-validated event.
 * @chinese 接收已通过来源校验的工作状态事件。
 * @param payload
 * EN: State, device identifier, session and epoch captured at receipt.
 * CN: 接收时捕获的状态、设备标识、会话和连接代次。
 */
- (void)didReceiveWorkState:(NSDictionary<NSString *, id> *)payload;

/**
 * @brief Record an explicit stop request without confirming file persistence.
 * @chinese 记录显式停止请求，不确认文件已落盘。
 *
 * @param device
 * EN: Ready source device; call on the main queue before issuing the command.
 * CN: 已就绪的来源设备；发出命令前在主队列调用。
 *
 * @return
 * EN: Captured connection context, or nil when the device is no longer current.
 * CN: 捕获的连接上下文；设备已不是当前设备时为 nil。
 */
- (nullable NSDictionary<NSString *, id> *)recordStopRequestForDevice:(id<AIBudsDeviceConvertible>)device;

/**
 * @brief Retain a source-validated file-writing response as snapshot metadata.
 * @chinese 在快照元数据中保留已校验来源的正在写文件回复。
 *
 * @param context
 * EN: Context returned when the stop command was issued; stale contexts are ignored.
 * CN: 发出停止命令时返回的上下文；过期连接上下文会被忽略。
 *
 * @param error
 * EN: Original vendor writing-file error. Call on the main queue.
 * CN: 厂商原始写文件错误，在主队列调用。
 *
 * @discussion
 * [EN]: Metadata delivery preserves the state revision and observation timestamp.
 *       It is neither a new device state nor a file-completion event.
 * [CN]: 元数据交付保留状态版本与观测时间，既不是新设备状态，也不是文件完成事件。
 */
- (void)recordStopWritingForContext:(nullable NSDictionary<NSString *, id> *)context error:(NSError *)error;
@end
NS_ASSUME_NONNULL_END
