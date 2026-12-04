#import "TSAIDeviceBridge.h"
#import "TSAIDeviceCommandResult.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Optional existing device command execution capability
 * @chinese 可选的设备现有指令执行能力
 */
@protocol TSAIDeviceCommandBridge <TSAIDeviceBridge>

/**
 * @brief Query commands supported by the current device and firmware
 * @chinese 查询当前设备及固件支持的指令
 * @return
 * EN: Supported command enum values.
 * CN: 支持的指令枚举集合。
 */
- (NSSet<NSNumber *> *)supportedDeviceCommandTypes;

/**
 * @brief Execute a validated command using existing device APIs
 * @chinese 使用现有设备 API 执行已校验的指令
 * @param request
 * EN: Command including the activation identity.
 * CN: 含激活身份的指令。
 * @param validation
 * EN: Recheck immediately before every write.
 * CN: 每次写入前立即复核。
 * @param completion
 * EN: One main-thread device outcome.
 * CN: 主线程单次设备结果。
 */
- (void)executeDeviceCommand:(TSAIDeviceCommandRequest *)request
                  validation:(BOOL (^)(void))validation
                  completion:(void (^)(TSAIDeviceCommandResult *result))completion;

@end

/** @brief Convert a physical device receipt to the official command outcome.
 * @chinese 将设备实际写入回执转换为官方指令结果，同时保留底层错误。
 * @param request Original command / 原指令。
 * @param error Device error, nil on verified success / 设备错误，确定写入成功时传空。
 * @return Official outcome / 官方指令结果。
 */
FOUNDATION_EXPORT TSAIDeviceCommandResult *TSAIResultForScheduleWrite(TSAIDeviceCommandRequest *request,
                                                                      NSError * _Nullable error);

NS_ASSUME_NONNULL_END
