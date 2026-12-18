#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Encoded payload and its authenticated flags. @chinese 封装后的载荷及其帧标志。 */
@interface TSMetaWirePayload : NSObject
/** @brief Final frame flags. @chinese 发包时写入帧头的最终标志。 */
@property (nonatomic, assign, readonly) uint8_t flags;
/** @brief Complete wire payload. @chinese 切片前的完整线上载荷。 */
@property (nonatomic, copy, readonly) NSData *bytes;
- (instancetype)init NS_UNAVAILABLE;
@end

/** @brief Security state for one negotiation on one BLE link. @chinese 一条 BLE 连接单轮协商的安全状态。 */
@interface TSMetaSecureSession : NSObject
/** @brief Preference sampled at physical readiness. @chinese 物理连接首次就绪时采样的开关。 */
@property (nonatomic, assign, readonly) BOOL encryptionEnabled;
/** @brief Confirmed device frame capacity. @chinese 设备确认的整帧上限，未知时为 nil。 */
@property (nonatomic, copy, readonly, nullable) NSNumber *maximumWireFrameLength;
/** @brief Accepted version returned by this probe. @chinese 本轮有效探测返回的版本。 */
@property (atomic, copy, readonly, nullable) NSNumber *acceptedCeVersion;
/** @brief Business bytes available in a grouped control frame. @chinese 当前分组控制帧可容纳的业务字节数。 */
@property (nonatomic, assign, readonly) NSInteger groupedControlPayloadCapacity;

- (instancetype)init NS_UNAVAILABLE;
/** @brief Create a session. @chinese 创建整帧容量未知的会话。
 * @param enabled Sampled preference. @return New session. */
- (instancetype)initWithEncryptionEnabled:(BOOL)enabled;
/** @brief Create a session with a frame limit. @chinese 使用连接开关和固件容量创建会话。
 * @param enabled Sampled preference. @param maximumWireFrameLength Confirmed frame limit. @return New session. */
- (instancetype)initWithEncryptionEnabled:(BOOL)enabled maximumWireFrameLength:(nullable NSNumber *)maximumWireFrameLength;
/** @brief Apply the probe result. @chinese 只在待探测状态接纳本轮版本。
 * @param version Device version. @return Whether the result was accepted. */
- (BOOL)acceptProbeVersion:(uint32_t)version;
/** @brief Prepare the local key share. @chinese 创建本轮临时密钥并导出公钥。
 * @param nonce Phone nonce. @return Public key on success. */
- (nullable NSData *)beginHelloWithNonce:(NSData *)nonce NS_SWIFT_NAME(beginHello(nonce:));
/** @brief Derive directional keys and produce AppMAC. @chinese 派生方向密钥并生成手机确认值。
 * @param suite Selected suite. @param nonce Device nonce. @param share Device public key. @return AppMAC on success. */
- (nullable NSData *)finishHelloWithSuite:(uint32_t)suite nonce:(NSData *)nonce keyShare:(NSData *)share
    NS_SWIFT_NAME(finishHello(suite:nonce:keyShare:));
/** @brief Verify the peer confirmation. @chinese 核验手表确认值，成功后激活会话。
 * @param mac DeviceMAC. @return Whether the session was activated. */
- (BOOL)activateWithDeviceMAC:(NSData *)mac NS_SWIFT_NAME(activate(mac:));
/** @brief Allow plaintext during negotiation. @chinese 协商尚未完成时切换为明文。 */
- (void)fallBackToPlaintext;
/** @brief Retire the session. @chinese 释放本轮材料并永久关闭会话。 */
- (void)invalidate;
/** @brief Match the protocol plaintext exceptions. @chinese 按命令与子命令匹配明文例外。
 * @param command Command. @param key Subcommand. @return Whether this pair permits plaintext. */
+ (BOOL)isPlaintextExceptionForCommand:(uint8_t)command key:(uint8_t)key NS_SWIFT_NAME(isPlaintextException(command:key:));
/** @brief Encode one logical payload. @chinese 封装单个逻辑帧载荷。
 * @param payload Business bytes. @param command Command. @param key Subcommand.
 * @param sequence Frame sequence. @param flags Base flags. @return Wire payload on success. */
- (nullable TSMetaWirePayload *)encodePayload:(NSData *)payload command:(uint8_t)command key:(uint8_t)key
                                     sequence:(uint16_t)sequence flags:(uint8_t)flags
    NS_SWIFT_NAME(encode(_:command:key:sequence:flags:));
/** @brief Authenticate and decode a wire payload. @chinese 核验线上载荷，成功后更新接收窗口。
 * @param wire Wire bytes. @param command Command. @param key Subcommand.
 * @param sequence Frame sequence. @param flags Wire flags. @return Accepted plaintext on success. */
- (nullable NSData *)decodePayload:(NSData *)wire command:(uint8_t)command key:(uint8_t)key
                          sequence:(uint16_t)sequence flags:(uint8_t)flags
    NS_SWIFT_NAME(decode(_:command:key:sequence:flags:));
@end

NS_ASSUME_NONNULL_END
