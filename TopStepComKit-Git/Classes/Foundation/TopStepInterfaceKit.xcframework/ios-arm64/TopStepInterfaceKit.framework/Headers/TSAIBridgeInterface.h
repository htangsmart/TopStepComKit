//
//  TSAIBridgeInterface.h
//  TopStepInterfaceKit
//

#import <TopStepInterfaceKit/TSAIBridgeDelegate.h>
#import <TopStepInterfaceKit/TSDeviceAIError.h>
#import <TopStepInterfaceKit/TSDeviceAICoordination.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeModels.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Device operations for one connection, one delegate and one active AI interaction.
 * @chinese 一个设备连接上的 AI 操作入口，同时只允许一个接收方和一个设备交互。
 *
 * @discussion
 * [EN]: All completions and delegate events are asynchronous on this bridge's serial callback queue.
 * Each supplied completion is delivered exactly once. Reuse the originating bridge and ID for every response.
 * [CN]: 调用完成块和设备事件均由原桥在串行回调队列异步交付。每个已传入的完成块仅调用一次。
 * 业务结果必须带原 ID 写回发起交互的桥。
 */
@protocol TSAIBridgeInterface <NSObject>

@required

/**
 * @brief Current recipient of device events.
 * @chinese 接收设备事件的当前代理。
 *
 * @discussion
 * [EN]: Install and release the recipient using the ownership operations.
 * [CN]: 由接收方通过认领与释放操作安装或卸下代理。
 *
 * @note
 * [EN]: The host retains this weakly held object. An unclaimed bridge has no delegate.
 * [CN]: 由宿主强持有该对象。桥使用弱引用，未认领时为空。
 */
@property (atomic, weak, readonly, nullable) id<TSAIBridgeDelegate> delegate;

/**
 * @brief Platform identifier of the SDK that owns this bridge.
 * @chinese 提供本桥的设备 SDK 的平台标识。
 *
 * @discussion
 * [EN]: The platform creates and owns this bridge for its connection.
 * [CN]: 此对象由所属平台为该连接创建并持有。
 *
 * @note
 * [EN]: Stable for the lifetime of this bridge.
 * [CN]: 在桥的生命周期内固定。
 */
@property (nonatomic, copy, readonly) NSString *platformIdentifier;

/**
 * @brief Current state of the physical device bridge.
 * @chinese 设备桥的当前连接状态。
 *
 * @discussion
 * [EN]: A waiting bridge may attach to its first device. A retired bridge remains retired.
 * [CN]: 等待连接的桥可绑定首台设备。桥完成退役后永久失效。
 *
 * @note
 * [EN]: Query per-operation support and handle errors when submitting a command.
 * [CN]: 操作支持情况需按场景查询，提交命令时仍需处理错误。
 */
@property (atomic, assign, readonly) TSDeviceAIBridgeState state;

#pragma mark - 代理归属

/**
 * @brief Claim the bridge and receive the identity of this acquisition.
 * @chinese 认领原桥并取得本次认领标识。同一代理再次接入可用此标识隔离迟到操作。
 * @param delegate The recipient retained by the caller. / 宿主强持有的事件接收方。
 * @param completion Receives the claim ID on success or the acquisition error. / 成功返回认领标识，失败返回错误。
 */
- (void)claimDelegate:(id<TSAIBridgeDelegate>)delegate
      claimCompletion:(void (^)(NSUUID * _Nullable claimID, NSError * _Nullable error))completion;

/**
 * @brief Release only the acquisition identified by the supplied claim.
 * @chinese 仅释放该标识对应的认领，原代理再次认领后旧标识失效。
 * @param claimID Original acquisition identifier. / 原认领标识。
 * @param completion Receives the cleanup result once. / 收到一次清理结果。
 */
- (void)releaseClaim:(NSUUID *)claimID completion:(TSDeviceAICompletionBlock)completion;

/**
 * @brief Report service readiness only for the original acquisition.
 * @chinese 仅为原认领报告就绪，过期标识不会向设备发送命令。
 * @param claimID Original acquisition identifier. / 原认领标识。
 * @param completion Receives the device receipt or ownership error. / 收到设备回执或归属错误。
 */
- (void)reportServiceReadyForClaim:(NSUUID *)claimID completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 设备能力与就绪

/**
 * @brief Query the device capability for this request and route.
 * @chinese 同步查询当前设备、发起方及音频路由是否支持指定操作。
 *
 * @param operation
 * EN: Capability to query.
 * CN: 要查询的设备操作。
 *
 * @param coordination
 * EN: Scene details, or nil for the connection-level service-ready operation.
 * CN: 场景与路由；连接级服务就绪操作可传 nil。
 *
 * @return
 * EN: Supported, unsupported, or unknown when evidence is unavailable.
 * CN: 已支持、未支持或信息不足。
 */
- (TSDeviceAISupport)supportForOperation:(TSDeviceAIOperation)operation
                            coordination:(nullable TSAIDeviceCoordination *)coordination;

@end

NS_ASSUME_NONNULL_END
