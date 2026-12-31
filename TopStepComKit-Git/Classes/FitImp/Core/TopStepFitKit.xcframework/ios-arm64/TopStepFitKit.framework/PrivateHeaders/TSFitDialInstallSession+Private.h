//
//  TSFitDialInstallSession+Private.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/30.
//

#import "TSFitDialInstallSession.h"

/**
 * @brief Transfer mode used to install a watch face.
 * @chinese 表盘安装使用的传输方式。
 */
typedef NS_ENUM(NSInteger, TSFitDialInstallTransport) {
    TSFitDialInstallTransportPending = 0,
    TSFitDialInstallTransportNewOTA,
    TSFitDialInstallTransportDirectDFU,
    TSFitDialInstallTransportEnteredDFU,
};

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Coordinate watch face transfer, cancellation, activation and resource cleanup.
 * @chinese 协调表盘传输、取消、激活与资源释放。
 */
@interface TSFitDialInstallSession ()

/**
 * @brief Watch face artifact to install.
 * @chinese 待安装的表盘产物。
 */
@property (nonatomic, strong) TSDialArtifact *artifact;

/**
 * @brief Module style indices used to activate the installed watch face.
 * @chinese 激活已安装表盘时使用的组件样式序号。
 */
@property (nonatomic, copy) NSArray<NSNumber *> *moduleStyles;

/**
 * @brief Path to the file prepared for transfer.
 * @chinese 准备好传输的文件路径。
 */
@property (nonatomic, copy, nullable) NSString *preparedFilePath;

/**
 * @brief Temporary directory owned by this installation.
 * @chinese 本次安装使用的专属临时目录。
 */
@property (nonatomic, copy, nullable) NSString *workingDirectoryPath;

/**
 * @brief Optional callback for installation progress on the main thread.
 * @chinese 在主线程接收安装进度的可选回调。
 */
@property (nonatomic, copy, nullable) TSDialInstallProgressBlock progressBlock;

/**
 * @brief Real transport start.
 * @chinese 经厂商启动回执或有效进度证实的开始信号。
 */
@property (nonatomic, copy, nullable) dispatch_block_t transferStarted;

/**
 * @brief Whether transport start has been reported.
 * @chinese 首次启动信号是否已发。
 */
@property (nonatomic, assign) BOOL didReportTransferStart;

/**
 * @brief Report actual transfer only once.
 * @chinese 最多交付一次真实传输启动。
 */
- (void)reportTransferStartOnce;

/**
 * @brief Check whether an installation or preview owns the transfer channel.
 * @chinese 检查安装或预览是否已占用传输通道。
 *
 * @return
 * EN: YES while reserved.
 * CN: 占用期间为 YES。
 */
+ (BOOL)hasInstallOwner;

/**
 * @brief Reserve the shared dial channel for a preview.
 * @chinese 预览期间独占表盘传输通道。
 *
 * @param owner
 * EN: Preview identity.
 * CN: 预览标识。
 *
 * @return
 * EN: YES if acquired.
 * CN: 成功占用时为 YES。
 */
+ (BOOL)acquirePreviewWithOwner:(NSString *)owner;

/**
 * @brief Release the matching preview.
 * @chinese 释放对应的预览占用。
 *
 * @param owner
 * EN: Preview identity.
 * CN: 预览标识。
 */
+ (void)releasePreviewWithOwner:(NSString *)owner;

/**
 * @brief Main-thread callback for the final installation result.
 * @chinese 在主线程接收安装最终结果的回调。
 */
@property (nonatomic, copy, nullable) TSDialInstallCompletionBlock completion;

/**
 * @brief NewOTA error retained while waiting for cancellation.
 * @chinese 等待取消结果期间暂存的 NewOTA 错误。
 */
@property (nonatomic, copy, nullable) NSError *deferredNewOTAError;

/**
 * @brief Pending NewOTA cancellation callback retained until response or timeout
 * @chinese 等待 NewOTA 取消响应或超时时暂存的回调
 */
@property (nonatomic, copy, nullable) TSCompletionBlock pendingNewOTACancelCompletion;

/**
 * @brief Transfer mode selected for this installation.
 * @chinese 本次安装选用的传输方式。
 */
@property (nonatomic, assign) TSFitDialInstallTransport transport;

/**
 * @brief Selected device slot, or NSNotFound before selection.
 * @chinese 已选定的设备表盘位，选定之前为 NSNotFound。
 */
@property (nonatomic, assign) NSInteger targetSlotIndex;

/**
 * @brief Caller-specified slot, or NSNotFound for automatic selection
 * @chinese 调用方指定的表盘位；NSNotFound 表示自动选位
 */
@property (nonatomic, assign) NSInteger requestedSlotIndex;

/**
 * @brief Push index written into the watch face package.
 * @chinese 写入表盘文件的推送序号。
 */
