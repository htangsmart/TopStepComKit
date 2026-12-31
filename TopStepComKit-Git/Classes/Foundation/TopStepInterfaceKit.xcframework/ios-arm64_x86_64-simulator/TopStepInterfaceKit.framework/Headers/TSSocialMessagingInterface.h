//
//  TSSocialMessagingInterface.h
//  TopStepInterfaceKit
//

#import "TSKitBaseInterface.h"
#import "TSSocialMessagingDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Runtime controls for optional social messaging integrations.
 * @chinese 可选社交消息集成的运行时控制接口。
 *
 * @discussion
 * [EN]: Check isSupport to confirm whether the optional social messaging component is linked
 *       and available under the active SDK configuration. Settings applied through this entry
 *       take effect immediately, persist across Bluetooth disconnections and reconnections
 *       within the current app process, and reset to defaults on the next app launch unless
 *       configured again via TSKitConfigOptions or this interface.
 * [CN]: 调用前可通过 isSupport 检查当前 SDK 配置下是否已集成并支持可选社交消息组件。
 *       通过该入口修改的设置立即生效，在当前进程内跨蓝牙断连与重连保持有效，App 重新启动后恢复默认值
 *       （除非通过 TSKitConfigOptions 或本接口重新配置）。
 */
@protocol TSSocialMessagingInterface <TSKitBaseInterface>

/**
 * @brief Social messaging platforms allowed by the host app. Defaults to TSSocialMessagingPlatformAll when supported.
 * @chinese 宿主 App 允许启用的社交消息平台集合，支持时默认值为 TSSocialMessagingPlatformAll。
 *
 * @discussion
 * [EN]: Reading returns the latest platform mask set by the app (or TSSocialMessagingPlatformNone
 *       when isSupport is NO). Updating this property asynchronously starts or stops the corresponding
 *       platform clients. Once a compatible device is ready, only platforms supported by the device
 *       and meeting their credential requirements are started. Disabling a platform stops message
 *       delivery while preserving existing login sessions.
 * [CN]: 读取返回宿主最近一次设置的平台掩码（isSupport 为 NO 时返回 TSSocialMessagingPlatformNone）。
 *       修改此属性会异步启动或停止对应客户端；设备连接就绪后，仅启动设备支持且满足接入条件的平台。
 *       停用平台会停止消息收发，但保留已有登录会话。
 */
@property (nonatomic, assign) TSSocialMessagingPlatforms enabledPlatforms;

/**
 * @brief Locale used by the social messaging component. Defaults to following the host app's active localization.
 * @chinese 社交消息组件使用的语言与地区，默认跟随宿主 App 当前本地化语言。
 *
 * @discussion
 * [EN]: Pass nil to restore automatic tracking of the host app's localization. Reading always returns
 *       the effective locale currently in use. Changing the locale updates message placeholders,
 *       login prompts, Telegram self-name ordering, and newly started speech recognition without
 *       changing the device system language or translating message bodies.
 * [CN]: 传入 nil 恢复跟随宿主 App 本地化语言；读取时始终返回当前实际生效的 locale。
 *       修改后影响消息占位文本、登录提示、Telegram 本人姓名顺序及新发起的语音识别，
 *       不会更改设备系统语言，也不会翻译消息正文。
 */
@property (nonatomic, copy, null_resettable) NSLocale *locale;

/**
 * @brief Indicates whether valid Telegram application credentials are currently configured.
 * @chinese 当前是否已配置有效的 Telegram 应用凭据。
 */
@property (nonatomic, assign, readonly, getter=isTelegramConfigured) BOOL telegramConfigured;

/**
 * @brief Set or replace Telegram application credentials at runtime.
 * @chinese 在运行时设置或更换 Telegram 应用凭据。
 *
 * @param apiID
 * [EN]: Application API ID assigned by Telegram, in the range 1 through 2147483647.
 * [CN]: Telegram 分配的应用 API ID，有效范围为 1 至 2147483647。
 *
 * @param apiHash
 * [EN]: Companion 32-character hexadecimal API hash.
 * [CN]: 与 API ID 配套的 32 位十六进制字符 API Hash。
 *
 * @return
 * [EN]: YES if isSupport is YES and the credentials pass format validation; NO if unsupported
 *       or malformed (leaving any previously active credentials unchanged).
 * [CN]: 当 isSupport 为 YES 且凭据格式校验通过时返回 YES；未集成组件或格式无效时返回 NO，
 *       且不会覆盖此前已生效的凭据。
 *
 * @note
 * [EN]: Validates credential format only without connecting to Telegram servers.
 *       Enabling Telegram also requires linking and embedding the Telegram runtime framework.
 * [CN]: 此方法仅检查格式，不连接 Telegram 服务器。启用 Telegram 还需选装对应组件并在宿主工程嵌入其运行库。
 */
- (BOOL)setTelegramCredentialsWithAPIID:(NSInteger)apiID
                                apiHash:(NSString *)apiHash NS_SWIFT_NAME(setTelegramCredentials(apiID:apiHash:));

/**
 * @brief Clear active Telegram application credentials and stop Telegram integration.
 * @chinese 清除当前生效的 Telegram 应用凭据并停用 Telegram 集成。
 *
 * @discussion
 * [EN]: Affects Telegram only and leaves other enabled social messaging platforms running.
 * [CN]: 仅停用 Telegram，不影响其他已启用的社交消息平台。
 */
- (void)clearTelegramCredentials;

@end

NS_ASSUME_NONNULL_END
