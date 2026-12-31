//
//  TSDialPreviewView.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
@class TSDialEditorState, TSCustomDialStyleConstraint, TSPeripheralScreen;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Previews rectangular and round watch faces and plays animated content.
 * @chinese 用于方形和圆形表盘预览及动态内容播放的视图。
 */
@interface TSDialPreviewView : UIView

/**
 * @brief Show the AI editor’s case and band while preserving the device’s screen proportions and corners. Defaults to NO.
 * @chinese 使用 AI 创作页的表壳与表带外观，屏幕仍按设备实际比例和圆角显示。默认为 NO。
 */
@property (nonatomic, assign) BOOL aiWatchFaceMode;

/**
 * @brief Called when the user requests an enlarged preview.
 * @chinese 用户请求放大预览时触发的回调。
 */
@property (nonatomic, copy, nullable) void (^onExpandRequested)(void);

/**
 * @brief User playback preference.
 * @chinese 用户播放选择。
 */
@property (nonatomic, assign, getter=isPlaying) BOOL playing;

/**
 * @brief Whether the view shows an enlarged watch face.
 * @chinese 是否以放大模式展示表盘。
 */
@property (nonatomic, assign) BOOL enlarged;

/**
 * @brief Watch scale for an installed preview.
 * @chinese 已安装预览的表壳比例，默认 0.67。
 */
@property (nonatomic, assign) CGFloat installedPreviewScale;

/**
 * @brief Display a single image without adding editor time or animation layers.
 * @chinese 直接展示表盘成品或背景图，不叠加编辑器的时间或动画图层。
 *
 * @param image
 * EN: Preview image, or nil to show the unavailable state.
 * CN: 要展示的预览图，传入 nil 时显示暂无预览的提示。
 *
 * @param screen
 * EN: Screen size and shape of the watch, if known.
 * CN: 手表的屏幕尺寸和形状，未知时可传入 nil。
 */
- (void)configureWithInstalledImage:(nullable UIImage *)image screen:(nullable TSPeripheralScreen *)screen;

/**
 * @brief Render the selected background and time overlay using the device screen geometry.
 * @chinese 按设备屏幕参数渲染当前背景和时间图层。
 *
 * @param state
 * EN: Editor state containing the selected material and time settings.
 * CN: 包含所选素材和时间设置的编辑状态。
 *
 * @param screen
 * EN: Target screen size, shape and corner radius.
 * CN: 目标屏幕的尺寸、形状和圆角半径。
 *
 * @param constraint
 * EN: Available time positions and style constraints.
 * CN: 可用的时间位置和样式约束。
 *
 * @param timeImage
 * EN: Preview image for the selected time style, or nil to hide the time.
 * CN: 所选时间样式的预览图，传入 nil 时隐藏时间。
 */
- (void)configureWithState:(TSDialEditorState *)state screen:(TSPeripheralScreen *)screen
               constraint:(nullable TSCustomDialStyleConstraint *)constraint timeImage:(nullable UIImage *)timeImage;

/**
 * @brief Pause resources without changing user preference.
 * @chinese 暂停资源但保留播放选择。
 */
- (void)suspend;

/**
 * @brief Resume according to user preference.
 * @chinese 按用户选择恢复播放。
 */
- (void)resume;
@end

NS_ASSUME_NONNULL_END
