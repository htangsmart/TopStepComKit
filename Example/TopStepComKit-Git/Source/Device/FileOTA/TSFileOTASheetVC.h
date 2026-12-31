//
//  TSFileOTASheetVC.h
//  TopStepComKit-Git_Example
//

#import "TSBaseVC.h"

@class TSFileOTASession;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Firmware update sheet purposes.
 * @chinese 固件升级页的底部弹层类型。
 */
typedef NS_ENUM(NSInteger, TSFileOTASheetKind) {
    TSFileOTASheetKindLeave,
    TSFileOTASheetKindCancel,
    TSFileOTASheetKindGuide,
};

/**
 * @brief Displays firmware guidance or confirms an action on the current task.
 * @chinese 展示升级须知，或对当前任务的返回和取消操作进行确认。
 */
@interface TSFileOTASheetVC : TSBaseVC

/**
 * @brief The purpose of the currently presented sheet.
 * @chinese 当前显示的弹层类型。
 */
@property (nonatomic, assign, readonly) TSFileOTASheetKind kind;

/**
 * @brief Create a sheet to be presented without a system transition.
 * @chinese 创建自带转场动画的弹层，展示时关闭系统转场动画。
 * @param kind Sheet purpose / 弹层类型
 * @param session Current update task / 当前升级会话
 * @param confirmation Called after dismissal for a confirmed action on a valid task / 任务有效且确认操作后在弹层关闭时回调
 * @return Configured sheet / 配置好的弹层
 */
- (instancetype)initWithKind:(TSFileOTASheetKind)kind
                     session:(TSFileOTASession *)session
                confirmation:(void (^ _Nullable)(void))confirmation;

@end

NS_ASSUME_NONNULL_END
