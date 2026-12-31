//
//  TSKitConfigOptions.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/1/3.
//

/**
 * @brief SDK configuration options model
 * @chinese SDK配置选项模型
 *
 * @discussion
 * [EN]: This class manages global SDK configuration options, including:
 *       - SDK type and license management
 *       - Development mode and logging settings
 *       - Global Bluetooth permission policy
 *
 * [CN]: 该类管理 SDK 的全局配置选项，包括：
 *       - SDK类型和证书管理
 *       - 开发模式与日志设置
 *       - 全局蓝牙权限策略
 */

#import "TSKitBaseModel.h"
#import "TSComEnumDefines.h"
#import "TSLogConfig.h"
#import "TSFileTransferBatteryConfig.h"
#import "TSSocialMessagingDefines.h"

NS_ASSUME_NONNULL_BEGIN

@interface TSKitConfigOptions : TSKitBaseModel

#pragma mark - 基础配置 (Basic Configuration)

/**
 * @brief SDK type
 * @chinese SDK类型
 *
 * @discussion
 * [EN]: Specifies the type of SDK being used.
 *       Determines the underlying Bluetooth stack and device compatibility.
 *
 * [CN]: 指定使用的SDK类型。
 *       决定底层蓝牙协议栈和设备兼容性。
 */
@property (nonatomic,assign) TSSDKType sdkType;

/** @brief Enables secure-link negotiation for the next ready NPK connection.
 *  @chinese 新 NPK 连接首次就绪时采样，默认关闭。其他平台忽略显式设置并记录警告。
 */
@property (atomic, assign) BOOL linkEncryptEnable;

/** @brief Resolve the requested option against the actual provider.
 *  @chinese 初始化入口确认实际平台，避免转发重复告警。
 *  @param sdkType Actual provider type / 实际平台
 */
- (void)resolveLinkEncryptOptionForSDKType:(TSSDKType)sdkType;

/**
 * @brief SDK license key. The debug description includes the full value.
 * @chinese SDK 证书密钥。调试描述包含完整值。
 */
@property (nonatomic, copy, nullable) NSString *license;

/**
 * @brief Telegram application ID applied during initial SDK startup, from 1 to 2147483647. Defaults to 0.
 * @chinese 首次初始化 SDK 时应用的 Telegram 应用 ID，范围为 1 至 2147483647，默认值为 0。
 * @discussion
 * [EN]: Set both credentials before the first SDK initialization on launch, or update/clear them
 *       later at runtime through the socialMessaging interface. Enabling Telegram also requires
 *       including the Telegram component and embedding its runtime framework.
 * [CN]: 可在启动首次初始化 SDK 前同时设置两项凭据，也可在运行时通过 socialMessaging 接口动态更新或清除。
 *       启用 Telegram 需选装对应组件并在宿主工程嵌入其运行库。
 */
@property (nonatomic, assign) NSInteger telegramAPIID;

/**
 * @brief Telegram API hash applied during initial SDK startup, 32 hexadecimal characters. Defaults to nil.
 * @chinese 首次初始化 SDK 时应用的 Telegram API Hash，须为 32 个十六进制字符，默认值为 nil。
 * @discussion
 * [EN]: Missing or malformed credentials leave Telegram disabled without blocking SDK initialization.
 * [CN]: 凭据缺失或格式无效时，Telegram 保持关闭，不影响 SDK 初始化。
 */
@property (nonatomic, copy, nullable) NSString *telegramAPIHash;

/**
 * @brief Allowed social messaging platforms applied during initial SDK startup. Defaults to TSSocialMessagingPlatformAll.
 * @chinese 首次初始化 SDK 时允许启用的社交消息平台集合，默认值为 TSSocialMessagingPlatformAll。
 * @discussion
 * [EN]: Set to TSSocialMessagingPlatformNone before initialization when social messaging must wait for
 *       app-side authorization, then enable permitted platforms at runtime via socialMessaging.enabledPlatforms.
 * [CN]: 如需等待宿主 App 鉴权后再启动聊天服务，请在初始化前设为 TSSocialMessagingPlatformNone，
 *       鉴权通过后再通过 socialMessaging.enabledPlatforms 启用允许的平台。
 */
@property (nonatomic, assign) TSSocialMessagingPlatforms socialMessagingPlatforms;

