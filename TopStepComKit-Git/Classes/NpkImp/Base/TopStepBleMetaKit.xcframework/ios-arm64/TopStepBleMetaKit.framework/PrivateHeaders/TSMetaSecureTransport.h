#import "TSBleManager.h"
#import "TSBleConnectOption.h"
#import "TSCmdDataReceiver.h"
#import "TSCommand.h"
#import "TSCommandDataWrapper.h"
#import "TSCommandDataParser.h"
#import "TSRequestManager.h"

@class TSMetaSecureSession;

@interface TSBleConnectOption ()
/** @brief Confirmed peer frame capacity including the header. @chinese 固件已确认的整帧容量，未知时为空。 */
@property (nonatomic, strong) NSNumber *maximumWireFrameLength;
@end

@interface TSCmdDataReceiver (SecureLink)
- (void)resumeAfterAuthenticationStep:(NSObject *)step;
- (void)discardAfterFailedAuthenticationStep:(NSObject *)step;
@end

@interface TSCommandRequest ()
@property (nonatomic, strong) NSObject *authenticationStep;
@property (nonatomic, copy) BOOL (^businessIdentityValidator)(void);
- (BOOL)hasCompleteAuthenticationResponse;
@end

@interface TSBleWriteContext ()
@property (nonatomic, assign) BOOL authenticationFrame;
@property (atomic, assign) BOOL authenticationInvalidated;
@end

@interface TSBleManager (SecureLink)
+ (TSMetaSecureSession *)currentReadySecureSession;
- (BOOL)canContinueAuthentication:(TSBleWriteContext *)context;
- (void)performConnectionBlock:(dispatch_block_t)block;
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
- (BOOL)consumeAuthenticationPacket:(TSParsedPacket *)packet completedStep:(NSObject **)step;
- (void)abortAuthenticationForPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
/** @brief Commit the formal authentication result. @chinese 仅正式认证成功后开放业务。 */
- (void)endAuthentication:(TSBleWriteContext *)context success:(BOOL)success;
/** @brief Check ordinary notification admission. @chinese 校验当前连接是否已认证。 */
- (BOOL)allowsBusinessForPeripheral:(CBPeripheral *)peripheral generation:(NSUInteger)generation;
@end
