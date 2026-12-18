//
//  TSUgreenDisplay.h
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/14.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

#import "TSUgreenConfigSession.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Pages available in the device screen preview.
 * @chinese 屏端预览支持的页面。
 */
typedef NS_ENUM(NSInteger, TSUgreenPreviewPage) {
    /**
     * @brief Lyrics page.
     * @chinese 歌词页。
     */
    TSUgreenPreviewPageLyrics = 0,
    /**
     * @brief Music player page.
     * @chinese 音乐播放页。
     */
    TSUgreenPreviewPageMusic,
    /**
     * @brief Device status page.
     * @chinese 设备状态页。
     */
    TSUgreenPreviewPageStatus,
    /**
     * @brief Desktop mode preview.
     * @chinese 桌面模式预览。
     */
    TSUgreenPreviewPageStand,
};

/**
 * @brief Content displayed on the simulated device screen.
 * @chinese 设备屏幕示意图中展示的内容。
 */
typedef NS_ENUM(NSInteger, TSUgreenScreenContent) {
    /**
     * @brief Lyrics.
     * @chinese 歌词内容。
     */
    TSUgreenScreenContentLyrics = 0,
    /**
     * @brief Player controls.
     * @chinese 音乐播放控件。
     */
    TSUgreenScreenContentMusic,
    /**
     * @brief Device status.
     * @chinese 设备状态信息。
     */
    TSUgreenScreenContentStatus,
};

/**
 * @brief Normalized device screen spec
 * @chinese 设备屏幕规格：由 TSPeripheral.screenInfo 归一化得到（原型 scrInfo()）
 *
 * @discussion
 * [EN]: Uses reported dimensions and caps the corner radius at half the shorter side.
 *       Missing screen data produces a 360 × 360 placeholder with a corner radius of 40.
 * [CN]: 形状、像素尺寸、圆角都以设备上报为准，圆屏圆角取短边一半，其余圆角不超过短边一半。
 *       设备没上报（形状未知或尺寸为 0）时退回 360×360、圆角 40 的 1:1 示意，known 为 NO。
 */
@interface TSUgreenScreenSpec : NSObject

/**
 * @brief Device screen shape.
 * @chinese 设备屏幕形状。
 *
 * @discussion
 * [EN]: The preview uses the shape reported in the peripheral's screen information.
 * [CN]: 预览根据设备屏幕信息中上报的形状绘制。
 *
 * @note
 * [EN]: Missing shape or invalid dimensions yield eTSPeriphShapeUnknow.
 * [CN]: 未上报形状或尺寸无效时为 eTSPeriphShapeUnknow。
 */
@property (nonatomic, assign, readonly) TSPeriphShape shape;

/**
 * @brief Device screen dimensions.
 * @chinese 设备屏幕尺寸。
 *
 * @discussion
 * [EN]: Width and height in pixels determine the preview aspect ratio.
 * [CN]: 预览使用以像素为单位的屏幕宽高确定显示比例。
 *
 * @note
 * [EN]: If the size or shape is missing, the placeholder measures 360 × 360.
 * [CN]: 尺寸或形状无效时使用 360 × 360 的示意值。
 */
@property (nonatomic, assign, readonly) CGSize size;

/**
 * @brief Preview corner radius.
 * @chinese 预览屏幕的圆角半径。
 *
 * @discussion
 * [EN]: Round screens use half the shorter side. Other displays use the reported radius in pixels.
 * [CN]: 圆屏取短边的一半，其他屏幕使用设备上报的像素圆角半径。
 *
 * @note
 * [EN]: Clamped between zero and half the shorter side. The placeholder uses 40 pixels.
 * [CN]: 取值限制在 0 与短边一半之间。示意屏幕使用 40 像素。
 */
@property (nonatomic, assign, readonly) CGFloat cornerRadius;

/**
 * @brief Whether the device reported a valid screen shape and size.
 * @chinese 设备是否上报了有效的屏幕形状和尺寸。
 *
 * @discussion
 * [EN]: Requires a known shape and positive width and height.
 * [CN]: 屏幕形状已知且宽度和高度均大于 0 时有效。
 *
 * @note
 * [EN]: NO for missing or incomplete data. In that case the preview uses a placeholder.
 * [CN]: 信息缺失或不完整时为 NO，预览将使用示意值。
 */
