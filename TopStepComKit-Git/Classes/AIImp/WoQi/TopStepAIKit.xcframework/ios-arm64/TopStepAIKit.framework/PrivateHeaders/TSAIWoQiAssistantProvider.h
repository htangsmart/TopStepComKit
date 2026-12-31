#import <Foundation/Foundation.h>
#import "TSAIAssistantProvider.h"
#import "TSAIAssistantProvider+Internal.h"
#import "TSAIDeviceCommandSource.h"

@class TSAIWoQiRuntime;
@protocol TSAIServiceCapabilities;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Chat backed by WoQi's native playback
 * @chinese 使用 WoQi 内部播放的聊天能力
 */
@interface TSAIWoQiAssistantProvider : NSObject
    <TSAIAssistantProvider, TSAIExternalPCMChatProvider, TSAINativePlaybackChatProvider, TSAIClaimedDeviceCommandSource>

/**
 * @brief Bind the active Context dependencies
 * @chinese 绑定当前 Context 依赖
 * @param runtime
 * EN: Initialized runtime owner.
 * CN: 初始化后的 Runtime 所有者。
 * @param capabilities
 * EN: Scoped service capabilities.
 * CN: 本次授权的业务能力。
 */
- (void)configureWithRuntime:(TSAIWoQiRuntime *)runtime capabilities:(id<TSAIServiceCapabilities>)capabilities;

/**
 * @brief Check whether the command source task remains active
 * @chinese 检查指令来源任务是否仍活动
 * @param taskIdentifier
 * EN: Source task identifier.
 * CN: 来源任务标识。
 * @return
 * EN: YES for the current non-stopping task.
 * CN: 当前未停止任务返回 YES。
 */
- (BOOL)isDeviceCommandTaskActive:(NSString *)taskIdentifier;

/**
 * @brief Check authorization of a previously accepted command
 * @chinese 检查先前受理指令的授权
 * @param taskIdentifier
 * EN: Source task identifier.
 * CN: 来源任务标识。
 * @return
 * EN: YES for active or normally completed tasks.
 * CN: 活动或正常完成任务返回 YES。
 */
- (BOOL)isDeviceCommandTaskAuthorized:(NSString *)taskIdentifier;

@end

NS_ASSUME_NONNULL_END
