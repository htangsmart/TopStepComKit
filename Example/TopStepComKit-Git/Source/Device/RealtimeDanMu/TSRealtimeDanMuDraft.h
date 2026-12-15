//
//  TSRealtimeDanMuDraft.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief The editor holds up to five local drafts at a time.
 * @chinese 编辑器同时保留的本地草稿上限为 5 条，与设备容量无关。
 */
FOUNDATION_EXPORT const NSUInteger kTSRealtimeDanMuMaxDraftCount;

/**
 * @brief Maximum length of a single message in UTF-8 bytes.
 * @chinese 单条弹幕文本按 UTF-8 编码计算的最大字节数。
 */
FOUNDATION_EXPORT const NSUInteger kTSRealtimeDanMuMaxTextBytes;

/**
 * @brief Minimum font size on the editor slider in device pixels.
 * @chinese 编辑器字号滑块的下限，单位为设备像素。
 */
FOUNDATION_EXPORT const NSInteger kTSRealtimeDanMuMinFontSize;

/**
 * @brief Maximum font size on the editor slider in device pixels.
 * @chinese 编辑器字号滑块的上限，单位为设备像素。
 */
FOUNDATION_EXPORT const NSInteger kTSRealtimeDanMuMaxFontSize;

/**
 * @brief Minimum speed on the editor slider in pixels per second.
 * @chinese 编辑器速度滑块的下限，单位为像素每秒。
 */
FOUNDATION_EXPORT const NSInteger kTSRealtimeDanMuMinSpeed;

/**
 * @brief Maximum speed on the editor slider in pixels per second.
 * @chinese 编辑器速度滑块的上限，单位为像素每秒。
 */
FOUNDATION_EXPORT const NSInteger kTSRealtimeDanMuMaxSpeed;

/**
 * @brief A local draft for editing one real-time danmaku message.
 * @chinese 用于编辑单条实时弹幕的本地草稿。
 *
 * @discussion
 * [EN]: Drafts may be incomplete while editing. Validate each draft before sending a batch.
 *       The device manages the text color separately for all messages.
 * [CN]: 编辑中的草稿允许暂时缺少内容，批量发送前需逐条校验。文字颜色由设备统一配置。
 */
@interface TSRealtimeDanMuDraft : NSObject <NSCopying>

/**
 * @brief Message text, initially empty. Sending requires 1 to 128 UTF-8 bytes.
 * @chinese 弹幕文本，初始为空字符串。发送时 UTF-8 编码长度须为 1 至 128 字节。
 *
 * @discussion
 * [EN]: The editor stores the full draft so the user can correct excess input.
 * [CN]: 编辑期间保留完整原文，便于用户修改超长内容。
 *
 * @note
 * [EN]: The send limit counts encoded bytes, including multibyte characters.
 * [CN]: 发送限制按编码字节计算，中文和表情可能占用多个字节。
 */
@property (nonatomic, copy) NSString *text;

/**
 * @brief Message owner, either the user (default) or a friend.
 * @chinese 弹幕归属，可选本人或好友，默认为本人。
 *
 * @discussion
 * [EN]: This value determines which ownership filter includes the message after a successful readback.
 * [CN]: 设备回读成功后，归属决定该弹幕出现在哪个筛选列表中。
 *
 * @note
 * [EN]: Only TSDanMuTypeMine and TSDanMuTypeFriend can be sent.
 * [CN]: 发送时仅允许 TSDanMuTypeMine 或 TSDanMuTypeFriend。
 */
@property (nonatomic, assign) TSDanMuType type;

/**
 * @brief Raw font size in device pixels, initially 32.
 * @chinese 输入的原始字号，单位为设备像素，默认值为 32。
 *
 * @discussion
 * [EN]: The editor keeps the original integer until validation to prevent byte truncation.
 * [CN]: 编辑器在校验完成前保留原始整数，避免提前收窄导致截断。
 *
 * @note
 * [EN]: The slider spans 12 to 64. The send range is 1 to 255 before conversion to UInt8.
 * [CN]: 滑块范围为 12 至 64。发送前按 1 至 255 校验原始值，通过后才转为 UInt8。
 */
