//
//  TSRealtimeDanMuEditorView.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

@class TSRealtimeDanMuDraft;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Key for committed message text, passed as an NSString.
 * @chinese 文本字段键，值为输入法已确认的 NSString。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldText;

/**
 * @brief Key for the message owner, passed as a boxed TSDanMuType.
 * @chinese 归属字段键，值为 NSNumber 封装的 TSDanMuType。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldType;

/**
 * @brief Key for the integer font size in device pixels.
 * @chinese 字号字段键，值为设备像素数，按整数传递。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldFontSize;

/**
 * @brief Key for the integer scrolling speed in pixels per second.
 * @chinese 速度字段键，值为每秒滚动的像素数，按整数传递。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldSpeed;

/**
 * @brief Key for the selected effect, passed as a boxed TSDanMuAnimation.
 * @chinese 动画字段键，值为 NSNumber 封装的 TSDanMuAnimation。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldAnimation;

/**
 * @brief Key for the fixed vertical coordinate selected on the slider.
 * @chinese 固定纵坐标字段键，值为滑块选中的整数坐标。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldYCoordinate;

/**
 * @brief Key for position mode, passed as a boxed BOOL with YES for random.
 * @chinese 位置模式字段键，值为 NSNumber 封装的 BOOL，YES 表示随机选位。
 */
FOUNDATION_EXPORT NSString *const kTSRealtimeDanMuFieldPositionRandom;

/**
 * @brief Editor for a selected local danmaku draft.
 * @chinese 实时弹幕本地草稿编辑器。
 *
 * @discussion
 * [EN]: The controller owns the draft list. This view reports local edits and leaves device
 *       operations to the controller.
 * [CN]: 草稿列表由控制器维护。视图回传本地编辑操作，设备相关操作由控制器负责。
 */
@interface TSRealtimeDanMuEditorView : UIView

/**
 * @brief Required content height in points at the current width and position mode.
 * @chinese 当前宽度和位置模式下编辑内容所需的高度，单位为点。
 *
 * @discussion
 * [EN]: The controller uses the measured height to lay out the scrollable editor.
 * [CN]: 控制器按测量结果布局可滚动的编辑区。
 *
 * @note
 * [EN]: Zero when the width or selected draft is unavailable.
 * [CN]: 宽度无效或没有可编辑的选中草稿时为 0。
 */
@property (nonatomic, assign, readonly) CGFloat preferredHeight;

/**
 * @brief Requests selection of a local draft by its zero-based index.
 * @chinese 请求切换本地草稿，参数为从 0 开始的草稿下标。
 *
 * @discussion
 * [EN]: Called after editing ends so the controller can select the requested draft.
 * [CN]: 结束输入后回传用户选择的草稿位置。
 *
 * @note
 * [EN]: Nil by default. Validate the index against the current local drafts.
 * [CN]: 默认为 nil。控制器应按本地草稿列表校验下标。
 */
@property (nonatomic, copy, nullable) void (^onSelectDraft)(NSUInteger index);

/**
 * @brief Requests another local draft when fewer than five are present.
 * @chinese 当前草稿少于 5 条时，请求添加一条本地草稿。
 *
 * @discussion
 * [EN]: The controller creates the draft and selects it for editing.
 * [CN]: 由控制器新建草稿并选中进行编辑。
 *
 * @note
 * [EN]: Nil by default. Adding a draft sends no device command.
 * [CN]: 默认为 nil。添加草稿不会发送设备指令。
 */
@property (nonatomic, copy, nullable) void (^onAddDraft)(void);

/**
 * @brief Requests removal of the selected local draft without deleting a device message.
 * @chinese 请求移除选中的本地草稿，设备上的弹幕保留。
 *
 * @discussion
 * [EN]: The controller removes the draft and chooses the next selection.
 * [CN]: 由控制器移除当前草稿并确定下一个选中项。
 *
 * @note
 * [EN]: Nil by default. The editor keeps at least one draft.
 * [CN]: 默认为 nil。编辑器至少保留一条草稿。
 */
@property (nonatomic, copy, nullable) void (^onRemoveDraft)(void);

/**
 * @brief Reports a field key and the new value for the selected draft.
 * @chinese 回传选中草稿的字段键和新值。
 *
 * @discussion
 * [EN]: The controller applies each committed edit to the local draft.
 * [CN]: 由控制器将已确认的编辑值写入本地草稿。
 *
 * @note
 * [EN]: Text uses NSString. Other fields use NSNumber. Keep the raw integer values
 *       until the draft has checked the input range.
 * [CN]: 文本使用 NSString，其余字段使用 NSNumber。草稿检查输入范围前应保留原始整数值。
 */
@property (nonatomic, copy, nullable) void (^onValueChanged)(NSString *field, id value);

/**
 * @brief Displays the local drafts and the selected draft's editable fields.
 * @chinese 展示本地草稿列表和当前选中草稿的可编辑字段。
 *
 * @param drafts
 * EN: The controller's local drafts in display order.
 * CN: 控制器维护的本地草稿，按显示顺序排列。
 *
 * @param index
 * EN: Zero-based index of the draft to edit.
 * CN: 待编辑草稿在列表中的下标，从 0 开始。
 *
 * @param screen
 * EN: Device screen used to size the fixed-position slider. A missing height defaults to 448.
 * CN: 用于确定固定位置滑块量程的设备屏幕信息，缺少高度时按 448 计算。
 */
- (void)configureWithDrafts:(NSArray<TSRealtimeDanMuDraft *> *)drafts
              selectedIndex:(NSUInteger)index
                     screen:(nullable TSPeripheralScreen *)screen;

/**
 * @brief Ends text editing before switching drafts or submitting the current batch.
 * @chinese 在切换草稿或提交当前批次前结束文本编辑并收起键盘。
 */
- (void)endTextEditing;

@end

NS_ASSUME_NONNULL_END
