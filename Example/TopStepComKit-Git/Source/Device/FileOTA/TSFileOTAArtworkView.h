//
//  TSFileOTAArtworkView.h
//  TopStepComKit-Git_Example
//

#import <UIKit/UIKit.h>

#import "TSFileOTASession.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Adaptive watch illustration, transfer gauge and result icons for a firmware update.
 * @chinese 根据当前升级阶段和可用尺寸展示手表、传输进度环或结果图标。
 */
@interface TSFileOTAArtworkView : UIView

/**
 * @brief The phase to display. Idle also provides the device thumbnail.
 * @chinese 当前展示的升级阶段，空闲态也可作为设备缩略图。
 */
@property (nonatomic, assign) TSFileOTAPhase phase;

/**
 * @brief Transfer progress from 0 to 100, or -1 when unavailable.
 * @chinese 传输进度为 0 至 100，未知时传入 -1。
 */
@property (nonatomic, assign) NSInteger progress;

@end

NS_ASSUME_NONNULL_END
