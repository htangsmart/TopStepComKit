#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@protocol AIBudsDeviceConvertible;

/**
 * @brief Device capability snapshot. A nil flag means the capability is unknown.
 * @chinese 设备能力快照。单项为 nil 表示该能力未知。
 */
@interface TSBudsDeviceCapabilities : NSObject

/**
 * @brief Whether the device supports the Ximalaya app.
 * @chinese 设备是否支持喜马拉雅 App。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsXimalayaApp;

/**
 * @brief Whether the device supports live streaming.
 * @chinese 设备是否支持实况/直播模式。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsLiveStreaming;

/**
 * @brief Whether the device supports audio recording.
 * @chinese 设备是否支持录音。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsAudioRecording;

/**
 * @brief Whether the device supports motion-controlled games.
 * @chinese 设备是否支持体感游戏。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsMotionGaming;

/**
 * @brief Whether the device accepts Doubao key provisioning.
 * @chinese 设备是否支持下发豆包密钥。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsDoubaoKeyProvisioning;

/**
 * @brief Whether the device supports serial numbers.
 * @chinese 设备是否支持序列号。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *supportsSerialNumber;

/**
 * @brief Whether a factory reset is recommended on unbind. No reset is performed.
 * @chinese 解绑时是否建议恢复出厂设置。此标记不会触发重置。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *recommendsFactoryResetOnUnbind;

/**
 * @brief Whether device-initiated AI chat sends audio before startup acknowledgement.
 * @chinese 设备发起 AI 对话时是否在启动确认前立即发送音频。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *streamsAIChatAudioImmediately;

/**
 * @brief Whether the device has local storage.
 * @chinese 设备是否具有本地存储。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *hasStorage;

/**
 * @brief Read the current device's capabilities without sending commands.
 * @chinese 读取当前设备的能力快照，不发送设备命令。
 * @return Snapshot or nil until the device is ready and has reported capabilities.
 *         设备未就绪或尚未上报能力时返回 nil。
 */
+ (nullable instancetype)currentCapabilities;

/**
 * @brief Read capabilities for a specific connection.
 * @chinese 读取指定连接的设备能力，不回退到其他设备。
 * @param device Device for this connection. 当前连接对应的设备。
 * @return Snapshot or nil if unavailable. 能力快照，不可用时返回 nil。
 */
+ (nullable instancetype)capabilitiesForDevice:(nullable id<AIBudsDeviceConvertible>)device;

@end

NS_ASSUME_NONNULL_END
