#import <TopStepInterfaceKit/TSDeviceAIIndependent.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Device-only transport owned by one Fit bridge.
 * @chinese 原 Fit 桥独占的设备侧传输，不签发操作，不认领会话。
 */
@interface TSFitAIOfflineTransport : NSObject

/**
 * @brief Bind to the original bridge's serial executor and operation registry.
 * @chinese 绑定原桥的串行队列和原凭证表，校验器弱引用原桥。
 * @param queue Serial bridge queue / 原桥串行队列
 * @param validator Check original operation and readiness / 校验原操作与当前连接
 * @return Transport for this connection / 本次连接的传输
 */
- (instancetype)initWithQueue:(dispatch_queue_t)queue
                    validator:(BOOL (^)(id<TSDeviceAIOperationToken> operation))validator;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/**
 * @brief Freeze the receiver at the first FitCloud callback.
 * @chinese 在厂商首个回调入口固定接收者。
 * @param data Bytes received from FitCloud / 厂商上行数据
 */
+ (void)receiveDevicePacket:(NSData *)data;

/**
 * @brief Capture a device payment request at the FitCloud ingress.
 * @chinese 在厂商入口同步核验支付触发来源，参数不进入事件与日志。
 * @param address Address supplied by the device / 厂商通知中的地址
 * @param bluetoothName Name supplied by the device / 厂商通知中的蓝牙名
 */
+ (void)receivePaymentRequestWithAddress:(NSString *)address bluetoothName:(NSString *)bluetoothName;

/**
 * @brief Observe payment evidence on the original bridge queue.
 * @chinese 仅为原就绪连接订阅支付触发变化，退场自动撤销。
 * @param generation Fit ready generation / Fit 业务就绪代次
 * @param didChange Recompute capabilities using a weak bridge reference / 弱引用原桥并刷新能力
 */
- (void)bindPaymentEvidenceForGeneration:(NSUInteger)generation didChange:(dispatch_block_t)didChange;

/**
 * @brief Verify the original device's payment request before issuing a token.
 * @chinese 签发支付操作前复核原设备和本代触发证据，账号权限由原桥另行核验。
 * @param generation Fit ready generation / Fit 业务就绪代次
 * @return YES only for a live device request / 仅在本代有效触发时返回真
 */
- (BOOL)hasPaymentEvidenceForGeneration:(NSUInteger)generation;

/**
 * @brief Bind a single speech or payment receiver before starting WP.
 * @chinese 握手启动前按语音、支付分别登记原接收者。
 * @param operation Original authorization / 原用途凭证
 * @param handler Ordered upstream packets / 按序上行的原始包
 * @return Subscription, nil if denied / 原订阅，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)beginOfflineAuthorization:(id<TSDeviceAIOperationToken>)operation
                                                        handler:(TSDeviceAIOfflineHandler)handler;

/**
 * @brief Send a cloud packet to the original device.
 * @chinese 校验同一握手后把云端包交给原设备。
 * @param packet Original downstream packet / 原下行包
 * @param operation Issued authorization / 原操作
 * @param completion Local submission result / 仅表示本地受理
 */
- (void)sendOfflinePacket:(id<TSDeviceAIOfflineEvent>)packet
                operation:(id<TSDeviceAIOperationToken>)operation
               completion:(TSDeviceAICompletionBlock)completion;

/**
 * @brief Reject direct authorization reads on Fit.
 * @chinese Fit 无独立授权位，不把唤醒值当作授权。
 * @param operation Issued authorization / 原操作
 * @param completion Unsupported result / 不支持错误
 */
- (void)readOfflineAuthorization:(id<TSDeviceAIOperationToken>)operation
                      completion:(TSDeviceAIOfflineHandler)completion;

/**
 * @brief Reject direct speech activation on Fit.
 * @chinese Fit 由独立云适配启动授权。
 * @param operation Issued authorization / 原操作
 * @param completion Unsupported result / 不支持错误
 */
- (void)authorizeOfflineSpeech:(id<TSDeviceAIOperationToken>)operation
                   completion:(TSDeviceAIOfflineHandler)completion;

/**
 * @brief Query the device wake setting.
 * @chinese 实读设备的唤醒状态。
 * @param field Requested field / 设置字段
 * @param operation Settings token / 设置凭证
 * @param completion Original query result / 查询结果
 */
- (void)readSetting:(TSDeviceAISetting)field operation:(id<TSDeviceAIOperationToken>)operation
         completion:(TSDeviceAISettingReply)completion;

/**
 * @brief Write wake mode and check its new readback.
 * @chinese 写入唤醒值并核对写后新读。
 * @param intent Original intent / 原始意图
 * @param operation Settings token / 设置凭证
 * @param completion Confirmed value or error / 经核对的结果或错误
 */
- (void)writeSetting:(id<TSDeviceAISettingIntent>)intent operation:(id<TSDeviceAIOperationToken>)operation
          completion:(TSDeviceAISettingReply)completion;

/**
 * @brief Observe confirmed wake readings.
 * @chinese 仅观察原设置凭证下有效的实读。
 * @param field Requested field / 设置字段
 * @param operation Settings token / 设置凭证
 * @param handler Confirmed values / 经核对的状态
 * @return Subscription, nil if denied / 原订阅，拒绝时为空
 */
- (nullable id<TSDeviceAISubscription>)observeSetting:(TSDeviceAISetting)field
                                           operation:(id<TSDeviceAIOperationToken>)operation
                                             handler:(TSDeviceAISettingReply)handler;

/**
 * @brief Drain the specified operation while retaining other consumers.
 * @chinese 只清理原操作，保留同握手其他消费者。
 * @param operation Original token / 原凭证
 * @param cancelled Cancellation flag / 是否取消
 * @param completion Drain status / 原通路排空结果
 */
- (void)drainOperation:(id<TSDeviceAIOperationToken>)operation cancelled:(BOOL)cancelled
            completion:(TSDeviceAICompletionBlock)completion;

/** @brief Retire only the original bridge. @chinese 原物理桥退场，拒绝后续操作。 */
- (void)invalidate;

@end

NS_ASSUME_NONNULL_END