@property (nonatomic, assign, readonly, getter=isKnown) BOOL known;

/**
 * @brief Whether the device uses a round display.
 * @chinese 设备是否使用圆形屏幕。
 *
 * @discussion
 * [EN]: Derived from the validated shape for the current preview.
 * [CN]: 根据当前预览已验证的屏幕形状确定。
 *
 * @note
 * [EN]: YES only for eTSPeriphShapeCircle. The placeholder returns NO.
 * [CN]: 仅 eTSPeriphShapeCircle 返回 YES。示意屏幕返回 NO。
 */
@property (nonatomic, assign, readonly, getter=isCircle) BOOL circle;

/**
 * @brief Build a screen specification from device data.
 * @chinese 根据设备信息生成屏幕规格。
 *
 * @param screen
 * EN: Device screen information, or nil if unavailable.
 * CN: 设备上报的屏幕信息，缺失时传 nil。
 *
 * @return
 * EN: Normalized screen specification or a placeholder.
 * CN: 归一化的屏幕规格或缺省示意规格。
 */
+ (instancetype)specWithScreen:(nullable TSPeripheralScreen *)screen;

/**
 * @brief Get the connected device’s display specification.
 * @chinese 获取当前设备的屏幕规格。
 *
 * @return
 * EN: Current screen specification or a placeholder.
 * CN: 当前屏幕规格或缺省示意规格。
 */
+ (instancetype)currentSpec;

/**
 * @brief Describe the preview geometry.
 * @chinese 生成预览图下方的规格说明。
 *
 * @return
 * EN: Localized shape, dimensions and radius, or a fallback note.
 * CN: 本地化的形状、尺寸和圆角信息，缺失时给出示意说明。
 */
- (NSString *)specText;

@end

/**
 * @brief Display helpers for the UGREEN page
 * @chinese 绿联定制页的展示工具：色相、字段与枚举文案、主题配色、错误文案
 */
@interface TSUgreenDisplay : NSObject

#pragma mark - 颜色

/**
 * @brief Get the accent used on the UGREEN page.
 * @chinese 获取绿联定制页的强调色。
 *
 * @return
 * EN: Appearance-aware accent color.
 * CN: 适配深浅色模式的强调色。
 */
+ (UIColor *)hue;

/**
 * @brief Get the first preview gradient color.
 * @chinese 获取预览卡渐变起始色。
 *
 * @return
 * EN: Gradient start color.
 * CN: 渐变起始色。
 */
+ (UIColor *)heroColor;

/**
 * @brief Get the last preview gradient color.
 * @chinese 获取预览卡渐变结束色。
 *
 * @return
 * EN: Gradient end color.
 * CN: 渐变结束色。
 */
+ (UIColor *)heroColor2;

/**
 * @brief Get the secondary text color for the preview card.
 * @chinese 获取预览卡的次要文字色。
 *
 * @return
 * EN: Secondary foreground color.
 * CN: 次要文字色。
 */
+ (UIColor *)heroInk2;

/**
 * @brief Get the indicator color for the preview card.
 * @chinese 获取预览卡状态标记的颜色。
 *
 * @return
 * EN: Green indicator color.
 * CN: 绿色标记色。
 */
+ (UIColor *)glowGreen;

#pragma mark - 字段

/**
 * @brief List the fields included in a configuration comparison.
 * @chinese 列出完整配置比对所需的字段。
 *
 * @return
 * EN: All five TSUgreenField values in a stable order.
 * CN: 按固定顺序排列的五个 TSUgreenField 值。
 */
+ (NSArray<NSNumber *> *)allFields;

/**
 * @brief Parse a decimal palette index before converting to UInt8.
 * @chinese 在转换为 UInt8 前校验十进制色表索引。
 *
 * @param text
 * EN: Decimal digits from the input field.
 * CN: 输入框中的十进制数字。
 *
 * @return
 * EN: The raw index in 0…255, or nil for empty, nonnumeric or out-of-range input.
 * CN: 0 至 255 的原始索引。输入为空、含非数字或越界时返回 nil。
 *
 * @note
 * [EN]: This parser checks only the UInt8 range. Valid device palette indices are 0 through 5.
 * [CN]: 此方法仅检查 UInt8 编码范围。设备色表的有效索引为 0 至 5（含两端）。
 */
