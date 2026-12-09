#import "TSBudsBleConnect.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Offline speech authorization for one physical connection.
 *  @chinese 单次物理连接的离线语音授权事务。 */
@interface TSBudsOfflineSpeechAuthorization : NSObject <AIBudsOnDeviceVoiceAssistantBridgePlugin>

/** @brief Device that owns this connection. @chinese 本连接所属的设备。 */
@property (nonatomic, strong, readonly) id<AIBudsDeviceConvertible> device;

/** @brief Observe the installed plugin before connecting. @chinese 在连接前观察厂商插件的真实握手。
 *  @param device EN: Target device. CN: 当前目标设备。
 *  @param plugin EN: Installed vendor bridge, if available. CN: 已安装的厂商插件，可为空。
 *  @return EN: New connection scope. CN: 当前连接独立的事务对象。 */
- (instancetype)initWithDevice:(id<AIBudsDeviceConvertible>)device plugin:(nullable id<AIBudsOnDeviceVoiceAssistantBridgePlugin>)plugin;

/** @brief Read the current device bit. @chinese 获取设备授权位。
 *  @param completion EN: One main-queue result. CN: 主队列单次结果。 */
- (void)getStateWithCompletion:(TSBudsOfflineSpeechAuthorizationStateBlock)completion;
/** @brief Join or start authorization. @chinese 加入或发起授权。
 *  @param completion EN: Confirmed result. CN: 已确认结果。 */
- (void)authorizeWithCompletion:(TSCompletionBlock)completion;
/** @brief Record a device observation. @chinese 记录本连接设备上报的授权位。
 *  @param services EN: Confirmed bitmap. CN: 设备上报的有效位图。 */
- (void)updateAuthorizedServices:(AIBudsAuthorizedServices)services;
/** @brief Process the speech-only terminal callback. @chinese 处理端侧语音鉴权终态。
 *  @param success EN: Reported success. CN: 厂商结果。
 *  @param error EN: Original error. CN: 原始错误。 */
- (void)receiveAuthorizationResult:(BOOL)success error:(nullable NSError *)error;
/** @brief End pending config calls. @chinese 配置接口清理时取消其等待者。 */
- (void)cancelPendingOperations;
/** @brief Release the connection and its waiters. @chinese 结束本连接及其等待者。 */
- (void)invalidate;
@end

@interface TSBudsBleConnect (OfflineSpeechAuthorization)
/** @brief Current physical connection scope. @chinese 当前物理连接的授权事务。 */
@property (atomic, strong, readonly, nullable) TSBudsOfflineSpeechAuthorization *offlineSpeechAuthorization;
@end

NS_ASSUME_NONNULL_END