@property (nonatomic, assign) NSInteger pushIndex;

/**
 * @brief Target slot capacity in bytes, captured during selection.
 * @chinese 选槽时保存的目标槽位字节容量。
 */
@property (nonatomic, assign) unsigned long long targetSlotCapacityBytes;

/**
 * @brief Generation of the process-wide installation reservation.
 * @chinese 本次占用进程级安装通道的代次。
 */
@property (nonatomic, assign) NSUInteger installGeneration;

/**
 * @brief Battery link generation captured before preflight.
 * @chinese 预检前记录的物理连接代次。
 */
@property (nonatomic, assign) NSUInteger originalConnectionGeneration;

/**
 * @brief Authenticated business link.
 * @chinese 已认证的原始业务连接。
 */
@property (nonatomic, copy, nullable) NSString *originalConnectionID;

/**
 * @brief Original peripheral.
 * @chinese 预检前的设备对象。
 */
@property (nonatomic, strong, nullable) TSPeripheral *originalPeripheral;

/**
 * @brief Captured identity for an expected DFU switch.
 * @chinese 进入 DFU 前固定的原设备地址。
 */
@property (nonatomic, copy, nullable) NSString *originalMac;

/**
 * @brief Verify ownership before writing or activating.
 * @chinese 写入、激活前校验原连接归属。
 *
 * @param expectedDFU
 * EN: Whether an entered DFU round trip was expected.
 * CN: 是否预期进入专用升级模式。
 *
 * @return
 * EN: Failure or nil.
 * CN: 失败原因或空。
 */
- (nullable NSError *)connectionErrorAllowingDFUTransition:(BOOL)expectedDFU;

/**
 * @brief Generation of the current DFU transfer.
 * @chinese 当前 DFU 传输代次。
 */
@property (nonatomic, assign) NSUInteger dfuGeneration;

/**
 * @brief Generation used to discard stale cancellation callbacks.
 * @chinese 用于过滤迟到取消回调的代次。
 */
@property (nonatomic, assign) NSUInteger cancelGeneration;

/**
 * @brief Generation of the latest exit-DFU attempt
 * @chinese 最近一次退出 DFU 尝试的代次
 */
@property (nonatomic, assign) NSUInteger exitDFUAttemptGeneration;

/**
 * @brief Whether the installation has started.
 * @chinese 安装流程是否已启动。
 */
@property (nonatomic, assign) BOOL started;

/**
 * @brief Whether the installation has reached a terminal state.
 * @chinese 安装流程是否已结束。
 */
@property (nonatomic, assign) BOOL finished;

/**
 * @brief Whether the caller has requested cancellation.
 * @chinese 调用方是否已请求取消。
 */
@property (nonatomic, assign) BOOL cancellationRequested;

/**
 * @brief Whether the device cancellation command is awaiting a response.
 * @chinese 取消命令是否正在等待设备响应。
 */
@property (nonatomic, assign) BOOL cancelCommandPending;

/**
 * @brief Whether watch face activation is in progress.
 * @chinese 是否正在激活表盘。
 */
@property (nonatomic, assign) BOOL activationInFlight;

/**
 * @brief Whether a terminal result is being processed.
 * @chinese 是否正在处理终态结果。
 */
@property (nonatomic, assign) BOOL terminalInFlight;

/**
 * @brief Whether the session has released its resources.
 * @chinese 会话资源是否已释放。
 */
@property (nonatomic, assign) BOOL resourcesReleased;

/**
 * @brief Whether NewOTA has stopped accessing the installation resources.
 * @chinese NewOTA 是否已停止使用安装资源。
 */
@property (nonatomic, assign) BOOL newOTAQuiescent;

/**
 * @brief Whether watch face file preparation is in progress.
 * @chinese 是否正在准备表盘文件。
 */
@property (nonatomic, assign) BOOL preparationInFlight;

/**
 * @brief Whether a request to enter DFU mode is pending.
 * @chinese 进入 DFU 模式的请求是否仍在等待响应。
 */
@property (nonatomic, assign) BOOL enterDFURequestPending;

/**
 * @brief Whether a request to exit DFU mode is pending.
 * @chinese 退出 DFU 模式的请求是否仍在等待响应。
 */
@property (nonatomic, assign) BOOL exitDFURequestPending;

/**
 * @brief Whether this installation entered DFU mode.
 * @chinese 本次安装是否已进入 DFU 模式。
 */
@property (nonatomic, assign) BOOL enteredDFUMode;

/**
 * @brief Whether DFU transfer has stopped.
 * @chinese DFU 传输是否已经停止。
 */
@property (nonatomic, assign) BOOL dfuTransportQuiescent;

/**
 * @brief Whether the SDK has invoked the DFU start command.
 * @chinese SDK 是否已调用 DFU 启动命令。
 */
