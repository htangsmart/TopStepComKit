//
//  TSBudsUnit.h
//  TopStepBudsKit
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Unsupported unit settings adapter for the current AIBuds SDK.
 * @chinese 当前 AIBuds SDK 的单位设置不支持适配器。
 *
 * @discussion
 * [EN]: The bundled SDK exposes no unit or time-format read/write API. All operations
 *       report a not-supported error exactly once on the main queue. Getter values
 *       accompanying that error must be ignored; they are not device state.
 * [CN]: 当前 SDK 未公开单位或时间格式读写接口。所有操作在主队列回调一次不支持错误；
 *       读取回调携带的枚举值必须忽略，不代表设备实际状态。
 */
@interface TSBudsUnit : TSBudsKitBase <TSUnitInterface>

@end

NS_ASSUME_NONNULL_END
