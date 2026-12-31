#import "TSAIRecordProcessingInterface.h"

@class TSAIContext;
@protocol TSAIRecordProcessingProvider;

NS_ASSUME_NONNULL_BEGIN

/** @brief Activation-bound recording processing. @chinese 绑定当前激活周期的录音后处理门面。 */
@interface TSAIKitRecordProcessingAdapter : NSObject <TSAIRecordProcessingInterface>
/**
 * @brief Bind one processing provider without starting a request.
 * @chinese 绑定一个处理服务，暂不启动请求。
 * @param context Owning context. 所属上下文。
 * @param provider Service for this activation. 本次激活的服务实例。
 * @return A scoped adapter. 本次激活的适配器。
 */
- (instancetype)initWithContext:(TSAIContext *)context provider:(id<TSAIRecordProcessingProvider>)provider;

/**
 * @brief Project provider capabilities through the start checks of a context.
 * @chinese 按上下文的启动准入判断，生成对外的录音后处理能力。
 * @param context Context to evaluate. 待判断的上下文。
 * @param provided Capabilities declared by the provider, nil when absent. 通道声明的能力，未提供时为空。
 * @return A new snapshot, never nil. 新的能力快照，始终非空。
 */
+ (TSAIRecordProcessingCapabilities *)capabilitiesForContext:(nullable TSAIContext *)context
                                                    provided:(nullable TSAIRecordProcessingCapabilities *)provided;
@end

NS_ASSUME_NONNULL_END
