#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Bluetooth output admission policy
 * @chinese 蓝牙输出准入策略
 */
typedef NS_ENUM(NSInteger, TSAIWoQiBluetoothOutputPolicy) {
    /**
     * @brief Follow the device platform default
     * @chinese 使用设备平台默认策略：Buds 跟随系统，其余平台要求显式 UID
     */
    TSAIWoQiBluetoothOutputPolicyPlatformDefault = 0,
    /**
     * @brief Require an exact allowed port UID
     * @chinese 要求当前端口 UID 命中允许列表，空列表拒绝蓝牙输出
     */
    TSAIWoQiBluetoothOutputPolicyExplicitUIDs,
    /**
     * @brief Accept compatible system-selected Bluetooth outputs
     * @chinese 接受系统选中的兼容蓝牙输出，非空 UID 列表仍限制具体端口
     */
    TSAIWoQiBluetoothOutputPolicySystemSelected,
};

/**
 * @brief Host configuration for the WoQi provider
 * @chinese WoQi Provider 的宿主配置
 */
@interface TSAIWoQiConfiguration : NSObject <NSCopying>

/** @brief Enable host receipt delivery for photo commands on Buds glasses.
 *  @chinese 为 Buds 眼镜普通拍照启用宿主领取，默认关闭。 */
@property (nonatomic, assign) BOOL hostPhotoVerificationEnabled;

/** @brief Deliver supported glasses actions to the host, including image recognition and recording.
 *  @chinese 将已接入的眼镜设备动作交给宿主执行，包括识图和录制。默认关闭。 */
@property (nonatomic, assign) BOOL hostDeviceIntentsEnabled;

/**
 * @brief Application key
 * @chinese 应用鉴权 Key
 * @discussion
 * [EN]: Supplied by the host and never logged.
 * [CN]: 由宿主传入，禁止记录到日志。
 * @note
 * [EN]: Required before initialization.
 * [CN]: 初始化前必须设置。
 */
@property (nonatomic, copy) NSString *appKey;

/**
 * @brief Application secret
 * @chinese 应用鉴权密钥
 * @discussion
 * [EN]: Supplied by the host and never logged.
 * [CN]: 由宿主传入，禁止记录到日志。
 * @note
 * [EN]: Required before initialization.
 * [CN]: 初始化前必须设置。
 */
@property (nonatomic, copy) NSString *appSecret;

/**
 * @brief Host bundle identifier
 * @chinese 宿主 Bundle Identifier
 * @discussion
 * [EN]: Must equal the running application's identifier.
 * [CN]: 必须与当前运行的宿主应用标识一致。
 * @note
 * [EN]: Defaults to the main bundle identifier.
 * [CN]: 默认使用主 Bundle 标识。
 */
@property (nonatomic, copy) NSString *bundleIdentifier;

/**
 * @brief Optional expected device MAC
 * @chinese 可选的预期设备 MAC
 * @discussion
 * [EN]: Compared with the bridge MAC after whitespace trimming only.
 * [CN]: 仅去除首尾空白后，与桥接器提供的真实 MAC 比较。
 * @note
 * [EN]: Nil uses the bridge value. UUIDs are never substituted.
 * [CN]: nil 时使用桥接器值，不使用 UUID 替代。
 */
@property (nonatomic, copy, nullable) NSString *macAddress;

/**
 * @brief Default translation source language
 * @chinese 翻译默认源语言
 * @discussion
 * [EN]: Used when first obtaining the translation managers.
 * [CN]: 首次获取翻译业务对象时使用。
 * @note
 * [EN]: Defaults to zh-CN. Each business may update its languages explicitly.
 * [CN]: 默认 zh-CN，各业务可显式更新语种。
 */
@property (nonatomic, copy) NSString *defaultSourceLanguage;

/**
 * @brief Default translation target language
 * @chinese 翻译默认目标语言
 * @discussion
 * [EN]: Used when first obtaining the translation managers.
 * [CN]: 首次获取翻译业务对象时使用。
 * @note
 * [EN]: Defaults to en-US.
 * [CN]: 默认 en-US。
 */
@property (nonatomic, copy) NSString *defaultTargetLanguage;

/**
 * @brief Whether the actual input and output combination has verified AEC
 * @chinese 实际采播组合是否已经验证具备回声消除
 * @discussion
 * [EN]: WoQi does not provide AEC for external audio. Continuous chat uses TSAIChatConfig.allowUserInterrupt to enable interruption.
 * [CN]: 沃奇不为外部音频提供回声消除。连续对话通过 TSAIChatConfig.allowUserInterrupt 控制打断。
 * @note
 * [EN]: Defaults to NO. Set YES only after validating the complete route.
 * [CN]: 默认 NO，仅在验证完整路由后设置 YES。
 */
@property (nonatomic, assign) BOOL externalEchoCancellationAvailable;

/**
 * @brief Bluetooth output policy for this Context
 * @chinese 本 Context 的蓝牙输出策略
 *
 * @discussion
 * [EN]: The Provider resolves the platform default before copying the Runtime configuration.
 * [CN]: Provider 在复制 Runtime 配置前解析平台默认策略，实际端口在每次校验时读取。
 *
 * @note
 * [EN]: Defaults to PlatformDefault. SystemSelected does not identify or select the bound device.
 * [CN]: 默认 PlatformDefault；SystemSelected 不证明输出属于绑定设备，也不主动选择设备。
 */
@property (nonatomic, assign) TSAIWoQiBluetoothOutputPolicy bluetoothOutputPolicy;

/**
 * @brief Explicitly allowed Bluetooth output identifiers
 * @chinese 显式允许的蓝牙输出端口标识
 * @discussion
 * [EN]: Uses AVAudioSession port UIDs verified by the host.
 * [CN]: 使用宿主确认过的 AVAudioSession 端口 UID。
 * @note
 * [EN]: A nonempty list restricts every policy. An empty list rejects Bluetooth under ExplicitUIDs.
 * [CN]: 非空列表在所有策略下均限制具体端口；空列表在 ExplicitUIDs 策略下拒绝蓝牙输出。
 */
@property (nonatomic, copy) NSArray<NSString *> *allowedBluetoothOutputPortUIDs;

@end

NS_ASSUME_NONNULL_END