+ (nullable NSNumber *)colorIndexFromText:(NSString *)text;

/**
 * @brief Look up the field label shown on the page.
 * @chinese 获取页面展示用的字段名称。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @return
 * EN: Localized field name.
 * CN: 本地化的字段名称。
 */
+ (NSString *)fieldName:(TSUgreenField)field;

/**
 * @brief Look up the property name used in SDK diagnostics.
 * @chinese 获取 SDK 诊断信息中显示的属性名。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @return
 * EN: The corresponding TSUgreenConfigModel property name.
 * CN: 对应的 TSUgreenConfigModel 属性名。
 */
+ (NSString *)sdkFieldName:(TSUgreenField)field;

/**
 * @brief Get a stable representation for comparing two field values.
 * @chinese 获取用于比较两项配置的字段值。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param model
 * EN: Configuration containing the field.
 * CN: 包含目标字段的配置。
 *
 * @return
 * EN: Locale-independent numeric string.
 * CN: 不受语言环境影响的数值字符串。
 */
+ (NSString *)compareValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model;

/**
 * @brief Format a field for a configuration merge notice.
 * @chinese 格式化合并提示中的字段值。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param model
 * EN: Configuration containing the field.
 * CN: 包含目标字段的配置。
 *
 * @return
 * EN: Localized value or the original palette index.
 * CN: 本地化的字段值或原始色表索引。
 */
+ (NSString *)displayValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model;

/**
 * @brief Format a field for the readback difference table.
 * @chinese 格式化回读差异表中的字段值。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param model
 * EN: Configuration containing the field.
 * CN: 包含目标字段的配置。
 *
 * @return
 * EN: Raw SDK value, with enum names where applicable.
 * CN: SDK 原值，枚举字段同时显示枚举名称。
 */
+ (NSString *)sdkValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model;

/**
 * @brief Compare all five configuration fields.
 * @chinese 比较两份配置的全部五个字段。
 *
 * @param from
 * EN: Original configuration.
 * CN: 原始配置。
 *
 * @param to
 * EN: Configuration to compare with the original.
 * CN: 待比较的配置。
 *
 * @return
 * EN: Changed TSUgreenField values, empty when the configurations match.
 * CN: 有差异的 TSUgreenField 列表，一致时为空数组。
 */
+ (NSArray<NSNumber *> *)changedFieldsFrom:(TSUgreenConfigModel *)from to:(TSUgreenConfigModel *)to;

/**
 * @brief Copy one field without changing any other settings.
 * @chinese 只复制指定字段，保持目标配置的其他设置不变。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param source
 * EN: Configuration to read from.
 * CN: 提供待复制字段的配置。
 *
 * @param target
 * EN: Configuration to update in place.
 * CN: 接收该字段的目标配置。
 */
+ (void)copyField:(TSUgreenField)field from:(TSUgreenConfigModel *)source to:(TSUgreenConfigModel *)target;

#pragma mark - 枚举

/**
 * @brief Get the triple-press action name.
 * @chinese 获取三击功能名称。
 *
 * @param function
 * EN: Triple-press function reported by the device.
 * CN: 设备的三击功能。
 *
 * @return
 * EN: Localized name, including the raw code for an unknown value.
 * CN: 本地化的功能名称，未知值保留原始编号。
 */
+ (NSString *)tripleName:(TSUgreenTriplePressFunction)function;

/**
 * @brief Describe the triple-press action.
 * @chinese 获取三击功能说明。
 *
 * @param function
 * EN: Triple-press function reported by the device.
 * CN: 设备的三击功能。
 *
 * @return
 * EN: Localized description or an empty string for an unknown action.
 * CN: 本地化的功能说明，未知功能返回空字符串。
 */
+ (NSString *)tripleDescription:(TSUgreenTriplePressFunction)function;

/**
 * @brief Get the symbol for a triple-press action.
 * @chinese 获取三击功能对应的图标。
 *
 * @param function
 * EN: Triple-press function reported by the device.
 * CN: 设备的三击功能。
 *
 * @return
 * EN: SF Symbols name.
 * CN: SF Symbols 图标名。
 */
