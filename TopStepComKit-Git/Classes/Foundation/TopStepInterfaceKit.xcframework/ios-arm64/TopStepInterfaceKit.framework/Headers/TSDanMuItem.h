//
//  TSDanMuItem.h
//  TopStepInterfaceKit
//

#import "TSKitBaseModel.h"
#import "TSRealtimeDanMuDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Real-time danmaku item
 * @chinese 实时弹幕项
 *
 * @discussion
 * [EN]: Create an item with text, configure its appearance, and send it to a supported watch
 *       using addDanMuItems:completion: on TSRealtimeDanMuInterface.
 * [CN]: 使用文本创建弹幕项，设置显示样式后，调用 TSRealtimeDanMuInterface 的
 *       addDanMuItems:completion: 将弹幕发送到支持实时弹幕的手表。
 *
 * @note
 * [EN]: For image or GIF resources in a danmaku watch face, use TSDialDanMuItem.
 * [CN]: 制作弹幕表盘时，使用 TSDialDanMuItem 描述图片或 GIF 资源。
 */
@interface TSDanMuItem : TSKitBaseModel <NSCopying>

/**
 * @brief Danmaku sender
 * @chinese 弹幕发送者
 *
 * @discussion
 * [EN]: Identifies the sender as the current user (TSDanMuTypeMine) or a friend (TSDanMuTypeFriend).
 * [CN]: 表示发送者是当前用户（TSDanMuTypeMine）还是好友（TSDanMuTypeFriend）。
 *
 * @note
 * [EN]: Defaults to TSDanMuTypeMine.
 * [CN]: 默认为 TSDanMuTypeMine。
 */
@property (nonatomic, assign) TSDanMuType type;

/**
 * @brief Danmaku text
 * @chinese 弹幕文本
 *
 * @discussion
 * [EN]: The text displayed on the watch.
 * [CN]: 手表上显示的弹幕内容。
 *
 * @note
 * [EN]: The text must be nonempty and fit within 128 bytes when encoded as UTF-8.
 * [CN]: 文本不能为空，按 UTF-8 编码后最多为 128 字节。
 */
@property (nonatomic, copy) NSString *text;

/**
 * @brief Text color index
 * @chinese 文字颜色索引
 *
 * @discussion
 * [EN]: Selects a color from the watch's built-in text palette. Available colors depend on the watch.
 * [CN]: 按索引从手表内置色表中选择文字颜色，可选颜色由手表决定。
 *
 * @note
 * [EN]: Defaults to index 0.
 * [CN]: 默认索引为 0。
 */
@property (nonatomic, assign) UInt8 colorIndex;

/**
 * @brief Font size
 * @chinese 弹幕字号
 *
 * @discussion
 * [EN]: Size of the danmaku text in device pixels.
 * [CN]: 弹幕文字的大小，单位为设备像素。
 *
 * @note
 * [EN]: Must be greater than 0. Defaults to 32 pixels.
 * [CN]: 字号必须大于 0，默认为 32 像素。
 */
@property (nonatomic, assign) UInt8 fontSize;

/**
 * @brief Animation effect
 * @chinese 弹幕动画效果
 *
 * @discussion
 * [EN]: Selects the animation the watch displays with the text, such as a heart or birthday effect.
 * [CN]: 指定手表随弹幕文字显示的动画，如爱心或生日动画。
 *
 * @note
 * [EN]: Defaults to TSDanMuAnimationNone (no animation).
 * [CN]: 默认为 TSDanMuAnimationNone（无动画）。
 */
@property (nonatomic, assign) TSDanMuAnimation animation;

/**
 * @brief Scroll speed
 * @chinese 弹幕滚动速度
 *
 * @discussion
 * [EN]: Distance the text scrolls across the screen in one second, measured in pixels.
 * [CN]: 弹幕文字每秒在屏幕上滚动的像素数。
 *
 * @note
 * [EN]: Must be greater than 0. Defaults to 60 pixels per second.
 * [CN]: 速度必须大于 0，默认为 60 像素/秒。
 */
@property (nonatomic, assign) UInt8 speed;

/**
 * @brief Vertical position
 * @chinese 弹幕纵坐标
 *
 * @discussion
 * [EN]: Set a nonnegative Y coordinate for a fixed position, or use TSDanMuRandomYCoordinate
 *       to let the watch choose a random vertical position.
 * [CN]: 设置非负纵坐标可指定弹幕的垂直位置，使用 TSDanMuRandomYCoordinate 可让手表随机选择垂直位置。
 *
 * @note
 * [EN]: Defaults to TSDanMuRandomYCoordinate.
 * [CN]: 默认为 TSDanMuRandomYCoordinate。
 */
@property (nonatomic, assign) NSInteger yCoordinate;

/**
 * @brief Initializes a runtime danmaku item with text.
 * @chinese 使用文本初始化实时弹幕项。
 *
 * @param text
 * [EN]: Text to display, from 1 to 128 bytes when encoded as UTF-8.
 * [CN]: 要显示的弹幕文本，按 UTF-8 编码后的长度为 1 至 128 字节。
 *
 * @return
 * [EN]: An item with the supplied text and default display settings.
 * [CN]: 使用指定文本和默认显示设置初始化的弹幕项。
 */
- (instancetype)initWithText:(NSString *)text NS_DESIGNATED_INITIALIZER;

/**
 * @brief Creates a runtime danmaku item with text.
 * @chinese 使用文本创建实时弹幕项。
 *
 * @param text
 * [EN]: Text to display, from 1 to 128 bytes when encoded as UTF-8.
 * [CN]: 要显示的弹幕文本，按 UTF-8 编码后的长度为 1 至 128 字节。
 *
 * @return
 * [EN]: A new item initialized with initWithText:.
 * [CN]: 通过 initWithText: 初始化的新弹幕项。
 */
+ (instancetype)itemWithText:(NSString *)text;

/**
 * @brief Use initWithText: to initialize an item.
 * @chinese 请使用 initWithText: 初始化弹幕项。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Use itemWithText: to create an item.
 * @chinese 请使用 itemWithText: 创建弹幕项。
 */
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
