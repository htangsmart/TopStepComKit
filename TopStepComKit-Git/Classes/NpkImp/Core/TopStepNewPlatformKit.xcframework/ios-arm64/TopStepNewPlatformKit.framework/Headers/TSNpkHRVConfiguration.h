#import "TSNpkKitBase.h"

NS_ASSUME_NONNULL_BEGIN
typedef void (^TSNpkHRVConfigResult)(TSAutoMonitorHRVConfigs * _Nullable, NSError * _Nullable);

/** @brief Serializes HRV settings for the active watch. @chinese 串行管理当前手表的 HRV 配置。 */
@interface TSNpkHRVConfiguration : NSObject
/** @brief Shared configuration channel. @chinese 共享配置通道。 @return Channel / 通道。 */
+ (instancetype)shared;
/** @brief Read current settings. @chinese 读取当前配置。 @param completion Result / 结果。 */
- (void)fetch:(TSNpkHRVConfigResult)completion;
/** @brief Write settings, preserving unspecified visibility. @chinese 写入计划并保留未指定的显隐设置。
 * @param config Settings / 配置。 @param completion Result / 结果。 */
- (void)push:(TSAutoMonitorConfigs *)config completion:(TSCompletionBlock)completion;
/** @brief Replace or remove an owner's observer. @chinese 替换或移除调用方的监听。
 * @param owner Observer owner / 监听归属。 @param callback Changes / 配置变更。 */
- (void)setObserver:(id)owner callback:(nullable TSNpkHRVConfigResult)callback;
@end
NS_ASSUME_NONNULL_END