@property (nonatomic, assign) BOOL dfuStartInvoked;

/**
 * @brief Whether the device has acknowledged DFU startup.
 * @chinese 设备是否已经确认 DFU 启动。
 */
@property (nonatomic, assign) BOOL dfuStartAcknowledged;

/**
 * @brief Whether one DFU transport terminal callback has already won the race
 * @chinese 是否已有一个 DFU 传输终态回调赢得竞态
 */
@property (nonatomic, assign) BOOL dfuTerminalClaimed;

/**
 * @brief Whether the session still needs confirmation that the device left DFU mode.
 * @chinese 会话是否还需确认设备已退出 DFU 模式。
 */
@property (nonatomic, assign) BOOL requiresDFUModeExitConfirmation;

/**
 * @brief Recovery state for bounded exit-DFU retries
 * @chinese 退出 DFU 有限重试的恢复状态
 */
@property (nonatomic, assign) BOOL exitDFURetryScheduled;

/**
 * @brief Number of attempts to retry DFU mode exit.
 * @chinese 退出 DFU 模式的重试次数。
 */
@property (nonatomic, assign) NSInteger exitDFURetryCount;

/**
 * @brief Whether a deferred NewOTA result awaits processing.
 * @chinese 是否存在待处理的 NewOTA 暂存结果。
 */
@property (nonatomic, assign) BOOL deferredNewOTAResultPending;

/**
 * @brief Whether the deferred NewOTA result still requires activation.
 * @chinese 暂存的 NewOTA 结果是否还需执行表盘激活。
 */
@property (nonatomic, assign) BOOL deferredNewOTARequiresActivation;

/**
 * @brief Whether the deferred NewOTA operation succeeded.
 * @chinese 暂存的 NewOTA 操作是否成功。
 */
@property (nonatomic, assign) BOOL deferredNewOTASuccess;

/**
 * @brief Last reported percentage, or -1 before the first progress update.
 * @chinese 最近一次上报的进度百分比，首次上报前为 -1。
 */
@property (nonatomic, assign) NSInteger lastProgress;

/**
 * @brief Transfer the watch face directly over DFU.
 * @chinese 通过 DFU 直接传输表盘。
 *
 * @param filePath
 * EN: Path of the validated watch face file.
 * CN: 已通过校验的表盘文件路径。
 */
- (void)transferWithDirectDFUAtPath:(NSString *)filePath;

/**
 * @brief Enter DFU mode before transferring the watch face.
 * @chinese 进入 DFU 模式后传输表盘。
 *
 * @param filePath
 * EN: Path of the validated watch face file.
 * CN: 已通过校验的表盘文件路径。
 */
- (void)transferAfterEnteringDFUAtPath:(NSString *)filePath;

/**
 * @brief Finish the installation after any required DFU exit.
 * @chinese 在需要时先退出 DFU 模式，再结束安装。
 *
 * @param result
 * EN: Final installation result.
 * CN: 安装的最终结果。
 *
 * @param error
 * EN: Error associated with the transfer result.
 * CN: 传输结果对应的错误。
 */
- (void)finishAfterExitingDFUIfNeededWithResult:(TSDialInstallResult)result
                                           error:(NSError *)error;

/**
 * @brief Schedule a timeout while awaiting DFU cancellation.
 * @chinese 为等待 DFU 取消结果安排超时处理。
 */
- (void)scheduleDFUCancellationFallback;

/**
 * @brief Schedule the bounded public timeout for one NewOTA cancellation generation
 * @chinese 为一次 NewOTA 取消代次安排有限的公开超时
 *
 * @param generation
 * EN: Cancellation generation.
 * CN: 取消代次。
 */
- (void)scheduleNewOTACancellationTimeoutForGeneration:(NSUInteger)generation;

/**
 * @brief Reserve the shared DFU transfer channel.
 * @chinese 申请占用共享 DFU 传输通道。
 *
 * @return
 * EN: YES if this session owns the channel.
 * CN: 当前会话成功占用通道时返回 YES。
 */
- (BOOL)acquireDFUOwnership;

/**
 * @brief Release the DFU channel once transfer has stopped.
 * @chinese 确认传输已停止后释放 DFU 通道。
 */
- (void)releaseDFUOwnershipIfQuiescent;

/**
 * @brief Clean up the finished session when its files are no longer in use.
 * @chinese 安装结束且文件不再使用时清理会话资源。
 */
- (void)cleanupFinishedSessionIfSafe;

/**
 * @brief Reserve the process-wide watch face installation channel.
 * @chinese 申请占用进程级表盘安装通道。
 *
 * @return
 * EN: YES if the installation can proceed.
 * CN: 允许本次安装继续时返回 YES。
 */
- (BOOL)acquireInstallOwnership;

/**
 * @brief Release the installation channel owned by this session.
 * @chinese 释放本会话占用的安装通道。
 */