/**
 * @brief Initial locale for the social messaging component applied during SDK startup. Defaults to nil.
 * @chinese 首次初始化 SDK 时应用的社交消息组件语言与地区，默认值为 nil（跟随宿主 App 本地化语言）。
 * @discussion
 * [EN]: Leave nil to follow the host app's active localization, or update at runtime via socialMessaging.locale.
 * [CN]: 保持为 nil 时默认跟随宿主 App 本地化语言；运行时可通过 socialMessaging.locale 动态切换或恢复默认。
 */
@property (nonatomic, copy, nullable) NSLocale *socialMessagingLocale;

/**
 * @brief Default connection wait in whole seconds, captured during SDK initialization.
 * @chinese 初始化时采用的默认连接等待时间，单位为整秒。
 * @discussion
 * [EN]: A positive value applies to supported connection requests.
 * [CN]: 正数作为设备连接请求的默认等待时间。
 * @note
 * [EN]: Unset or nonpositive values read as 10 seconds.
 * [CN]: 未设置或设置为非正数时读取为 10 秒。
 */
@property (nonatomic, assign) NSInteger defaultConnectTimeout;

/**
 * @brief Default device binding confirmation wait in whole seconds.
 * @chinese 初始化时采用的设备绑定确认等待时间，单位为整秒。
 * @discussion
 * [EN]: Applies when the device supports waiting for binding confirmation.
 * [CN]: 适用于支持等待设备确认的绑定流程。
 * @note
 * [EN]: Unset or nonpositive values read as 10 seconds.
 * [CN]: 未设置或设置为非正数时读取为 10 秒。
 */
@property (nonatomic, assign) NSInteger defaultPairingConfirmationTimeout;

#pragma mark - 日志相关配置 (Log Configuration)

/**
 * @brief Logging configuration
 * @chinese 日志配置
 */
@property (nonatomic, strong) TSLogConfig *logConfig;

#pragma mark - 文件传输配置 (File Transfers)

/**
 * @brief Battery configuration for file transfers
 * @chinese 文件传输的电量配置
 *
 * @discussion
 * [EN]: Configure minimum percentages by purpose and platform. Each provider reads the rules when accepting a transfer.
 * [CN]: 可按传输用途和平台设置最低电量。各平台在受理传输任务时读取相应规则。
 *
 * @note
 * [EN]: When omitted or reset to nil, the next read creates an editable default configuration for this options instance.
 *       Its rules come from TSFileTransferBatteryConfig.defaultConfig.
 * [CN]: 未设置或赋值为 nil 时，下次读取会为当前 options 创建一份独立、可编辑的默认配置。
 *       出厂门槛统一来自 TSFileTransferBatteryConfig.defaultConfig。
 */
@property (nonatomic, strong, null_resettable) TSFileTransferBatteryConfig *fileTransferBatteryConfig;

/**
 * @brief Get default configuration options
 * @chinese 获取默认配置选项
 *
 * @return
 * [EN]: Returns a TSKitConfigOptions object with default values:
 *       - Development Mode: NO
 *       - Bluetooth Authority Check: NO
 *
 * [CN]: 返回具有默认值的TSKitConfigOptions对象：
 *       - 开发模式：NO
 *       - 蓝牙权限检查：NO
 */
+ (TSKitConfigOptions *)defaultOption;

/**
 * @brief Get the device SDK prefix
 * @chinese 获取设备SDK前缀
 *
 */
- (nullable NSString *)periphSDKPrefixes;

/**
 * @brief Create configuration options with SDK type and license
 * @chinese 使用SDK类型和证书创建配置选项
 *
 * @param sdkType
 * [EN]: The SDK type of the device
 * [CN]: 设备的SDK类型
 *
 * @param license
 * [EN]: SDK license key (Required)
 * [CN]: SDK证书密钥（必传）
 *
 * @return
 * [EN]: Returns a new TSKitConfigOptions object initialized with the specified SDK type and license
 * [CN]: 返回使用指定SDK类型和证书初始化的新TSKitConfigOptions对象
 */
+ (TSKitConfigOptions *)configOptionWithSDKType:(TSSDKType)sdkType
                                        license:(NSString *)license;

@end

NS_ASSUME_NONNULL_END
