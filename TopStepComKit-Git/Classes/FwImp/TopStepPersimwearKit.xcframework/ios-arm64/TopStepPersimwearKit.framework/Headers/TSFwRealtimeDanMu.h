//
//  TSFwRealtimeDanMu.h
//  TopStepPersimwearKit
//

#import "TSFwKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Reports that realtime danmaku is unavailable on Persimwear.
 * @chinese Persimwear 平台的实时弹幕适配器，当前不支持实时弹幕。
 *
 * @discussion
 * [EN]: isSupport returns NO. A supplied completion runs once on the main thread
 *       with error 2004. Queries return nil. Add, delete and clear return NO.
 *       No requests are sent and no page entry handler is retained or invoked.
 * [CN]: isSupport 返回 NO。传入的完成回调在主线程执行一次，错误码为 2004。
 *       查询返回 nil，添加、删除和清除返回 NO。所有操作均不向设备发包，
 *       也不保存或触发设备进入弹幕页的回调。
 */
@interface TSFwRealtimeDanMu : TSFwKitBase <TSRealtimeDanMuInterface>

@end

NS_ASSUME_NONNULL_END