- (void)releaseInstallOwnership;

/**
 * @brief Activate the installed watch face using its selected styles.
 * @chinese 按选定样式激活已安装的表盘。
 */
- (void)activateInstalledDial;

/**
 * @brief Report installation progress on the main thread.
 * @chinese 在主线程报告安装进度。
 *
 * @param result
 * EN: Installation event to report.
 * CN: 待上报的安装事件。
 *
 * @param progress
 * EN: Progress in percent, clamped to the range 0–100.
 * CN: 进度百分比，限制在 0 至 100 之间。
 */
- (void)emitProgressResult:(TSDialInstallResult)result progress:(NSInteger)progress;

/**
 * @brief Deliver the final installation result once.
 * @chinese 仅交付一次安装最终结果。
 *
 * @param result
 * EN: Final installation result.
 * CN: 安装的最终结果。
 *
 * @param error
 * EN: Associated error, or nil on success.
 * CN: 对应的错误，成功时为 nil。
 */
- (void)finishWithResult:(TSDialInstallResult)result error:(nullable NSError *)error;

/**
 * @brief Check whether installation can continue.
 * @chinese 检查安装是否可以继续。
 *
 * @return
 * EN: YES if the session has neither ended nor received a cancellation request.
 * CN: 会话尚未结束且未收到取消请求时返回 YES。
 */
- (BOOL)isActive;

/**
 * @brief Check whether cancellation is pending.
 * @chinese 检查是否仍在等待取消。
 *
 * @return
 * EN: YES if cancellation was requested and the session has not ended.
 * CN: 已请求取消且会话尚未结束时返回 YES。
 */
- (BOOL)isCancellationRequested;

/**
 * @brief Create an error for a user-initiated cancellation.
 * @chinese 创建用户主动取消安装的错误。
 *
 * @return
 * EN: The user cancellation error in the dial error domain.
 * CN: 表盘错误域中的用户取消错误。
 */
- (NSError *)cancellationError;

/**
 * @brief Report cancellation without stop evidence.
 * @chinese 未收到中止凭据时报告取消超时。
 *
 * @return
 * EN: A timeout error when tracking transfer start, otherwise a user cancellation error.
 * CN: 追踪实际传输启动时返回超时错误，其他情况返回用户取消错误。
 */
- (NSError *)unconfirmedCancellationError;

/**
 * @brief Freeze or apply one NewOTA terminal result according to cancellation state
 * @chinese 按取消状态冻结或应用一次 NewOTA 终态
 *
 * @param success
 * EN: Whether the operation succeeded.
 * CN: 操作是否成功。
 *
 * @param requiresActivation
 * EN: Whether activation is still required.
 * CN: 是否仍需激活表盘。
 *
 * @param error
 * EN: Optional operation error.
 * CN: 可选的操作错误。
 */
- (void)handleNewOTAResultSuccess:(BOOL)success
               requiresActivation:(BOOL)requiresActivation
                            error:(nullable NSError *)error;

/**
 * @brief Check whether FitCloud explicitly reports that the device is not in DFU mode
 * @chinese 检查 FitCloud 是否明确报告设备已不在 DFU 模式
 *
 * @param error
 * EN: FitCloud exit error.
 * CN: FitCloud 退出错误。
 *
 * @return
 * EN: YES only for the explicit not-DFU error.
 * CN: 仅明确的非 DFU 错误返回 YES。
 */
- (BOOL)isConfirmedNotDFUModeError:(nullable NSError *)error;

/**
 * @brief Handle an ordinary connection event with a testable DFU snapshot
 * @chinese 使用可测试的 DFU 状态快照处理普通连接事件
 *
 * @param currentDFUMode
 * EN: Whether FitCloud still reports DFU mode.
 * CN: FitCloud 是否仍处于 DFU 模式。
 */
- (void)handleOrdinaryConnectionWithCurrentDFUMode:(BOOL)currentDFUMode;

/**
 * @brief Handle a confirmed reconnect in DFU mode
 * @chinese 处理已确认的 DFU 模式重连事件
 */
- (void)handleDFUModeReconnect;

/**
 * @brief Receive the ordinary FitCloud connection notification
 * @chinese 接收 FitCloud 普通连接通知
 *
 * @param notification
 * EN: FitCloud connection notification.
 * CN: FitCloud 连接通知。
 */
- (void)fitDialPeripheralConnected:(NSNotification *)notification;

/**
 * @brief Receive the FitCloud DFU reconnect notification
 * @chinese 接收 FitCloud DFU 模式重连通知
 *
 * @param notification
 * EN: FitCloud DFU reconnect notification.
 * CN: FitCloud DFU 重连通知。
 */
- (void)fitDialPeripheralReconnectedWithDFUMode:(NSNotification *)notification;

@end

NS_ASSUME_NONNULL_END
