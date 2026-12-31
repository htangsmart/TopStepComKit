#import "TSBleManager.h"
#import "TSBleConnectOption.h"
#import "TSCmdDataReceiver.h"
#import "TSCommand.h"
#import "TSCommandDataWrapper.h"
#import "TSCommandDataParser.h"
#import "TSRequestManager.h"

@class TSMetaSecureSession;

/** @brief Resolve one complete binding reply on the BLE queue. @chinese 在蓝牙队列上确认一次完整绑定响应。
 * @return YES when the cancellation was claimed / 取消已被认领时返回 YES。 */
typedef BOOL (^TSMetaBindCancellationReview)(void);

@interface TSBleConnectOption ()
/** @brief Confirmed peer frame capacity including the header. @chinese 固件已确认的整帧容量，未知时为空。 */
@property (nonatomic, strong) NSNumber *maximumWireFrameLength;
/** @brief One-shot physical admission notification. @chinese 本次物理连接获准开始时通知一次。 */
@property (nonatomic, copy) dispatch_block_t connectionAdmitted;
@end

@interface TSCmdDataReceiver (SecureLink)
- (void)resumeAfterAuthenticationStep:(NSObject *)step;
- (void)discardAfterFailedAuthenticationStep:(NSObject *)step;
@end

@interface TSCommandRequest ()
@property (nonatomic, strong) NSObject *authenticationStep;
@property (nonatomic, copy) BOOL (^businessIdentityValidator)(void);
/** @brief Resolve the frozen fragments of a formal Bind reply. @chinese 判定正式绑定回复的不可变分片。 */
@property (nonatomic, copy) BOOL (^claimBindCancellationPayloads)(NSArray<NSData *> *payloads);
/**
 * @brief Capture the completed authentication step and its reply while assembling the final fragment.
 * @chinese 收齐最后一片时，在同一请求锁内保存认证步骤及回复。
 * @param packet Matched fragment / 匹配的分片
 * @param step Completed step, if any / 已完成的步骤
 * @param review Optional work to run after registering the step / 登记步骤后在锁外执行的判定
 */
- (void)handleReceivedResponse:(TSParsedPacket *)packet completedStep:(NSObject **)step
            cancellationReview:(TSMetaBindCancellationReview *)review;
- (BOOL)hasCompleteAuthenticationResponse;
@end

@interface TSBleWriteContext ()
@property (nonatomic, assign) BOOL authenticationFrame;
@property (atomic, assign) BOOL authenticationInvalidated;
/** @brief Claim a complete formal Bind cancellation. @chinese 确认已收齐的正式绑定取消。 */
@property (atomic, copy) BOOL (^claimBindCancellation)(NSData *data);
@end

@interface TSBleManager (SecureLink)
+ (TSMetaSecureSession *)currentReadySecureSession;
- (BOOL)canContinueAuthentication:(TSBleWriteContext *)context;
- (void)performConnectionBlock:(dispatch_block_t)block;
/**
 * @brief Match the original link even if its state has just changed.
 * @chinese 原子校验原链路，不依赖外设此刻仍为已连接。
 * @param peripheral Original target / 原外设
 * @param generation Original connection generation / 原物理代次
 * @return Whether the link is still selected / 是否仍为原选择
 */
- (BOOL)matchesConnectionPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
/**
 * @brief Retire a cancelled binding on the original transport.
 * @chinese 在原传输上结束已确认取消的绑定。
 * @param context Original authentication / 原认证上下文
 */
- (void)terminateCancelledBindingWithContext:(TSBleWriteContext *)context;
/**
 * @brief Retire the original link after a formal Bind confirmation timeout.
 * @chinese 正式绑定确认超时后，定向释放原连接。
 * @param context Original authentication context / 原认证上下文
 * @param error Original marked timeout error / 带正式绑定超时标记的原始错误
 */
- (void)terminateTimedOutBindingWithContext:(TSBleWriteContext *)context error:(NSError *)error;
/**
 * @brief Release a superseded physical connection.
 * @chinese 定向释放被替换的旧连接。
 * @param peripheral Original target / 原外设
 * @param generation Original connection generation / 原物理代次
 */
- (void)retireSupersededPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
/** @brief Lookup the session for an exact BLE source. @chinese 按外设与代次读取会话。 */
- (TSMetaSecureSession *)secureSessionForPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
/** @brief Replace the session after a probe. @chinese 在原连接替换本轮会话。 */
- (TSMetaSecureSession *)replaceSession:(TSMetaSecureSession *)expected context:(TSBleWriteContext *)context;
@end

@interface TSCommandDataWrapper (SecureLink)
/** @brief Protect one frame before BLE slicing. @chinese 先对完整帧封装，再按可写长度切片。 */
+ (NSArray<NSData *> *)wrapPayload:(NSData *)payload context:(TSCommandPacketContext *)context
                          session:(TSMetaSecureSession *)session maximumWireFrameLength:(NSNumber *)limit
                    maxPacketSize:(NSUInteger)maxPacketSize;
@end

@interface TSCommandDataParser (SecureLink)
/** @brief Validate the wire payload before decoding fragments. @chinese 先验密，再解析分包。 */
+ (TSParsedPacket *)parsePacket:(NSData *)packet session:(TSMetaSecureSession *)session;
@end

@interface TSCommand (SecureLink)
/** @brief Send an authentication request owned by this operation. @chinese 复用原对象请求，固定认证归属。 */
+ (void)executeAuthenticationKey:(UInt8)key payload:(NSData *)payload option:(TSRequestOption *)option
                         context:(TSBleWriteContext *)context completion:(TSRequestCompletionBlock)completion;
@end

@interface TSRequestManager (SecureLink)
/** @brief Reserve authentication scheduling. @chinese 为本次认证链保留调度权。 */
- (BOOL)beginAuthentication:(TSBleWriteContext *)context userId:(NSString *)userId;
/**
 * @brief Consume an authentication fragment and return the completed step for the receiver.
 * @chinese 消费认证分片，将已完成步骤及待处理回复交还接收器。
 * @param packet Incoming fragment / 收到的分片
 * @param step Completed step, if any / 已完成的步骤
 * @param review Work to run outside the manager queue / 管理队列外执行的判定
 * @return YES when the current authentication consumed this fragment / 当前认证已消费该分片时返回 YES。
 */
- (BOOL)consumeAuthenticationPacket:(TSParsedPacket *)packet completedStep:(NSObject **)step
                cancellationReview:(TSMetaBindCancellationReview *)review;
- (void)abortAuthenticationForPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
/** @brief Commit the formal authentication result. @chinese 仅正式认证成功后开放业务。 */
- (void)endAuthentication:(TSBleWriteContext *)context success:(BOOL)success;
/** @brief Check ordinary notification admission. @chinese 校验当前连接是否已认证。 */
- (BOOL)allowsBusinessForPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
@end