@property (nonatomic, assign) NSInteger fontSize;

/**
 * @brief Raw scrolling speed in pixels per second, initially 60.
 * @chinese 输入的原始滚动速度，单位为像素每秒，默认值为 60。
 *
 * @discussion
 * [EN]: The draft passes the chosen speed explicitly to the send model.
 * [CN]: 将用户选中的速度显式写入待发送模型。
 *
 * @note
 * [EN]: The slider spans 10 to 200. The send range is 1 to 255 before conversion to UInt8.
 * [CN]: 滑块范围为 10 至 200。发送前按 1 至 255 校验原始值，通过后才转为 UInt8。
 */
@property (nonatomic, assign) NSInteger speed;

/**
 * @brief Device animation, initially none. Other choices are heart and the two birthday effects.
 * @chinese 设备动画，默认无动画，另可选择爱心或两种生日动效。
 *
 * @discussion
 * [EN]: The selected effect is passed to the watch with this message.
 * [CN]: 选中的动效随本条弹幕发送给手表。
 *
 * @note
 * [EN]: Preview symbols are illustrative. The watch supplies the actual effect.
 * [CN]: 预览符号仅作示意，实际动画资源由手表提供。
 */
@property (nonatomic, assign) TSDanMuAnimation animation;

/**
 * @brief Vertical position, initially TSDanMuRandomYCoordinate for device selection.
 * @chinese 纵坐标，默认使用 TSDanMuRandomYCoordinate 由设备随机选位。
 *
 * @discussion
 * [EN]: Fixed mode sends the selected coordinate. Random mode delegates placement to the device.
 * [CN]: 固定模式发送所选坐标，随机模式由设备决定纵向位置。
 *
 * @note
 * [EN]: Fixed values range from 0 to 32767. The device determines the visible range.
 * [CN]: 固定坐标的数值范围为 0 至 32767，实际可见范围由设备决定。
 */
@property (nonatomic, assign) NSInteger yCoordinate;

/**
 * @brief Creates an empty draft with the default send settings.
 * @chinese 使用默认发送参数创建空白草稿。
 *
 * @return
 * EN: A new editable draft with a random vertical position.
 * CN: 新建的可编辑草稿，纵坐标采用随机位置。
 */
+ (instancetype)defaultDraft;

/**
 * @brief Measures the current text using UTF-8 encoding.
 * @chinese 按 UTF-8 编码统计当前文本长度。
 *
 * @return
 * EN: Number of encoded bytes, including any beyond the send limit.
 * CN: 实际字节数，包含超出发送上限的部分。
 */
- (NSUInteger)textByteLength;

/**
 * @brief Checks whether the device should choose a vertical position.
 * @chinese 判断是否由设备随机选择纵向位置。
 *
 * @return
 * EN: YES if the draft uses TSDanMuRandomYCoordinate.
 * CN: 纵坐标为 TSDanMuRandomYCoordinate 时返回 YES。
 */
- (BOOL)isRandomPosition;

/**
 * @brief Replaces the current vertical position with TSDanMuRandomYCoordinate.
 * @chinese 将当前纵坐标重置为设备随机选位标记 TSDanMuRandomYCoordinate。
 */
- (void)useRandomPosition;

/**
 * @brief Converts the draft to a send model after checking the two byte-sized values.
 * @chinese 检查字号和速度的原始值后，将草稿转换为发送模型。
 *
 * @return
 * EN: A new item or nil if either value is outside 1 to 255. Use validate to check all fields.
 * CN: 新建的弹幕项。字号或速度超出 1 至 255 时返回 nil。完整字段校验请使用 validate。
 */
- (nullable TSDanMuItem *)danMuItem;

/**
 * @brief Checks the raw inputs and applies the SDK's send validation rules.
 * @chinese 检查原始输入并使用 SDK 模型校验发送参数。
 *
 * @return
 * EN: nil for valid input, or a parameter error (3001) describing the invalid field.
 * CN: 校验通过时返回 nil，否则返回参数错误（3001）及原因。
 */
- (nullable NSError *)validate;

@end

NS_ASSUME_NONNULL_END
