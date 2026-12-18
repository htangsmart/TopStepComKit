//
//  TSDanMuItem.h
//  TopStepInterfaceKit
//

#import "TSKitBaseModel.h"
#import "TSRealtimeDanMuDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Represents one realtime danmaku item sent to or retrieved from the device.
 * @chinese 表示一条可发送到设备或从设备查询得到的实时弹幕。
 *
 * @discussion
 * [EN]: All items share the color selected by TSUgreenConfigModel.danMuColorIndex.
 *       Call doesModelHasError before sending. Invalid values return error 3001.
 *       Use TSDialDanMuItem for watch face resources.
 * [CN]: 所有弹幕共用 TSUgreenConfigModel.danMuColorIndex 指定的颜色。
 *       发送前可调用 doesModelHasError 校验参数，参数无效时返回错误码 3001。
 *       制作弹幕表盘时请使用 TSDialDanMuItem。
 */
@interface TSDanMuItem : TSKitBaseModel <NSCopying>

/**
 * @brief Identifies whether the item belongs to the current user or a friend.
 * @chinese 标识该弹幕属于当前用户还是好友。
 *
 * @discussion
 * [EN]: Use this value to filter the complete device list or clear items by owner.
 * [CN]: 可按归属筛选设备完整列表，或按归属清除弹幕。
 *
 * @note
 * [EN]: Use TSDanMuTypeMine (1, default) or TSDanMuTypeFriend (2).
 * [CN]: TSDanMuTypeMine（1，默认）表示我的弹幕，TSDanMuTypeFriend（2）表示好友弹幕。
 */
@property (nonatomic, assign) TSDanMuType type;

/**
 * @brief Text displayed by the device.
 * @chinese 设备显示的弹幕文本。
 *
 * @discussion
 * [EN]: The device displays this string. The send limit applies to its UTF-8 encoding.
 * [CN]: 设备显示这段文字。发送长度按 UTF-8 编码后的字节数计算。
 *
 * @note
 * [EN]: Required at initialization. Send 1 to 128 UTF-8 bytes, excluding the terminator.
 * [CN]: 初始化时必传，无默认文本。发送时要求 1 至 128 个 UTF-8 字节，不计结尾终止符。
 */
@property (nonatomic, copy) NSString *text;

/**
 * @brief Reserved font size in device pixels (px). Current firmware ignores it when rendering text.
 * @chinese 弹幕字号（设备像素，px），预留属性。当前固件暂不支持通过此属性调整显示字号。
 *
 * @discussion
 * [EN]: The SDK still sends this value and can read it back from the device.
 *       A matching value does not mean the device applied the font size.
 * [CN]: SDK 仍会下发该值，并可从设备回读。回读值与下发值一致不代表显示字号已生效。
 *
 * @note
 * [EN]: Keep the default of 32 px. The SDK accepts values from 1 to 255 when sending.
 * [CN]: 建议保留默认值 32 px。SDK 发送时仍校验取值范围为 1 至 255。
 */
@property (nonatomic, assign) UInt8 fontSize
    __attribute__((deprecated("Current firmware ignores this value. Keep the default of 32 px. "
                              "当前固件暂不支持调整弹幕字号，建议保留默认值 32 px。")));

/**
 * @brief Animation displayed with the danmaku text.
 * @chinese 伴随弹幕文字显示的动画类型。
 *
 * @discussion
 * [EN]: A fetched item can carry an unknown animation. Validate it before sending again.
 * [CN]: 回读结果可能包含未知动画编号，再次发送前请先校验。
 *
 * @note
 * [EN]: TopStep sends none (0, default), heart (1), birthday one (2) or birthday two (3).
 * [CN]: TopStep 允许发送无动画（0，默认）、爱心（1）、生日一（2）或生日二（3）。
 */
@property (nonatomic, assign) TSDanMuAnimation animation;

/**
 * @brief Scrolling speed of the text.
 * @chinese 弹幕文字的滚动速度。
 *
 * @discussion
 * [EN]: Measured in device pixels per second (px/s).
 * [CN]: 以弹幕每秒移动的设备像素数（px/s）表示。
 *
 * @note
 * [EN]: TopStep defaults to 60 px/s and accepts 1 to 255 for sending.
 *       Actual scrolling depends on the device.
 * [CN]: TopStep 默认值为 60 px/s，发送校验范围为 1 至 255，实际滚动效果由设备决定。
 */
@property (nonatomic, assign) UInt8 speed;

/**
 * @brief Vertical position of the danmaku on the device screen.
 * @chinese 弹幕在设备屏幕上的纵坐标。
 *
 * @discussion
 * [EN]: Choose a fixed coordinate or request a random vertical position for this item.
 * [CN]: 可指定固定纵坐标，也可让设备随机选择该条弹幕的位置。
 *
 * @note
 * [EN]: TSDanMuRandomYCoordinate (-32768, default) requests a random position.
 *       TopStep accepts fixed coordinates from 0 to 32767 for sending.
 *       The device determines the coordinate unit and visible area.
 * [CN]: 默认为 TSDanMuRandomYCoordinate（-32768），由设备随机选择位置。
 *       TopStep 发送固定位置时校验 0 至 32767。坐标单位及可见区域以设备为准。
 */
@property (nonatomic, assign) NSInteger yCoordinate;

/**
 * @brief Initialize a realtime danmaku item with the supplied text.
 * @chinese 使用指定文本初始化实时弹幕。
 *
 * @param text
 * EN: Nonempty display text of up to 128 UTF-8 bytes.
 * CN: 非空弹幕文本，按 UTF-8 编码计算最多 128 字节。
 *
 * @return
 * EN: An item with a copy of the text, the current user as owner, and default styling.
 * CN: 初始化后的弹幕，保存文本副本，归属默认为当前用户，使用默认显示样式。
 */
- (instancetype)initWithText:(NSString *)text NS_DESIGNATED_INITIALIZER;

/**
 * @brief Create a realtime danmaku item with default styling.
 * @chinese 创建使用默认样式的实时弹幕。
 *
 * @param text
 * EN: Nonempty display text of up to 128 UTF-8 bytes.
 * CN: 非空弹幕文本，按 UTF-8 编码计算最多 128 字节。
 *
 * @return
 * EN: A new item initialized with initWithText:.
 * CN: 通过 initWithText: 初始化的弹幕对象。
 */
+ (instancetype)itemWithText:(NSString *)text;

/**
 * @brief Default initialization is unavailable. Use initWithText: instead.
 * @chinese 禁用无参初始化，请使用 initWithText:。
 *
 * @return
 * EN: No instance can be created with this unavailable initializer.
 * CN: 此初始化方法不可用，无法通过该方法创建实例。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Creation without text is unavailable. Use itemWithText: instead.
 * @chinese 禁用无参创建，请使用 itemWithText:。
 *
 * @return
 * EN: No instance can be created with this unavailable method.
 * CN: 此方法不可用，无法通过该方法创建实例。
 */
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
