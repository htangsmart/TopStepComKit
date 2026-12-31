#import <TopStepInterfaceKit/TSAIBridgeInterface.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief TSDeviceAIPhase @chinese 物理阶段 */
typedef NS_ENUM(NSInteger, TSDeviceAIPhase) {
    TSDeviceAIPhaseUnknown = 0,
    TSDeviceAIPhasePending = 1,
    TSDeviceAIPhaseActive = 2,
    TSDeviceAIPhaseDraining = 3,
    TSDeviceAIPhaseEnded = 4,
};

/** @brief TSDeviceAIEvidence @chinese 原对象的释放或完成证据 */
typedef NS_ENUM(NSInteger, TSDeviceAIEvidence) {
    TSDeviceAIEvidenceUnknown = 0,
    TSDeviceAIEvidencePending = 1,
    TSDeviceAIEvidenceConfirmed = 2,
    TSDeviceAIEvidenceIsolated = 3,
    TSDeviceAIEvidenceNotApplicable = 4,
    TSDeviceAIEvidenceFailed = 5,
};

/** @brief TSDeviceAIOutcome @chinese 原会话状态，结束与释放分别取证 */
@protocol TSDeviceAIOutcome <NSObject>
/** @brief sessionID @chinese 公开会话号，同桥生命周期内不复用 */
@property (nonatomic, copy, readonly) NSString *sessionID;
/** @brief claimID @chinese 原认领 */
@property (nonatomic, copy, readonly) NSUUID *claimID;
/** @brief transactionID @chinese 入口事务号 */
@property (nonatomic, copy, readonly) NSUUID *transactionID;
/** @brief phase @chinese 物理阶段 */
@property (nonatomic, assign, readonly) TSDeviceAIPhase phase;
/** @brief releaseEvidence @chinese 物理释放证明 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence releaseEvidence;
/** @brief reason @chinese 首次有效结束原因 */
@property (nonatomic, assign, readonly) TSDeviceAIEndReason reason;
/** @brief error @chinese 原操作错误 */
@property (nonatomic, copy, readonly, nullable) NSError *error;
@end

/** @brief TSDeviceAIOutcomeReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSDeviceAIOutcomeReply)(id<TSDeviceAIOutcome> _Nullable value, NSError * _Nullable error);
/** @brief Claim scoped interaction @chinese 同一原桥扩展，写入仅限原认领 */
@protocol TSDeviceAIScopedSession <TSAIBridgeInterface>
#pragma mark - 设备 AI 交互的启动与结束

/**
 * @brief Admit an App-initiated request and expose its ID immediately for cancellation.
 * @chinese 受理 App 请求后同步提供 ID，使调用方可在启动中按原 ID 取消。
 *
 * @param coordination
 * EN: Device scene, App initiator, route and options.
 * CN: 目标场景、App 发起方、路由和选项。
 *
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the same ID on successful start before any device PCM, or nil and an error otherwise.
 * CN: 启动成功时先于设备 PCM 返回相同 ID，失败或取消时异步返回 nil 与错误。
 *
 * @return
 * EN: The assigned ID upon admission, or nil if admission failed, including Busy.
 * CN: 受理时返回已登记的 ID。包括 Busy 在内的未受理情况返回 nil。
 */
- (nullable NSString *)startSessionWithCoordination:(TSAIDeviceCoordination *)coordination
                                           forClaim:(NSUUID *)claimID
                                         completion:(TSDeviceAIStartCompletionBlock)completion;

/**
 * @brief Accept a device-initiated request when the AI is ready to process it.
 * @chinese AI 准备好后接受设备待启动请求，成功回执先于该次设备音频。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)acceptStartRequestForSessionID:(NSString *)sessionID
                              forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Result of the rejection command. The original delegate receives the terminal event separately.
 * CN: 拒绝命令的发送结果。原代理另行接收该 ID 的终态。
 */
