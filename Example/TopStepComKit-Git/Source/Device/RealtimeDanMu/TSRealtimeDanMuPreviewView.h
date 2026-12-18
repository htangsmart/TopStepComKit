//
//  TSRealtimeDanMuPreviewView.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

@class TSRealtimeDanMuDraft;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Local backdrops for checking text contrast in the preview.
 * @chinese 用于查看本地预览文字对比度的背景选项。
 */
typedef NS_ENUM(NSInteger, TSRealtimeDanMuBackdrop) {
    /**
     * @brief Bundled image with a gradient fallback.
     * @chinese 内置示例图，缺少图片时使用渐变背景。
     */
    TSRealtimeDanMuBackdropDefault = 0,
    /**
     * @brief Black background with light preview text.
     * @chinese 纯黑背景，预览文字为浅色。
     */
    TSRealtimeDanMuBackdropBlack = 1,
    /**
     * @brief White background with dark preview text.
     * @chinese 纯白背景，预览文字为深色。
     */
    TSRealtimeDanMuBackdropWhite = 2
};

/**
 * @brief Local preview of scrolling drafts on a simulated watch screen.
 * @chinese 在模拟手表屏幕上预览本地草稿的滚动效果。
 *
 * @discussion
 * [EN]: Screen geometry follows the connected device when available. The preview uses
 *       contrasting text and symbolic effects. The device controls the actual shared color,
 *       animation resources and positioning.
 * [CN]: 预览尽量按已连接设备的屏幕形状和尺寸绘制，使用对比色文字和符号示意动效。
 *       实际弹幕的统一颜色、动画资源和显示位置由设备决定。
 */
@interface TSRealtimeDanMuPreviewView : UIView

/**
 * @brief Screen geometry for scaling. Missing dimensions default to 368 by 448.
 * @chinese 用于预览缩放的屏幕信息，缺少尺寸时按 368 × 448 绘制。
 *
 * @discussion
 * [EN]: Device geometry determines the outline and the scale used for scrolling text.
 * [CN]: 设备屏幕信息决定预览轮廓及滚动文字的缩放比例。
 *
 * @note
 * [EN]: May be nil. Fallback dimensions apply to the preview only.
 * [CN]: 允许为 nil，备用尺寸仅用于预览。
 */
@property (nonatomic, strong, nullable) TSPeripheralScreen *screen;

/**
 * @brief Local background, initially TSRealtimeDanMuBackdropDefault.
 * @chinese 本地预览背景，初始值为 TSRealtimeDanMuBackdropDefault。
 *
 * @discussion
 * [EN]: The preview adjusts text contrast to match the chosen backdrop.
 * [CN]: 预览根据选中的背景调整文字对比度。
 *
 * @note
 * [EN]: Choose the bundled image, black or white. This setting stays local.
 * [CN]: 可选择内置示例图、黑色或白色背景，仅在本地生效。
 */
@property (nonatomic, assign) TSRealtimeDanMuBackdrop backdrop;

/**
 * @brief Reports the background selected by the user without writing device settings.
 * @chinese 用户切换背景时回传选中的预览背景，此操作仅在本地生效。
 *
 * @discussion
 * [EN]: Called when the user selects a background in the preview control.
 * [CN]: 用户在预览分段控件中选择背景后触发。
 *
 * @note
 * [EN]: Nil by default. Setting backdrop directly does not invoke this callback.
 * [CN]: 默认为 nil。直接设置 backdrop 不触发回调。
 */
@property (nonatomic, copy, nullable) void (^onBackdropChanged)(TSRealtimeDanMuBackdrop backdrop);

/**
 * @brief Rebuilds the scrolling preview from valid drafts in display order.
 * @chinese 按显示顺序使用通过校验的草稿重建滚动预览。
 *
 * @param drafts
 * EN: Local drafts to preview. An empty array clears the scrolling text.
 * CN: 要预览的本地草稿，传入空数组可清除滚动文字。
 */
- (void)reloadWithDrafts:(NSArray<TSRealtimeDanMuDraft *> *)drafts;

/**
 * @brief Starts frame updates while the preview is visible. Repeated calls are safe.
 * @chinese 预览可见时启动逐帧刷新，重复调用不会创建多个刷新任务。
 */
- (void)resume;

/**
 * @brief Stops frame updates when the preview leaves the screen and preserves its contents.
 * @chinese 离开预览页面时停止逐帧刷新，保留当前预览内容。
 */
- (void)suspend;

@end

NS_ASSUME_NONNULL_END
