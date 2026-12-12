#import <Foundation/Foundation.h>
#import "TSAIProvider.h"
#import "TSAIServiceCapabilityProviding.h"
#import "TSAIDeviceCommandSource.h"

@class TSAIWoQiRuntime;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Root provider for the WoQi SDK
 * @chinese WoQi SDK 根 Provider
 */
@interface TSAIWoQiProvider : NSObject <TSAIProvider, TSAIServiceCapabilityProviding, TSAIDeviceCommandSource>

/**
 * @brief Context-owned internal runtime
 * @chinese Context 持有的内部 Runtime
 * @discussion
 * [EN]: Business adapters share this owner instead of creating SDK managers directly.
 * [CN]: 业务适配器共享该所有者，不直接创建 SDK Manager。
 * @note
 * [EN]: Nil before initialization. This is provider-internal integration state.
 * [CN]: 初始化前为 nil，属于 Provider 内部接线状态。
 */
@property (nonatomic, strong, readonly, nullable) TSAIWoQiRuntime *runtime;

@end

NS_ASSUME_NONNULL_END
