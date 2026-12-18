//
//  TSBudsConfigCapabilities.h
//  TopStepInterfaceKit
//

#import "TSKitBaseModel.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Available controls for physical inputs, images and video.
 * @chinese 设备可用的物理操作、图像和录像配置能力。
 *
 * @discussion
 * EN: This immutable model describes the availability of physical operation mappings,
 *     AI image resolution, video frame direction and voice wake-up for the current device.
 * CN: 描述当前设备的物理操作映射、AI 识图清晰度、录像画幅方向和语音唤醒能力。
 */
@interface TSBudsConfigCapabilities : TSKitBaseModel

/**
 * @brief Physical operation mapping availability
 * @chinese 物理操作映射是否可用
 *
 * @discussion
 * EN: Indicates whether the current device exposes the physical operation mapping API.
 * CN: 表示当前设备是否提供物理操作映射 API。
 *
 * @note
 * EN: NO after default initialization. An available API does not guarantee support for every
 *     operation/function combination; the device may reject specific combinations.
 * CN: 默认初始化时为 NO。API 可用不代表任意操作与功能组合均受支持，设备仍可能拒绝特定组合。
 */
@property (nonatomic, assign, readonly) BOOL supportsPhysicalOperations;

/**
 * @brief AI image resolution configuration availability
 * @chinese AI 识图清晰度配置是否可用
 *
 * @discussion
 * EN: Requires both a public SDK configuration API and support from the current device.
 * CN: 同时要求 SDK 提供公开配置 API，以及当前设备支持该配置。
 *
 * @note
 * EN: NO after default initialization or when the integrated SDK has no public configuration API.
 *     API unavailability does not imply that the firmware permanently lacks this feature.
 * CN: 默认初始化或已接入 SDK 缺少公开配置 API 时为 NO。API 不可用不代表固件永久不支持该功能。
 */
@property (nonatomic, assign, readonly) BOOL supportsAIImageResolution;

/**
 * @brief Whether the current device can switch video frame direction
 * @chinese 当前设备是否支持切换录像画幅方向
 *
 * @discussion
 * EN: YES when the device is ready, supports switching between landscape and portrait,
 *     and the setting API is available. Devices with a fixed direction may still report it.
 * CN: 设备已就绪、支持横竖屏切换且设置接口可用时为 YES。固定方向的设备仍可能提供当前方向。
 *
 * @note
 * EN: Defaults to NO and remains NO while direction information is unavailable. Read capabilities
 *     again after the device is ready or when a direction report arrives.
 * CN: 默认及尚无方向信息时为 NO。设备就绪或收到方向上报后，可重新读取 capabilities。
 */
@property (nonatomic, assign, readonly) BOOL supportsVideoRecordDirection;

/**
 * @brief On-device voice wake-up configuration availability
 * @chinese 当前设备是否支持配置语音唤醒
 *
 * @discussion
 * [EN]: The ready device exposes a voice assistant with keyword or common command support.
 * [CN]: 已就绪设备提供端侧语音助手，支持唤醒词或通用语音指令。
 *
 * @note
 * [EN]: Defaults to NO.
 * [CN]: 默认值为 NO。
 */
@property (nonatomic, assign, readonly) BOOL supportsVoiceWakeUp;

/**
 * @brief Initialize a configuration capability model
 * @chinese 初始化配置能力模型
 *
 * @param physicalOperations
 * EN: Whether physical operation mapping is available.
 * CN: 物理操作映射是否可用。
 *
 * @param imageResolution
 * EN: Whether AI image resolution configuration is available.
 * CN: AI 识图清晰度配置是否可用。
 *
 * @param videoDirection
 * EN: Whether video frame direction configuration is available.
 * CN: 录像画幅方向配置是否可用。
 *
 * @return
 * EN: Immutable capability model containing the supplied independent values.
 * CN: 包含所传各项独立能力值的不可变模型。
 */
- (instancetype)initWithPhysicalOperations:(BOOL)physicalOperations
                 imageResolution:(BOOL)imageResolution
                  videoDirection:(BOOL)videoDirection;

/**
 * @brief Initialize all independent Buds configuration capabilities
 * @chinese 初始化各项 Buds 设备配置能力
 *
 * @param physicalOperations
 * EN: Physical operation mapping support.
 * CN: 物理操作映射能力。
 *
 * @param imageResolution
 * EN: AI image resolution support.
 * CN: AI 识图清晰度能力。
 *
 * @param videoDirection
 * EN: Video frame direction support.
 * CN: 录像画幅方向能力。
 *
 * @param voiceWakeUp
 * EN: On-device voice wake-up configuration support.
 * CN: 设备端语音唤醒配置能力。
 *
 * @return
 * EN: Immutable capability snapshot.
 * CN: 不可变能力快照。
 */
- (instancetype)initWithPhysicalOperations:(BOOL)physicalOperations
                           imageResolution:(BOOL)imageResolution
                            videoDirection:(BOOL)videoDirection
                                voiceWakeUp:(BOOL)voiceWakeUp NS_DESIGNATED_INITIALIZER;

@end

NS_ASSUME_NONNULL_END
