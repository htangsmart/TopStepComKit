//
//  TSBudsConfig.h
//  TopStepBudsKit
//

#import "TSBudsKitBase.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Buds device configuration adapter
 * @chinese Buds 设备配置适配器
 *
 * @discussion
 * EN: Adapts physical operation mapping, AI image resolution, video frame direction and voice wake-up.
 *     Audio work mode uses its dedicated interface.
 * CN: 适配物理操作映射、AI 识图清晰度、录像画幅方向和语音唤醒配置，音频工作模式使用独立接口。
 *
 * @note
 * EN: Check each capability separately. Configuration groups without a public SDK API return NotSupport.
 * CN: 须分别检查各项配置能力。SDK 缺少公开 API 的配置分组返回 NotSupport。
 */
@interface TSBudsConfig : TSBudsKitBase <TSBudsConfigInterface>
@end

NS_ASSUME_NONNULL_END
