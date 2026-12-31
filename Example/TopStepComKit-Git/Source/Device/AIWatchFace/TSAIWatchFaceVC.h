#import "TSBaseVC.h"

@class TSAIWatchFaceSnapshot;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Displays previews from the watch and lets users create and install watch faces from the phone.
 * @chinese 展示手表发来的预览图，支持在手机上创作并安装表盘。
 */
@interface TSAIWatchFaceVC : TSBaseVC

/**
 * @brief Create a transparent overlay for a preview received from the watch.
 * @chinese 创建手表来图弹窗，直接覆盖当前页面，不创建手机表盘编辑器。
 *
 * @return
 * EN: A controller to present directly without a navigation controller.
 * CN: 可在当前页面直接展示的弹窗控制器，无需导航控制器。
 */
+ (instancetype)watchPreviewController;

/**
 * @brief Format a live or restored failure for the editor and global alerts without exposing raw errors.
 * @chinese 将实时或恢复的失败快照转换为页面和全局提示共用的文案，不显示原始错误。
 *
 * @param snapshot
 * EN: Snapshot of the failed watch face session.
 * CN: 表盘会话失败时的快照。
 *
 * @return
 * EN: User-facing explanation of the failure.
 * CN: 向用户展示的失败说明。
 */
+ (NSString *)failureMessageForSnapshot:(TSAIWatchFaceSnapshot *)snapshot;
@end

NS_ASSUME_NONNULL_END
