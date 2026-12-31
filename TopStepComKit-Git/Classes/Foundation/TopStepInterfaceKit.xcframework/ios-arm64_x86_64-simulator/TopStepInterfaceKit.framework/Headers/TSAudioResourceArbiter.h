// TSAudioResourceArbiter.h
#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSDeviceAICommand.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Exclusive process audio arbitration independent of AI providers.
 *  @chinese 进程内独占音频仲裁，不依赖 AI 服务或设备实现。
 */
@interface TSAudioResourceArbiter : NSObject <TSAudioResourceArbitrating>

/** @brief Shared instance injected by the host. @chinese 宿主注入的同一实例。 */
@property (class, nonatomic, strong, readonly) TSAudioResourceArbiter *sharedArbiter NS_SWIFT_NAME(shared);

/** @brief Reserve immediately for a synchronous route admission, without invoking any callback.
 *  @chinese 为同步路由准入原子预登记，不等待任何回调。
 *  @param ownerID Original operation / 原操作。
 *  @param usage Required audio usage / 本轮用途。
 *  @param deadline Absolute uptime in seconds / 单调时钟的绝对秒数。
 *  @param error Rejection reason / 本次拒绝原因。
 *  @return The exclusive lease, or nil / 独占凭证，失败为空。
 */
- (nullable id<TSAudioResourceLease>)reserveForOwner:(NSUUID *)ownerID
                                              usage:(TSAudioResourceUsage)usage
                                           deadline:(NSTimeInterval)deadline
                                              error:(NSError * _Nullable * _Nullable)error;

/** @brief Bind actual teardown evidence to the original lease.
 *  @chinese 用实际清退结果生成绑定原凭证的释放证据。
 *  @param lease Original lease / 原占用。
 *  @param driverReleased Driver result / 驱动释放结果。
 *  @param tailReleased Playback result / 尾音释放结果。
 *  @return Proof for release only / 仅用于归还的快照。
 */
+ (id<TSAudioResourceSnapshot>)releaseEvidenceForLease:(id<TSAudioResourceLease>)lease
                                        driverReleased:(TSDeviceAIEvidence)driverReleased
                                          tailReleased:(TSDeviceAIEvidence)tailReleased
    NS_SWIFT_NAME(releaseEvidence(for:driverReleased:tailReleased:));

/** @brief Describe a resolved request without taking a lease.
 *  @chinese 结合只读状态与本轮实际选路描述权限需求，不占用资源。
 *  @param snapshot Read-only availability / 空闲快照。
 *  @param route Resolved route / 本轮选路。
 *  @return Read-only preflight / 预检结果。
 */
+ (id<TSAudioResourceSnapshot>)snapshot:(id<TSAudioResourceSnapshot>)snapshot
                      withResolvedRoute:(TSAIAudioRouteConfiguration *)route;

/** @brief Determine permission from the actual input.
 *  @chinese 仅按实际输入判断权限。
 *  @param input Selected input / 本次输入。
 *  @return Permission requirement / 是否需要授权。
 */
+ (TSAudioPermissionNeed)permissionNeedForInput:(TSAIAudioInputChannel)input;
@end

NS_ASSUME_NONNULL_END
