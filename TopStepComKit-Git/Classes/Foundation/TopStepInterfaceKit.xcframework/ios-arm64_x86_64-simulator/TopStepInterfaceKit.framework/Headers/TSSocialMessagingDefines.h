//
//  TSSocialMessagingDefines.h
//  TopStepInterfaceKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Social messaging platforms that can be enabled in combination.
 * @chinese 可组合启用的社交消息平台选项。
 *
 * @discussion
 * [EN]: Combine multiple flags to allow several platforms, or pass TSSocialMessagingPlatformNone (0)
 *       to disable all social messaging platforms.
 * [CN]: 可按位组合多个平台；传入 TSSocialMessagingPlatformNone（0）表示停用全部社交消息平台。
 */
typedef NS_OPTIONS(NSUInteger, TSSocialMessagingPlatforms) {
    /**
     * @brief Disable all social messaging platforms.
     * @chinese 停用全部社交消息平台。
     */
    TSSocialMessagingPlatformNone = 0,
    /**
     * @brief Enable WhatsApp messaging integration.
     * @chinese 启用 WhatsApp 社交消息集成。
     */
    TSSocialMessagingPlatformWhatsApp = 1 << 0,
    /**
     * @brief Enable Telegram messaging integration.
     * @chinese 启用 Telegram 社交消息集成。
     */
    TSSocialMessagingPlatformTelegram = 1 << 1,
    /**
     * @brief Enable MAX messaging integration.
     * @chinese 启用 MAX 社交消息集成。
     */
    TSSocialMessagingPlatformMAX = 1 << 2,
    /**
     * @brief Enable all supported social messaging platforms.
     * @chinese 启用全部受支持的社交消息平台。
     */
    TSSocialMessagingPlatformAll = TSSocialMessagingPlatformWhatsApp | TSSocialMessagingPlatformTelegram | TSSocialMessagingPlatformMAX,
};

NS_ASSUME_NONNULL_END