+ (NSString *)tripleSymbol:(TSUgreenTriplePressFunction)function;

/**
 * @brief Get the diagnostic name of a triple-press action.
 * @chinese 获取三击功能的诊断名称。
 *
 * @param function
 * EN: Triple-press function reported by the device.
 * CN: 设备的三击功能。
 *
 * @return
 * EN: English enum name or Unknown.
 * CN: 英文枚举名或 Unknown。
 */
+ (NSString *)tripleEnumName:(TSUgreenTriplePressFunction)function;

/**
 * @brief List triple-press choices available in the editor.
 * @chinese 列出编辑页可选的三击功能。
 *
 * @return
 * EN: Supported action codes.
 * CN: 可选择的三击功能编号。
 */
+ (NSArray<NSNumber *> *)allTripleFunctions;

/**
 * @brief Get the player theme name.
 * @chinese 获取播放器主题名称。
 *
 * @param theme
 * EN: Player theme to preview.
 * CN: 要预览的播放器主题。
 *
 * @return
 * EN: Localized theme name, including the raw code for an unknown value.
 * CN: 本地化的主题名称，未知值保留原始编号。
 */
+ (NSString *)themeName:(TSUgreenPlayerTheme)theme;

/**
 * @brief Get the diagnostic name of a player theme.
 * @chinese 获取播放器主题的诊断名称。
 *
 * @param theme
 * EN: Player theme to preview.
 * CN: 要预览的播放器主题。
 *
 * @return
 * EN: English enum name or Unknown.
 * CN: 英文枚举名或 Unknown。
 */
+ (NSString *)themeEnumName:(TSUgreenPlayerTheme)theme;

/**
 * @brief List player themes available in the editor.
 * @chinese 列出编辑页可选的播放器主题。
 *
 * @return
 * EN: Supported theme codes.
 * CN: 可选择的主题编号。
 */
+ (NSArray<NSNumber *> *)allThemes;

/**
 * @brief Describe the set of always-on pages.
 * @chinese 生成常亮页面说明。
 *
 * @param pages
 * EN: Bit mask of always-on pages.
 * CN: 常亮页面位掩码。
 *
 * @return
 * EN: Localized page list including unrecognized bits, or the label for no selection.
 * CN: 本地化的页面列表，保留未知位。未选择时返回对应说明。
 */
+ (NSString *)alwaysOnPagesText:(TSUgreenAlwaysOnPage)pages;

#pragma mark - 播放器主题配色（示意，实际以设备内置为准）

/**
 * @brief Get the highlighted lyric color in the theme preview.
 * @chinese 获取播放器主题示意图中的歌词高亮色。
 *
 * @param theme
 * EN: Player theme to preview.
 * CN: 要预览的播放器主题。
 *
 * @return
 * EN: Illustrative highlight color for the current lyric line.
 * CN: 示意图中当前歌词行的高亮色。
 */
+ (UIColor *)themeAccent:(TSUgreenPlayerTheme)theme;

/**
 * @brief Apply the selected player theme’s preview background.
 * @chinese 应用所选播放器主题的预览背景。
 *
 * @param theme
 * EN: Player theme to preview.
 * CN: 要预览的播放器主题。
 *
 * @param layer
 * EN: Layer that hosts the background.
 * CN: 用于显示背景的图层。
 */
+ (void)applyTheme:(TSUgreenPlayerTheme)theme toLayer:(CALayer *)layer;

/**
 * @brief Set the gradient direction using a CSS angle.
 * @chinese 根据 CSS 角度设置渐变的起止点。
 *
 * @param degrees
 * EN: CSS angle in degrees, clockwise from the top.
 * CN: CSS 角度，从正上方起顺时针旋转的度数。
 *
 * @param gradient
 * EN: Gradient layer to update.
 * CN: 需要更新的渐变图层。
 */
+ (void)applyCSSAngle:(CGFloat)degrees toGradient:(CAGradientLayer *)gradient;

#pragma mark - 文案与错误

