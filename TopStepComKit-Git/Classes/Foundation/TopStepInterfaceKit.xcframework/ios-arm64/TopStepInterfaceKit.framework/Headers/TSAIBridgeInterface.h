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
 * @brief Atomically install the recipient on this bridge when it is available.
 * @chinese 空闲时按代理身份认领。此兼容入口每个代理对象只能完成一次接入，重复接入请使用带认领标识的入口。
 *
 * @param delegate
 * EN: Recipient retained by the host or its AI context.
 * CN: 由宿主或其 AI 上下文持有的接收方。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)claimDelegate:(id<TSAIBridgeDelegate>)delegate
           completion:(TSDeviceAICompletionBlock)completion;

/**
 * @brief Release only the matching recipient and settle its pending work.
 * @chinese 仅释放仍属于指定接收方的占用，结清其待处理任务，迟到的释放不得清除继任者。
 *
 * @param expectedDelegate
 * EN: Original recipient whose ownership is to be released.
 * CN: 申请释放原占用的接收方。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)releaseDelegate:(id<TSAIBridgeDelegate>)expectedDelegate
             completion:(TSDeviceAICompletionBlock)completion;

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

/**
 * @brief Notify a device that requires a connection-level handshake that the service can accept events.
 * @chinese 接收方可接单、设备需要就绪握手时，在当前连接上发送就绪声明。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)reportServiceReadyWithCompletion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 设备 AI 交互的启动与结束

/**
 * @brief Admit an App-initiated request and expose its ID immediately for cancellation.
 * @chinese 受理 App 请求后同步提供 ID，使调用方可在启动中按原 ID 取消。
 *
 * @param coordination
 * EN: Device scene, App initiator, route and options.
 * CN: 目标场景、App 发起方、路由和选项。
 *
 * @param completion
 * EN: Receives the same ID on successful start before any device PCM, or nil and an error otherwise.
 * CN: 启动成功时先于设备 PCM 返回相同 ID，失败或取消时异步返回 nil 与错误。
 *
 * @return
 * EN: The assigned ID upon admission, or nil if admission failed, including Busy.
 * CN: 受理时返回已登记的 ID。包括 Busy 在内的未受理情况返回 nil。
 */
- (nullable NSString *)startSessionWithCoordination:(TSAIDeviceCoordination *)coordination
                                         completion:(TSDeviceAIStartCompletionBlock)completion;

/**
 * @brief Accept a device-initiated request when the AI is ready to process it.
 * @chinese AI 准备好后接受设备待启动请求，成功回执先于该次设备音频。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)acceptStartRequestForSessionID:(NSString *)sessionID
                            completion:(TSDeviceAICompletionBlock)completion;

/**
 * @brief Reject a pending device request with its original ID.
 * @chinese 拒绝设备待启动请求，并向设备回报原因。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param reason
 * EN: Reason sent to the device when supported.
 * CN: 要按设备协议反馈的拒绝原因。
 *
 * @param completion
 * EN: Result of the rejection command. The original delegate receives the terminal event separately.
 * CN: 拒绝命令的发送结果。原代理另行接收该 ID 的终态。
 */
- (void)rejectStartRequestForSessionID:(NSString *)sessionID
                                reason:(TSDeviceAIRejectionReason)reason
                            completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief End an admitted interaction, including cancellation during startup.
 * @chinese 结束已受理交互，启动中也可按原 ID 取消。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param reason
 * EN: Completed, cancelled or failed as appropriate for the caller.
 * CN: 调用方根据结果选择完成、取消或失败。
 *
 * @param completion
 * EN: Cleanup result, independent of the start completion and terminal event.
 * CN: 清理结果，独立于启动完成块及原代理的终态。
 */
- (void)endSessionWithID:(NSString *)sessionID
                  reason:(TSDeviceAIEndReason)reason
              completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Report an AI processing failure to the device in the active scene.
 * @chinese 向当前设备报告 AI 处理失败；整场交互需结束时另行调用结束方法。
 *
 * @param failure
 * EN: Standardized cause that can be converted into a device result.
 * CN: 可映射为设备结果的标准原因。
 *
 * @param stage
 * EN: Processing stage in which the error occurred.
 * CN: 失败发生的业务处理阶段。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)reportProcessingFailure:(TSDeviceAIProcessingFailure)failure
                          stage:(TSDeviceAIProcessingStage)stage
                      sessionID:(NSString *)sessionID
                     completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 语音问答

/**
 * @brief Submit the final recognized question before starting answer generation.
 * @chinese 提交最终识别的非空问句。需要设备确认时，处理方等本次操作成功后再生成答案。
 *
 * @param text
 * EN: Full text of the recognized question.
 * CN: 最终识别的完整问句。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Completes after the required device confirmation or, for devices without it, successful writing.
 * CN: 需要设备确认时在匹配确认后完成，免确认设备在写入成功后完成。
 */
- (void)sendRecognizedQuestion:(NSString *)text
                     sessionID:(NSString *)sessionID
                    completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Write the complete answer accumulated so far, including its final snapshot.
 * @chinese 写入截至当前的完整答案或终稿。被后续快照替代的中间稿回报 Superseded。
 *
 * @param fullText
 * EN: Cumulative answer text, including all earlier fragments.
 * CN: 包含前面所有片段的完整答案。
 *
 * @param isFinal
 * EN: YES for the final snapshot of this text stream.
 * CN: 该文字流的最后一份快照传 YES。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendAnswerSnapshot:(NSString *)fullText
                   isFinal:(BOOL)isFinal
                 sessionID:(NSString *)sessionID
                completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 连续对话（Chat）

