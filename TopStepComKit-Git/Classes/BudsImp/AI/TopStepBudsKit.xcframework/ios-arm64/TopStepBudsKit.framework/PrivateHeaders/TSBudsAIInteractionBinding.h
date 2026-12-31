#import "TSBudsKitInit.h"
#import <TopStepInterfaceKit/TSDeviceAICoordination.h>
#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, TSBudsAIBridgeErrorCode) {
    TSBudsAIBridgeErrorCodeNotReady = 2001,
    TSBudsAIBridgeErrorCodeInvalidConfiguration = 2002,
    TSBudsAIBridgeErrorCodeCancelled = 2003,
    TSBudsAIBridgeErrorCodeAuthorizationFailed = 2004,
    TSBudsAIBridgeErrorCodeAuthorizationTimeout = 2005,
    TSBudsAIBridgeErrorCodeManagedTransport = 2006,
    TSBudsAIBridgeErrorCodeUnsupportedRoute = 2007,
    TSBudsAIBridgeErrorCodeInvalidRequest = 2008,
    TSBudsAIBridgeErrorCodeBusy = 2009,
    TSBudsAIBridgeErrorCodeSessionTimeout = 2010,
    TSBudsAIBridgeErrorCodeTransportFailed = 2011,
    TSBudsAIBridgeErrorCodeAudioInterrupted = 2012,
    TSBudsAIBridgeErrorCodeGlassesAuthorizationTimeout = 2013,
    TSBudsAIBridgeErrorCodeWorkStateUnknown = 2014,
};

// 仅返回稳定错误，不携带原始授权载荷。
static inline NSError *TSBudsAIBridgeError(TSBudsAIBridgeErrorCode code, NSString *description) {
    return [NSError errorWithDomain:@"TSBudsAIBridgeErrorDomain" code:code
                           userInfo:@{NSLocalizedDescriptionKey: description}];
}

/**
 * @brief Read a defined work state from the original device.
 * @chinese 原设备未声明接口、缺少读取方法或返回未定义值时保留未知。
 * @param device Bound device / 原设备
 * @return Known vendor state or Unknown / 厂商有效状态或未知
 */
static inline AIBudsWorkState TSBudsOriginalWorkState(id<AIBudsDeviceConvertible> device) {
    if (![device conformsToProtocol:@protocol(AIBudsDeviceWorkStateAPI)] ||
        ![device respondsToSelector:@selector(workState)]) { return AIBudsWorkStateUnknown; }
    AIBudsWorkState state = [(id<AIBudsDeviceWorkStateAPI>)device workState];
    return state >= AIBudsWorkStateInitializing && state <= AIBudsWorkStateEchoTesting ? state : AIBudsWorkStateUnknown;
}

/**
 * @brief Check the call restriction for opening the on-site microphone.
 * @chinese 仅对声明工作状态接口的原设备强制核对通话互斥，不限制关麦。
 * @param device Bound device / 原设备
 * @return Supported if unrestricted, Unknown while awaiting the state / 可启动、未知待刷新或通话中禁止启动
 */
static inline TSDeviceAISupport TSBudsOnSiteCallPermission(id<AIBudsDeviceConvertible> device) {
    if (![device conformsToProtocol:@protocol(AIBudsDeviceWorkStateAPI)]) { return TSDeviceAISupportSupported; }
    AIBudsWorkState state = TSBudsOriginalWorkState(device);
    if (state == AIBudsWorkStateUnknown) { return TSDeviceAISupportUnknown; }
    return state == AIBudsWorkStateCalling ? TSDeviceAISupportUnsupported : TSDeviceAISupportSupported;
}

typedef void (^TSBudsAICommandCompletion)(BOOL success, NSError * _Nullable error);

/** @brief Native commands and ownership for one audio interaction. @chinese 管理一次音频交互的设备命令与独占权。 */
@interface TSBudsAIInteractionBinding : NSObject
/** @brief Runtime enforcing exclusive device access. @chinese Core 负责连接事实与跨桥独占权。 */
@property (nonatomic, strong) TSBudsKitInit *core;
/** @brief Device receiving the native commands. @chinese 命令绑定的原生设备。 */
@property (nonatomic, strong) id<AIBudsDeviceConvertible> device;
/** @brief Connection generation at acquisition. @chinese 创建绑定时的连接代次。 */
@property (nonatomic, assign) NSUInteger epoch;
/** @brief Unique claim on the native transport. @chinese 不可复用的物理占用标识。 */
@property (nonatomic, strong) NSUUID *owner;
/** @brief Scene and routing of the original request. @chinese 保留原请求对象身份。 */
@property (nonatomic, strong) TSAIDeviceCoordination *coordination;
/** @brief Last control-event sequence before admission. @chinese 启动前已入队控制事件的分界。 */
@property (nonatomic, assign) NSUInteger eventBoundary;
/** @brief Last excluded audio sequence. @chinese 本轮可接收音频的起始边界，不含该序号。 */
@property (nonatomic, assign) NSUInteger audioBoundary;
/** @brief Whether the device streams chat audio before acceptance. @chinese 设备是否在接纳对话前即开始传音。 */
@property (nonatomic, readonly) BOOL streamsChatAudioImmediately;
/** @brief PCM recipient for the bound request. @chinese 事件出口与激活标识冻结在原绑定上，迟到的帧不能找到新代理。 */
@property (nonatomic, copy, nullable) void (^pcmHandler)(NSData *pcm);
/** @brief Whether the start command was submitted. @chinese 区分待接受请求与已发送启动命令。 */
@property (nonatomic, assign) BOOL startSent;
/** @brief Whether the native start receipt is outstanding. @chinese 是否仍在等待设备启动回执。 */
@property (nonatomic, assign, readonly) BOOL startInFlight;
/** @brief Whether a stop command is awaiting its native receipt. @chinese 是否仍在等待设备停止回执。 */
@property (nonatomic, assign, readonly) BOOL stopInFlight;
/** @brief Whether the request is closing. @chinese 进入关闭后禁止再次启动。 */
@property (atomic, assign) BOOL ending;
/** @brief Whether input frames must be dropped. @chinese 取消后立即封闭原请求音频。 */
@property (atomic, assign) BOOL inputSealed;
/** @brief Whether the native onsite microphone serves this request. @chinese 现场采音使用独立开关麦命令，关麦后仍保留会话等待业务结果。 */
@property (nonatomic, readonly) BOOL usesOnSiteMicrophone;
/** @brief Called once when recording input closes after the last PCM. @chinese 停录确认后，在末段音频之后通知一次输入结束。 */
@property (nonatomic, copy, nullable) dispatch_block_t recordingInputEndHandler;
/** @brief Whether the device has already requested a recording stop. @chinese 原绑定是否已受理过设备停录请求。 */
@property (nonatomic, assign) BOOL receivedRecordingStopRequest;
/** @brief The device requested an acknowledgement to end its chat. @chinese 设备已请求结束对话，须由原绑定应答。 */
@property (nonatomic, assign) BOOL receivedChatStopRequest;
/** @brief Whether a recording close attempt failed or timed out. @chinese 原录音的关麦是否出现过失败或超时。 */
@property (nonatomic, assign, readonly) BOOL recordingCloseFailed;
/** @brief Check the original bridge subscription before retrying a late start.
 * @chinese 开麦成功回执迟到时，核对原桥的订阅是否仍有效。
 * @return YES if this binding can reclaim the microphone. / 原绑定仍可尝试重新占用麦克风时返回 YES。
 */
