#import <Foundation/Foundation.h>

#import "TSAIContextConfiguration.h"
#import "TSAIServiceContract.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Per-attempt activation input owned by the SDK assembly layer.
 * @chinese SDK 装配层持有的单次激活输入。不得将此对象传给具体 Provider。
 *
 * @discussion
 * EN: This binds one account and provider generation to the shared audio arbiter.
 *     The service still verifies the original authorization and bridge at activation.
 * CN: 将账号和服务代次绑定到宿主注入的共享音频仲裁器。激活时仍须核验原授权与原桥。
 */
@interface TSAIActivationConfiguration : NSObject <TSAIActivationInput>

/**
 * @brief Snapshot of the service configuration for this activation only.
 * @chinese 本次激活专用的配置快照。读取时隔离可变配置，保留同一网络状态源。
 */
@property (nonatomic, strong, readonly) TSAIContextConfiguration *contextConfiguration;

/**
 * @brief Bind the supplied generations to a fresh activation identifier.
 * @chinese 固定本次激活的配置和归属，并生成独立激活标识。
 * @param contextConfiguration Context settings with copyable provider values / 含可复制服务值的上下文配置
 * @param accountEpoch Account or guest generation / 账号或游客代次
 * @param providerEpoch Selected provider generation / 所选服务代次
 * @param serviceID Stable service identifier / 稳定服务标识
 * @param authorizationID Opaque authorization reference, if available / 已有授权的不透明引用，可为空
 * @param audioArbiter Shared audio arbitration service / 注入的同一音频仲裁实例
 * @return Input for one activation, or nil for invalid settings or ownership / 单次激活输入，配置或归属无效返回空
 */
- (nullable instancetype)initWithContextConfiguration:(TSAIContextConfiguration *)contextConfiguration
                                         accountEpoch:(NSUUID *)accountEpoch
                                        providerEpoch:(NSUUID *)providerEpoch
                                            serviceID:(NSString *)serviceID
                                      authorizationID:(nullable NSUUID *)authorizationID
                                         audioArbiter:(id<TSAudioResourceArbitrating>)audioArbiter
    NS_DESIGNATED_INITIALIZER
    NS_SWIFT_NAME(init(contextConfiguration:accountEpoch:providerEpoch:serviceID:authorizationID:audioArbiter:));

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
