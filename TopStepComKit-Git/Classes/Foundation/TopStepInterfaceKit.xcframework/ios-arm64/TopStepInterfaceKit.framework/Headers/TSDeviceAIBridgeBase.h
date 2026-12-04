#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeIntegration.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Native operations dispatched to a platform. @chinese 由设备平台执行的原生命令。 */
typedef NS_ENUM(NSInteger, TSDeviceAIBridgeAction) {
    TSDeviceAIBridgeActionReady, TSDeviceAIBridgeActionStart, TSDeviceAIBridgeActionAccept,
    TSDeviceAIBridgeActionReject, TSDeviceAIBridgeActionEnd, TSDeviceAIBridgeActionFailure,
    TSDeviceAIBridgeActionQuestion, TSDeviceAIBridgeActionAnswer, TSDeviceAIBridgeActionChat,
    TSDeviceAIBridgeActionTranslation, TSDeviceAIBridgeActionFinishRecording,
    TSDeviceAIBridgeActionPauseRecording, TSDeviceAIBridgeActionTranscript,
    TSDeviceAIBridgeActionStartPCM, TSDeviceAIBridgeActionAppendPCM, TSDeviceAIBridgeActionFinishPCM,
    TSDeviceAIBridgeActionCancelPCM, TSDeviceAIBridgeActionWatchFaceText, TSDeviceAIBridgeActionWatchFaceImage,
};

/** @brief Shared connection and session lifetime for SDK implementors.
 * @chinese SDK 平台共用的连接归属、设备交互及命令排序实现。
 */
@interface TSDeviceAIBridgeBase : NSObject <TSAIBridgeInterface, TSDeviceAIBridgeLifecycle>
/** @brief Serial native ingress and callback queue. @chinese 此连接的串行事件与回调队列。 */
@property (nonatomic, readonly) dispatch_queue_t bridgeQueue;
/** @brief Construct a bridge for a ready physical connection. @chinese 为就绪的物理连接构造唯一桥。
 * @param platformIdentifier Stable platform key / 平台标识。 @return Connection bridge / 连接桥。
 */
- (instancetype)initWithPlatformIdentifier:(NSString *)platformIdentifier;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
/** @brief Acquire the native consumer. @chinese 获取设备传输的独占接收权。
 * @param completion Native acquisition result / 获取结果。
 */
- (void)prepareForDelegateWithCompletion:(TSDeviceAICompletionBlock)completion;
/** @brief Release and drain the original native consumer. @chinese 结清原传输的在途命令并释放接收权。
 * @param completion Native cleanup result / 清理结果。
 */
- (void)detachFromDeviceWithCompletion:(TSDeviceAICompletionBlock)completion;
/** @brief Check whether the platform can display this Chat round before queuing text.
 * @chinese 在替换队列中的文本前核验该平台能否显示此轮 Chat。
 * @param roundIndex Zero-based Chat round / 从零开始的 Chat 轮次。
 * @return YES if this round can be admitted / 此轮是否可以入队。
 */
- (BOOL)supportsChatTextRound:(NSInteger)roundIndex;
/** @brief Execute one native command, completing at its transport boundary.
 *     PCM cancellation can interrupt a pending playback drain.
 * @chinese 执行设备命令并在本次传输真实完成时回调。启动和结束可能同时在途；取消播放可打断正在等待播完的命令。
 * @param action Native operation / 命令。
 * @param sessionID Assigned public ID, nil for readiness / 会话标识，就绪操作为空。
 * @param arguments Typed values from the public operation / 公开接口对应的实参。
 * @param completion Transport result / 设备传输结果。
 */
- (void)performDeviceAction:(TSDeviceAIBridgeAction)action sessionID:(nullable NSString *)sessionID
                  arguments:(NSDictionary<NSString *, id> *)arguments completion:(TSDeviceAICompletionBlock)completion;
/** @brief Admit an incoming request. @chinese 按连接独占规则受理原生请求。
 * @param coordination Native scene and route / 场景与路由。 @param sessionID Unique original ID / 唯一 ID。
 * @return YES when admitted, otherwise the caller must reject the device / 受理成功，否则平台负责原生拒绝。
 */
- (BOOL)receiveDeviceStartWithCoordination:(TSAIDeviceCoordination *)coordination sessionID:(NSString *)sessionID;
/** @brief Deliver device PCM. @chinese 交付设备 PCM。 @param pcm Decoded data / 解码数据。 @param sessionID Original ID / 原 ID。 */
- (void)receivePCM:(NSData *)pcm sessionID:(NSString *)sessionID;
/** @brief Mark end of input. @chinese 交付本轮输入结束。 @param sessionID Original ID / 原 ID。 */
- (void)receiveInputEndForSessionID:(NSString *)sessionID;
/** @brief Deliver a device control. @chinese 交付设备控制。 @param control Command / 控制。 @param sessionID Original ID / 原 ID。 */
- (void)receiveControl:(TSDeviceAIControl)control sessionID:(NSString *)sessionID;
/** @brief Deliver a preview request. @chinese 交付本版预览请求。 @param request Preview parameters / 预览参数。 @param sessionID Original ID / 原 ID。 */
- (void)receivePreview:(TSDeviceAIWatchFaceImageRequest *)request sessionID:(NSString *)sessionID;
/** @brief Deliver language metadata before its matching audio. @chinese 先于对应音频交付语言元数据。
 * @param source Source language / 源语言。 @param target Target language / 目标语言。 @param sessionID Original ID / 原 ID。
 */
- (void)receiveTranslationFrom:(NSString *)source to:(NSString *)target sessionID:(NSString *)sessionID;
/** @brief Close a session at the native boundary. @chinese 设备已终结该场景。
 * @param sessionID Original ID / 原 ID。 @param reason End reason / 结束原因。 @param error Native error / 设备错误。
 */
- (void)receiveEndForSessionID:(NSString *)sessionID reason:(TSDeviceAIEndReason)reason error:(nullable NSError *)error;
@end

NS_ASSUME_NONNULL_END