@property (nonatomic, copy, nullable) BOOL (^canRetryRecordingClose)(void);
/** @brief Notify the original owner after a failed or timed-out close finally succeeds.
 * @chinese 关麦失败或超时后，最终确认关闭时通知原会话一次。
 */
@property (nonatomic, copy, nullable) dispatch_block_t recordingDidClose;
/** @brief Whether the native claim was released. @chinese 已确认物理占用可释放。 */
@property (atomic, assign) BOOL closed;
/** @brief Confirmed physical release or never opened. @chinese 已证实物理释放或从未启动。 */
@property (nonatomic, assign, readonly) BOOL hardwareReleased;
/** @brief Whether the end event was delivered. @chinese 防止重复通知业务终态。 */
@property (nonatomic, assign) BOOL endEventDelivered;
/** @brief Buffer Opus chat input from the device start event. @chinese 从设备唤醒事件开始暂存本轮 Opus 对话音频。
 * @param queue Serial queue processing the start result. / 公共桥处理启动结果的串行队列。
 */
- (void)prepareImmediateChatInputOnQueue:(dispatch_queue_t)queue;
/** @brief Submit the original start command. @chinese 提交原场景的启动命令。
 * @param completion Native receipt. / 设备回执。
 */
- (void)startWithCompletion:(nullable TSBudsAICommandCompletion)completion;
/** @brief Release this native interaction. @chinese 结束本次交互并释放设备。
 * @param completion Native receipt. / 设备回执。
 */
- (void)endWithCompletion:(nullable TSBudsAICommandCompletion)completion;
/** @brief Close the microphone and retain the session. @chinese 关闭原会话的麦克风，保留本次占用。
 * @param completion Native receipt. / 设备回执。
 */
- (void)finishMicrophoneWithCompletion:(TSBudsAICommandCompletion)completion;
/** @brief Record an in-scope recording packet before filtering sealed or invalid PCM.
 * @chinese 收到本次录音数据时，在过滤封闭或无效的音频前登记设备已开麦。
 */
- (void)noteRecordingAudioObserved;
/** @brief Pin the first action to the original claim and transaction.
 * @chinese 首次绑定后拒绝任何其他认领或事务。
 * @param claimID Original claim / 原认领
 * @param transactionID Original transaction / 原事务
 * @return Whether this action belongs to the binding / 本动作是否归属原绑定
 */
- (BOOL)bindClaim:(NSUUID *)claimID transaction:(NSUUID *)transactionID;
/** @brief Match a termination with the stop already sent by this binding.
 * @chinese 只接受原动作已送达厂商之后入队的终止事件。
 * @param sequence Ingress sequence / 原始入口序号
 * @return Whether the stop is still awaiting evidence / 原停止动作是否仍在等证据
 */
- (BOOL)awaitsChatTerminationAtSequence:(NSUInteger)sequence;
/** @brief Track live work state changes during device-initiated chat.
 * @chinese 仅用原设备唤醒的本轮对话状态变化核对停聊。
 * @param state Native work state / 设备实报工作态
 * @param sequence Ingress sequence / 原始入口序号
 */
- (void)observeChatWorkState:(AIBudsWorkState)state sequence:(NSUInteger)sequence;
/** @brief Consume the native termination event. @chinese 接收原生结束事件。
 */
- (void)deviceDidEnd;
/** @brief Stop delivering PCM to the owner. @chinese 封闭原请求的输入。
 */
- (void)sealInput;
/** @brief Buffer or deliver the next decoded frame. @chinese 暂存或交付当前解码帧。
 * @param pcm Decoded PCM frame. / 解码帧。
 * @return YES when accepted. / 帧已接收时返回 YES。
 */
- (BOOL)receivePCM:(NSData *)pcm;
@end


NS_ASSUME_NONNULL_END
