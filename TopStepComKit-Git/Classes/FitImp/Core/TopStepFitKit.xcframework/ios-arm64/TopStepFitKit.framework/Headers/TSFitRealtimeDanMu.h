//
//  TSFitRealtimeDanMu.h
//  TopStepFitKit
//

#import "TSFitKitBase.h"
#import <TopStepInterfaceKit/TSRealtimeDanMuInterface.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Manages realtime danmaku and device page entry events on a Fit connection.
 * @chinese 管理 Fit 设备的实时弹幕以及设备进入弹幕页的事件。
 *
 * @discussion
 * [EN]: Reads preserve device order. Add, delete and clear share a write lock.
 *       Registration replaces the previous listener. Pass nil to stop observing.
 * [CN]: 查询保留设备原序，添加、单删和清除共用写入状态。
 *       重新注册会替换原监听，传 nil 取消监听。
 */
@interface TSFitRealtimeDanMu : TSFitKitBase <TSRealtimeDanMuInterface>
@end

NS_ASSUME_NONNULL_END
