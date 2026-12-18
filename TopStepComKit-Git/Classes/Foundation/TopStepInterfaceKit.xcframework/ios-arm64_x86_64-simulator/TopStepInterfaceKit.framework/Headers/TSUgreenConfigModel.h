//
//  TSUgreenConfigModel.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2026/10/14.
//

#import "TSKitBaseModel.h"
#import "TSUgreenDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Holds all UGREEN device settings written by setConfig:completion:.
 * @chinese 表示通过 setConfig:completion: 整包写入的绿联设备配置。
 *
 * @discussion
 * [EN]: Start with the result of fetchConfig: and change only the intended fields.
 *       A copy preserves all settings, including the shared danmaku color.
 * [CN]: 先调用 fetchConfig: 读取配置，再修改目标字段。复制模型时保留全部设置，
 *       包括实时弹幕的全局颜色索引。
 */
@interface TSUgreenConfigModel : TSKitBaseModel <NSCopying>

/**
 * @brief Indicates whether desktop mode is enabled.
 * @chinese 标识是否启用桌搭模式。
 *
 * @discussion
 * [EN]: When editing another setting, preserve the desktop mode returned by fetchConfig:.
 * [CN]: 仅修改其他设置时，请保留 fetchConfig: 返回的桌搭模式开关。
 *
 * @note
 * [EN]: YES enables desktop mode. The default is NO.
 * [CN]: YES 表示启用，默认为 NO，即关闭。
 */
@property (nonatomic, assign, getter=isDesktopModeEnabled) BOOL desktopModeEnabled;

/**
 * @brief Action triggered by pressing the device button three times.
 * @chinese 连续按三次设备按键后触发的功能。
 *
 * @discussion
 * [EN]: This assignment applies to the device button, independently of the player theme.
 * [CN]: 此设置决定设备按键的三击行为，与播放器主题相互独立。
 *
 * @note
 * [EN]: Choose on-site recording (0, default) or the voice assistant (1).
 * [CN]: 可选现场录音（0，默认）或语音助手（1）。
 */
@property (nonatomic, assign) TSUgreenTriplePressFunction triplePressFunction;

/**
 * @brief Bit mask of device pages that keep the screen on.
 * @chinese 指定设备哪些页面保持屏幕常亮的位掩码。
 *
 * @discussion
 * [EN]: Combine the page flags with bitwise OR. Preserve unknown bits when reading settings.
 * [CN]: 多个页面标志可按位或组合，读取配置时保留未知位。
 *
 * @note
 * [EN]: Use none (0, default), music control (1), status (2), or both (3).
 *       Do not write flags outside this mask.
 * [CN]: 默认为无（0）。可选音乐控制页（1）、状态页（2）或两页常亮（3）。
 *       写入时不允许包含其他位。
 */
@property (nonatomic, assign) TSUgreenAlwaysOnPage alwaysOnPages;

/**
 * @brief Theme of the device's music player.
 * @chinese 设备音乐播放器的显示主题。
 *
 * @discussion
 * [EN]: Changing the player theme does not select a danmaku color. Preserve the current palette index.
 * [CN]: 修改播放器主题时，需保留设备当前的弹幕颜色索引。
 *
 * @note
 * [EN]: TopStep iOS supports custom (0, default), Deep Sea (1) and Aurora (2).
 * [CN]: TopStep iOS 可选自定义（0，默认）、深海（1）或极光（2）。
 */
@property (nonatomic, assign) TSUgreenPlayerTheme playerTheme;

/**
 * @brief Device palette index shared by all realtime danmaku.
 * @chinese 所有实时弹幕共用的设备色表索引。
 *
 * @discussion
 * [EN]: The device maps the index to a color for all realtime items, including those already stored.
 * [CN]: 设备根据色表索引确定所有实时弹幕的颜色，包括已存储的弹幕。
 *
 * @note
 * [EN]: Valid indices range from 0 to 5, inclusive. The default for a new model is 0.
 *       Read the current device configuration before making changes.
 * [CN]: 有效索引为 0 至 5（含两端），新建模型的默认值为 0。
 *       修改前先读取设备当前配置。
 */
@property (nonatomic, assign) UInt8 danMuColorIndex;

@end

NS_ASSUME_NONNULL_END
