#import <Foundation/Foundation.h>
#import "TSAIMeetingCreationInterface.h"

@class TSAIContext;
@protocol TSAIMeetingCreationProvider;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Context facade for meeting creation
 * @chinese 新增能力的Context门面
 */
@interface TSAIKitMeetingCreationAdapter : NSObject <TSAIMeetingCreationInterface>
/**
 * @brief Bind the owning Context and stable capability
 * @chinese 绑定所属Context及稳定能力
 * @param context
 * EN: Owning activation Context.
 * CN: 所属激活Context。
 * @param provider
 * EN: Stable capability implementation.
 * CN: 稳定能力实现。
 * @return
 * EN: Facade with no business work started.
 * CN: 未发起业务的门面。
 */
- (instancetype)initWithContext:(TSAIContext *)context provider:(id<TSAIMeetingCreationProvider>)provider;
@end

NS_ASSUME_NONNULL_END
