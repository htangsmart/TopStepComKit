#import "TSAIRecordProcessingProvider.h"

NS_ASSUME_NONNULL_BEGIN

@class TSAIBudsAssistantProvider, TSAIBudsManager;

/**
 * @brief Recording summary and mind map service for one AIBuds activation.
 * @chinese 当前 AIBuds 激活周期的录音摘要与导图服务。
 */
@interface TSAIBudsRecordProcessingProvider : NSObject <TSAIRecordProcessingProvider>

/**
 * @brief Bind to the same vendor and device as the assistant.
 * @chinese 与助手共用当前厂商路由和设备能力。
 * @param manager Activated manager. 当前管理器。
 * @param assistant Device summary capability provider. 设备摘要能力提供方。
 * @return A service scoped to the current context. 当前上下文的录音后处理服务。
 */
- (instancetype)initWithManager:(TSAIBudsManager *)manager assistant:(TSAIBudsAssistantProvider *)assistant;

@end

NS_ASSUME_NONNULL_END