/**
 * @brief Update the device display with a chat question or answer.
 * @chinese 向设备屏幕写入本次对话的累计提问或回答。
 *
 * @param snapshot
 * EN: Cumulative question or answer for its round. A changed final updates the same kind of text.
 * CN: 本轮的累计提问或回答。同一轮同一类型的终稿如有修订，可再次下发。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Called once on the bridge queue. A duplicate final or a subsequent partial for the same round and kind returns TSDeviceAIErrorSuperseded.
 * CN: 桥在串行队列回调一次。同轮同类型的重复终稿或终稿之后的非终稿返回 TSDeviceAIErrorSuperseded。
 */
- (void)sendChatSnapshot:(TSDeviceAITextSnapshot *)snapshot
               sessionID:(NSString *)sessionID
              completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 翻译

/**
 * @brief Write cumulative text to the original or translated stream.
 * @chinese 写入翻译原文或译文，各自独立更新与定稿。
 *
 * @param snapshot
 * EN: Cumulative original or translated text and its final flag.
 * CN: 原文或译文的累计全文及其终稿标记。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendTranslationSnapshot:(TSDeviceAITextSnapshot *)snapshot
                      sessionID:(NSString *)sessionID
                     completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 录音与转写

/**
 * @brief Stop recording input while keeping the interaction available for results.
 * @chinese 停止录音采集，末段音频先于输入结束事件交付，原交互仍可提交转写。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)finishRecordingInputForSessionID:(NSString *)sessionID
                              completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Pause or resume recording at the given elapsed time.
 * @chinese 按录音已进行的时间同步暂停或恢复状态。
 *
 * @param paused
 * EN: YES to pause, NO to resume.
 * CN: YES 为暂停，NO 为恢复。
 *
 * @param elapsedTime
 * EN: Nonnegative elapsed recording time in seconds.
 * CN: 自录音开始已过去的非负秒数。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)setRecordingPaused:(BOOL)paused
             atElapsedTime:(NSTimeInterval)elapsedTime
                 sessionID:(NSString *)sessionID
                completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Write recording transcript text for the current interaction.
 * @chinese 向设备写入当前录音的转写文字及结束标记。
 *
 * @param text
 * EN: Recording transcript to display.
 * CN: 要显示的录音转写文本。
 *
 * @param isFinal
 * EN: YES for the final snapshot of this text stream.
 * CN: 该文字流的最后一份快照传 YES。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendRecordingTranscript:(NSString *)text
                        isFinal:(BOOL)isFinal
                      sessionID:(NSString *)sessionID
                     completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - 设备 PCM 播放

/**
 * @brief Open one device PCM output stream for this interaction.
 * @chinese 在当前交互开启一条设备 PCM 输出流。
 *
 * @param format
 * EN: PCM format to be used by subsequent appends.
 * CN: 后续提交数据使用的 PCM 格式。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)startPCMOutputWithFormat:(TSDeviceAIPCMFormat *)format
                       sessionID:(NSString *)sessionID
                      completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Append complete PCM frames to the open device stream in order.
 * @chinese 按顺序向已开启的设备输出流追加完整 PCM 帧。
 *
 * @param data
 * EN: Frame-aligned audio in the format used to open the stream.
 * CN: 符合开流格式并按整帧对齐的音频。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)appendPCMOutputData:(NSData *)data
                  sessionID:(NSString *)sessionID
                 completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Drain queued output before closing the device PCM stream.
 * @chinese 排空已接收音频后关闭该次输出，设备交互可继续。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)finishPCMOutputForSessionID:(NSString *)sessionID
                         completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Cancel pending playback and release the output stream.
 * @chinese 取消待播放音频并释放输出资源，保留当前设备交互。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)cancelPCMOutputForSessionID:(NSString *)sessionID
                         completion:(nullable TSDeviceAICompletionBlock)completion;

#pragma mark - AI 表盘

/**
 * @brief Submit recognized watch-face description text to the device.
 * @chinese 提交本次表盘描述的识别文字，供设备确认或索取预览图。
 *
 * @param text
 * EN: Recognized description for this watch face.
 * CN: 本次表盘的语音识别结果。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendWatchFaceTranscript:(NSString *)text
                      sessionID:(NSString *)sessionID
                     completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Provide the preview image requested for the original ID and revision.
 * @chinese 向原交互提交指定版本的表盘预览图，过期版本须拒绝。
 *
 * @param imageData
 * EN: Decodable PNG or JPEG matching the requested dimensions.
 * CN: 符合请求尺寸的可解码 PNG 或 JPEG 图片。
 *
 * @param revision
 * EN: Revision from the originating watch-face preview request.
 * CN: 原始表盘预览请求的版本号。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param completion
 * EN: Result of preview delivery. Installation has its own device result.
 * CN: 本次预览的交付结果。实际安装结果由设备后续报告。
 */
- (void)submitWatchFacePreviewImageData:(NSData *)imageData
                               revision:(NSUInteger)revision
                              sessionID:(NSString *)sessionID
                             completion:(nullable TSDeviceAICompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