- (void)rejectStartRequestForSessionID:(NSString *)sessionID
                                reason:(TSDeviceAIRejectionReason)reason
                              forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Cleanup result, independent of the start completion and terminal event.
 * CN: 清理结果，独立于启动完成块及原代理的终态。
 */
- (void)endSessionWithID:(NSString *)sessionID
                  reason:(TSDeviceAIEndReason)reason
                forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)reportProcessingFailure:(TSDeviceAIProcessingFailure)failure
                          stage:(TSDeviceAIProcessingStage)stage
                      sessionID:(NSString *)sessionID
                       forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Completes after the required device confirmation or, for devices without it, successful writing.
 * CN: 需要设备确认时在匹配确认后完成，免确认设备在写入成功后完成。
 */
- (void)sendRecognizedQuestion:(NSString *)text
                     sessionID:(NSString *)sessionID
                      forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendAnswerSnapshot:(NSString *)fullText
                   isFinal:(BOOL)isFinal
                 sessionID:(NSString *)sessionID
                  forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Called once on the bridge queue. A duplicate final or a subsequent partial for the same round and kind returns TSDeviceAIErrorSuperseded.
 * CN: 桥在串行队列回调一次。同轮同类型的重复终稿或终稿之后的非终稿返回 TSDeviceAIErrorSuperseded。
 */
- (void)sendChatSnapshot:(TSDeviceAITextSnapshot *)snapshot
               sessionID:(NSString *)sessionID
                forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendTranslationSnapshot:(TSDeviceAITextSnapshot *)snapshot
                      sessionID:(NSString *)sessionID
                       forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)finishRecordingInputForSessionID:(NSString *)sessionID
                                forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)setRecordingPaused:(BOOL)paused
             atElapsedTime:(NSTimeInterval)elapsedTime
                 sessionID:(NSString *)sessionID
                  forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendRecordingTranscript:(NSString *)text
                        isFinal:(BOOL)isFinal
                      sessionID:(NSString *)sessionID
                       forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)startPCMOutputWithFormat:(TSDeviceAIPCMFormat *)format
                       sessionID:(NSString *)sessionID
                        forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)appendPCMOutputData:(NSData *)data
                  sessionID:(NSString *)sessionID
                   forClaim:(NSUUID *)claimID
                 completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Drain queued output before closing the device PCM stream.
 * @chinese 排空已接收音频后关闭该次输出，设备交互可继续。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)finishPCMOutputForSessionID:(NSString *)sessionID
                           forClaim:(NSUUID *)claimID
                         completion:(nullable TSDeviceAICompletionBlock)completion;

/**
 * @brief Cancel pending playback and release the output stream.
 * @chinese 取消待播放音频并释放输出资源，保留当前设备交互。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)cancelPCMOutputForSessionID:(NSString *)sessionID
                           forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Receives the result of this operation once on the bridge callback queue.
 * CN: 桥在串行回调队列上交付一次本次调用结果。
 */
- (void)sendWatchFaceTranscript:(NSString *)text
                      sessionID:(NSString *)sessionID
                       forClaim:(NSUUID *)claimID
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
 * @param claimID Original acquisition / 原认领标识
 * @param completion
 * EN: Result of preview delivery. Installation has its own device result.
 * CN: 本次预览的交付结果。实际安装结果由设备后续报告。
 */
- (void)submitWatchFacePreviewImageData:(NSData *)imageData
                               revision:(NSUInteger)revision
                              sessionID:(NSString *)sessionID
                               forClaim:(NSUUID *)claimID
                             completion:(nullable TSDeviceAICompletionBlock)completion;

/** @brief Outcome for session
 * @chinese 只读原事务的阶段和释放证据，丢失记录时返回未知
 * @param sessionID Input fixed at entry / 调用时固定的输入
 * @param claimID Original claim / 原认领
 * @param completion One result on the serial callback queue / 串行回调队列结算一次
 */
- (void)outcomeForSession:(NSString *)sessionID forClaim:(NSUUID *)claimID completion:(TSDeviceAIOutcomeReply)completion;
@end

NS_ASSUME_NONNULL_END
