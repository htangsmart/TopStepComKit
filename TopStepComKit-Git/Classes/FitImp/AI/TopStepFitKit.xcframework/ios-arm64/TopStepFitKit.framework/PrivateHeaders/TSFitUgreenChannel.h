//
//  TSFitUgreenChannel.h
//  TopStepFitKit
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Receives the raw result of one device command.
 * @chinese 接收一次设备指令的原始结果。
 *
 * @param success
 * EN: Whether the command succeeded.
 * CN: 指令是否执行成功。
 *
 * @param value
 * EN: The payload returned by a read, or nil for writes and failed reads.
 * CN: 读取成功时的原始数据，写入或读取失败时为 nil。
 *
 * @param error
 * EN: The original error, if available.
 * CN: 底层提供的原始错误，可能为 nil。
 */
typedef void (^TSFitUgreenResponseBlock)(BOOL success, id _Nullable value, NSError *_Nullable error);

/**
 * @brief Coordinates requests for one UGREEN feature on the active Fit connection.
 * @chinese 在当前 Fit 连接上管理一个绿联功能的请求。
 *
 * @discussion
 * [EN]: Concurrent reads are independent. Only one write may be in flight per session.
 *       Completion, cancellation and timeout are serialized on the main thread.
 * [CN]: 多个读取请求独立完成，同一会话内只允许一个写入请求在执行。
 *       正常完成、取消与超时在主线程串行处理。
 */
@interface TSFitUgreenChannel : NSObject

/**
 * @brief Identity of the active business connection.
 * @chinese 当前业务连接的会话标识。
 *
 * @discussion
 * [EN]: Capture the connector's identity before validating input or dispatching an event.
 * [CN]: 校验参数或投递事件前先从连接器保存标识，避免跨连接继续处理。
 *
 * @note
 * [EN]: Nil before preparation or while operations are suspended. Never reuse it across connections.
 * [CN]: 准备完成前或业务暂停时为 nil。重连后不得复用旧标识。
 */
@property (atomic, strong, readonly, nullable) NSObject *session;

/**
 * @brief Create a channel using the feature's existing error domain.
 * @chinese 使用功能模块已有的错误域创建请求通道。
 *
 * @param domain
 * EN: Error domain for local failures.
 * CN: 本地失败使用的错误域。
 *
 * @return
 * EN: A channel with no pending operations.
 * CN: 尚无待处理请求的通道。
 */
- (instancetype)initWithDomain:(NSString *)domain;

/**
 * @brief Bind to the connector already managed by the Fit provider.
 * @chinese 关联 Fit 实例池中现有的连接器。
 *
 * @param provider
 * EN: The provider that owns the active connector.
 * CN: 持有当前连接器的实例提供方。
 */
- (void)bindToProvider:(id<TSComKitInterface>)provider;

/**
 * @brief Check that the original session is still ready to deliver results.
 * @chinese 在主线程检查原会话是否仍可接收结果。
 *
 * @param session
 * EN: Identity captured when the request or event was received.
 * CN: 接收请求或事件时保存的会话标识。
 *
 * @return
 * EN: YES only for the same, fully prepared connection.
 * CN: 仅在同一业务连接仍就绪时返回 YES。
 */
- (BOOL)isReadyForSession:(nullable NSObject *)session;

/**
 * @brief Read a value on the current connection.
 * @chinese 从当前连接读取数据。
 *
 * @param method
 * EN: FitCloudKit class method required for the read.
 * CN: 本次读取需要的 FitCloudKit 类方法。
 *
 * @param send
 * EN: Starts the read after validation and forwards the device response.
 * CN: 校验通过后发起读取并转交设备响应。
 *
 * @param completion
 * EN: Receives a non-nil value on success or the error on failure, once on the main thread.
 * CN: 在主线程回调一次。成功时返回非空对象，失败时返回错误。
 */
- (void)readMethod:(SEL)method
              send:(void (^)(TSFitUgreenResponseBlock respond))send
        completion:(void (^)(id _Nullable value, NSError *_Nullable error))completion;

/**
 * @brief Submit an exclusive write for the original session.
 * @chinese 在原会话中提交一次互斥写入。
 *
 * @param method
 * EN: FitCloudKit class method required for this command.
 * CN: 本次指令需要的 FitCloudKit 类方法。
 *
 * @param session
 * EN: Session captured at the start of the operation.
 * CN: 开始操作时保存的会话标识。
 *
 * @param send
 * EN: Starts the command after validation and forwards the device response.
 * CN: 检查通过后启动指令并转发设备响应。
 *
 * @param completion
 * EN: Optional. Receives success or an error once on the main thread. Nil still allows the write.
 * CN: 可选，在主线程接收一次成功结果或错误，传 nil 仍会执行写入。
 */
- (void)writeMethod:(SEL)method
            session:(nullable NSObject *)session
               send:(void (^)(TSCompletionBlock reply))send
         completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Finish a locally resolved write without issuing a command.
 * @chinese 在本地结束写请求，不下发设备指令。
 *
 * @param completion
 * EN: Optional write completion delivered on the main thread.
 * CN: 在主线程执行的可选写入回调。
 *
 * @param error
 * EN: A validation error, or nil for an empty batch.
 * CN: 参数校验错误，空批次成功时为 nil。
 */
+ (void)completeWrite:(nullable TSCompletionBlock)completion error:(nullable NSError *)error;

/**
 * @brief Cancel queued and pending requests without detaching from the connector.
 * @chinese 取消排队和在途请求，保留实例池中连接器的关联。
 *
 * @discussion
 * [EN]: Each cancelled request completes once on the main thread with a disconnection error.
 * [CN]: 被取消请求的完成回调在主线程执行一次，返回原会话已失效的错误。
 */
- (void)cancelPendingRequests;

@end

NS_ASSUME_NONNULL_END
