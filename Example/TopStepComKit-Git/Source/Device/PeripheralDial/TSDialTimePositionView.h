//
//  TSDialTimePositionView.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
@class TSDialEditorState, TSCustomDialStyleConstraint;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Presents the time positions supported by the device and the current watch face template.
 * @chinese 展示设备与当前表盘模板支持的时间位置。
 */
@interface TSDialTimePositionView : UIView

/**
 * @brief Use the compact second section of the AI editor. Defaults to NO. Set before configuring the options.
 * @chinese 使用 AI 表盘编辑页第二区域的紧凑布局。默认为 NO，请在配置选项前设置。
 */
@property (nonatomic, assign) BOOL aiWatchFaceMode;

/**
 * @brief Display the time position selector in the watch preview panel with an unnumbered heading in AI mode.
 * @chinese 在手表预览弹层中独立显示时间位置选择器，标题不带序号，仅在 AI 模式下生效。
 */
@property (nonatomic, assign) BOOL watchPreviewMode;

/**
 * @brief Called with the selected time position value, independent of display order.
 * @chinese 用户选中时间位置时回调，参数为位置枚举值，与显示顺序无关。
 */
@property (nonatomic, copy, nullable) void (^onPositionSelected)(NSInteger position);

/**
 * @brief Height required for the position controls, fixed at 121 points in AI watch face mode.
 * @chinese 位置选择区所需高度，AI 表盘模式下固定为 121 点。
 */
@property (nonatomic, assign, readonly) CGFloat preferredHeight;

/**
 * @brief Display the available time positions and highlight the current selection.
 * @chinese 展示支持的时间位置并高亮当前选项。
 *
 * @param state
 * EN: Editor state containing the watch face type and selected time position.
 * CN: 包含表盘类型和当前时间位置的编辑状态。
 *
 * @param constraint
 * EN: Available layout options. AI watch face mode allows only top, left, right and bottom positions.
 * CN: 可用的布局选项。AI 表盘模式仅展示支持的上、左、右、下四个方向。
 */
- (void)configureWithState:(TSDialEditorState *)state constraint:(nullable TSCustomDialStyleConstraint *)constraint;
@end

NS_ASSUME_NONNULL_END
