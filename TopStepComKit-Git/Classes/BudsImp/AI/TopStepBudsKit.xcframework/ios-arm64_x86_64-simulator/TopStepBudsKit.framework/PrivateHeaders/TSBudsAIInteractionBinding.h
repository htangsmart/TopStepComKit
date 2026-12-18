#import "TSBudsKitInit.h"
#import <TopStepInterfaceKit/TSDeviceAICoordination.h>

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
};

// 仅返回稳定错误，不携带原始授权载荷。
static inline NSError *TSBudsAIBridgeError(TSBudsAIBridgeErrorCode code, NSString *description) {
    return [NSError errorWithDomain:@"TSBudsAIBridgeErrorDomain" code:code
                           userInfo:@{NSLocalizedDescriptionKey: description}];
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
/** @brief Whether the native claim was released. @chinese 已确认物理占用可释放。 */
@property (atomic, assign) BOOL closed;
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
