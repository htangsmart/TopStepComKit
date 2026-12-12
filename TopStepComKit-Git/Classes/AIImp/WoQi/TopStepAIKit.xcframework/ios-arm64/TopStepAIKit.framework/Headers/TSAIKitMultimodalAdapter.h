#import "TSAIMultimodalInterface.h"

@class TSAIContext;
@protocol TSAIMultimodalProvider;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Context-bound multimodal understanding facade
 * @chinese 绑定Context的多模态理解门面
 */
@interface TSAIKitMultimodalAdapter : NSObject <TSAIMultimodalInterface>
/**
 * @brief Bind one Context and its fixed capability provider
 * @chinese 绑定Context及其固定能力实现
 * @param context
 * EN: Owning Context.
 * CN: 所属Context。
 * @param multimodalProvider
 * EN: Capability created for the same activation.
 * CN: 同次激活创建的能力。
 * @return
 * EN: Context-bound facade without SDK initialization.
 * CN: 不初始化SDK的Context门面。
 */
- (instancetype)initWithContext:(TSAIContext *)context
             multimodalProvider:(id<TSAIMultimodalProvider>)multimodalProvider NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

NS_ASSUME_NONNULL_END