/**
 * @brief Get the name of the active SDK platform.
 * @chinese 获取当前使用的 SDK 平台名。
 *
 * @return
 * EN: The platform name or Unknown.
 * CN: 平台名称或 Unknown。
 */
+ (NSString *)platformName;

/**
 * @brief Format the title of an error alert.
 * @chinese 生成错误提示的标题。
 *
 * @param error
 * EN: SDK error, or nil if unavailable.
 * CN: SDK 的错误对象，未提供时传 nil。
 *
 * @return
 * EN: Localized error title.
 * CN: 本地化的错误标题。
 */
+ (NSString *)errorTitle:(nullable NSError *)error;

/**
 * @brief Describe an SDK failure.
 * @chinese 生成 SDK 错误说明。
 *
 * @param error
 * EN: SDK error, or nil if unavailable.
 * CN: SDK 的错误对象，未提供时传 nil。
 *
 * @return
 * EN: Localized message or the original SDK description.
 * CN: 本地化的错误提示或 SDK 的原始错误描述。
 */
+ (NSString *)errorText:(nullable NSError *)error;

/**
 * @brief Format diagnostic details for an SDK error.
 * @chinese 生成便于定位问题的错误信息。
 *
 * @param error
 * EN: SDK error, or nil if unavailable.
 * CN: SDK 的错误对象，未提供时传 nil。
 *
 * @return
 * EN: Domain and code, with a symbolic name for UGREEN errors. Empty for nil.
 * CN: 错误域和错误码。绿联域错误附带错误名，传 nil 时返回空字符串。
 */
+ (NSString *)errorCode:(nullable NSError *)error;

/**
 * @brief Get the short error name for the API log.
 * @chinese 获取接口日志使用的错误简称。
 *
 * @param error
 * EN: SDK error, or nil if unavailable.
 * CN: SDK 的错误对象，未提供时传 nil。
 *
 * @return
 * EN: UGREEN error name, vendor domain and code, or UNKNOWN for nil.
 * CN: 绿联错误名或原厂商错误域及代码，传 nil 时返回 UNKNOWN。
 */
+ (NSString *)errorShortName:(nullable NSError *)error;

/**
 * @brief Format a time with second precision.
 * @chinese 格式化精确到秒的时间。
 *
 * @param date
 * EN: Date to display.
 * CN: 要展示的时间。
 *
 * @return
 * EN: Time in HH:mm:ss format.
 * CN: HH:mm:ss 格式的时间。
 */
+ (NSString *)clockSecondsString:(NSDate *)date;

/**
 * @brief Format a time with minute precision.
 * @chinese 格式化精确到分钟的时间。
 *
 * @param date
 * EN: Date to display.
 * CN: 要展示的时间。
 *
 * @return
 * EN: Time in HH:mm format.
 * CN: HH:mm 格式的时间。
 */
+ (NSString *)clockString:(NSDate *)date;

/**
 * @brief Draw a circular change indicator.
 * @chinese 绘制表示已修改的圆点标记。
 *
 * @param color
 * EN: Drawing color.
 * CN: 绘制颜色。
 *
 * @param diameter
 * EN: Dot diameter in points.
 * CN: 圆点直径，单位为点。
 *
 * @return
 * EN: A dot image with the specified color and diameter.
 * CN: 指定颜色和直径的圆点图片。
 */
+ (UIImage *)dotImageWithColor:(UIColor *)color diameter:(CGFloat)diameter;

/**
 * @brief Style a field title with an optional change indicator.
 * @chinese 生成可带修改标记的字段标题。
 *
 * @param title
 * EN: Field title.
 * CN: 字段标题。
 *
 * @param font
 * EN: Font for the title.
 * CN: 标题字体。
 *
 * @param color
 * EN: Drawing color.
 * CN: 绘制颜色。
 *
 * @param dotColor
 * EN: Color of the change indicator, or nil to omit it.
 * CN: 已修改标记的颜色，传 nil 时隐藏标记。
 *
 * @return
 * EN: Attributed title with an optional trailing dot.
 * CN: 带有可选尾部圆点的富文本标题。
 */
+ (NSAttributedString *)title:(NSString *)title font:(UIFont *)font color:(UIColor *)color modifiedDotColor:(nullable UIColor *)dotColor;

@end

NS_ASSUME_NONNULL_END
