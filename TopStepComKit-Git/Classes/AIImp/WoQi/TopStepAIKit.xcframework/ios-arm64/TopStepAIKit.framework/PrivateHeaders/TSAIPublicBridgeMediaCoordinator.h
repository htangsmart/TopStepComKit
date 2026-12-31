#import <Foundation/Foundation.h>

@class TSAIContext, TSAIStartRequest, TSDeviceAIWatchFaceImageRequest;
@protocol TSDeviceAIScopedSession;

NS_ASSUME_NONNULL_BEGIN

/** @brief Official media services for one public bridge activation.
 * @chinese 为一次公共设备桥激活提供官方表盘业务及 Fit 设备翻译路由。 */
@interface TSAIPublicBridgeMediaCoordinator : NSObject

/** @brief Register SDK-owned device business routes. @chinese 注册本次激活的设备业务。
 * @param context Owning official Context / 当前官方上下文。
 * @param bridge Device bridge used for this activation / 本次激活的设备桥。
 * @param claimID Original claim / 原认领凭证
 * @return Coordinator retained by the adapter / 由适配器持有的协调器。 */
- (instancetype)initWithContext:(TSAIContext *)context bridge:(id<TSDeviceAIScopedSession>)bridge claimID:(NSUUID *)claimID;

/** @brief Associate a public admission ID with the original request. @chinese 登记受理时返回的原设备 ID。
 * @param request Original Context request / 原始请求。
 * @param sessionID ID issued by the device bridge / 设备桥分配的 ID。 */
- (void)beginRequest:(TSAIStartRequest *)request sessionID:(NSString *)sessionID;

/** @brief Deliver dual-end readiness even when the interpreter installed an override route.
 * @chinese 同传持有专属处理器时也按原请求交付双端就绪。
 * @param request Exact activated request / 刚完成双端准备的原请求。 */
- (void)didActivateContextRequest:(TSAIStartRequest *)request;

/** @brief Route Fit translation audio to its prepared interpreter. @chinese 将 Fit 翻译音频交给已准备的同传任务。
 * @param pcm New PCM samples / 增量音频。
 * @param request Original request / 原始请求。
 * @param sessionID Originating bridge ID / 原设备 ID。
 * @return YES when this coordinator owns this event / 本协调器负责此事件时返回 YES。 */
- (BOOL)receivePCM:(NSData *)pcm request:(TSAIStartRequest *)request sessionID:(NSString *)sessionID;

/** @brief Finalize the input for the matching interpreter. @chinese 结束原同传任务的输入。
 * @param request Original request / 原始请求。
 * @param sessionID Originating bridge ID / 原设备 ID。
 * @return YES when handled here / 由本对象处理时返回 YES。 */
- (BOOL)finishInputForRequest:(TSAIStartRequest *)request sessionID:(NSString *)sessionID;

/** @brief Update confirmed translation languages. @chinese 记录设备确认的翻译方向。
 * @param source Source language tag / 源语言。
 * @param request Exact request / 原始请求
 * @param target Target language tag / 目标语言。
 * @param sessionID Originating bridge ID / 原设备 ID。 */
- (void)receiveTranslationFrom:(NSString *)source to:(NSString *)target request:(TSAIStartRequest *)request sessionID:(NSString *)sessionID;

/** @brief Generate a preview for an exact device revision. @chinese 为设备指定的原版本生成预览。
 * @param preview Requested dimensions, prompt and revision / 设备尺寸、提示词和版本。
 * @param request Original request / 原始请求。
 * @param sessionID Originating bridge ID / 原设备 ID。 */
- (void)receivePreview:(TSDeviceAIWatchFaceImageRequest *)preview request:(TSAIStartRequest *)request sessionID:(NSString *)sessionID;

/** @brief Read the last delivered preview without waiting on the media queue.
 * @chinese 同步读取原表盘请求的已交付版本，不等待媒体队列。
 * @param request Exact device request / 设备发起的原请求。
 * @return The delivered revision, or zero if unavailable / 当前已交付的版本，尚未交付时为零。
 */
- (NSUInteger)deliveredWatchFaceRevisionForRequest:(TSAIStartRequest *)request;

/** @brief Cancel jobs owned by an interaction after device termination. @chinese 设备终止后取消原任务。
 * @param sessionID Originating bridge ID / 原设备 ID。 */
- (void)endSessionWithID:(NSString *)sessionID request:(TSAIStartRequest *)request;

/** @brief Remove this activation's handlers and cancel outstanding work. @chinese 注销本次激活的路由并取消任务。 */
- (void)invalidate;

@end
NS_ASSUME_NONNULL_END
