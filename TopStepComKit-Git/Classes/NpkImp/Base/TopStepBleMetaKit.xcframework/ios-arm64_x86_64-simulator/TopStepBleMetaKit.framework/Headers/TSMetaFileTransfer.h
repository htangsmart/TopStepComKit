//
//  TSMetaFileTransfer.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/7/30.
//

#import "TSBusinessBase.h"
#import "PbStreamParam.pbobjc.h"
#import <TopStepBleMetaKit/TSFileTransferDefines.h>

NS_ASSUME_NONNULL_BEGIN


@interface TSMetaFileTransfer : TSBusinessBase


+ (void)checkIfCanSendFileWithPath:(NSString *)filePath
                            folder:(NSString *)folder
                        completion:(void (^)(BOOL isScuccess, NSError * _Nullable error))completion;

/**
 * @brief Start fetch file data from device (Facade API)
 * @chinese 开始从设备接收文件数据（外观层接口）
 *
 * @param filePath
 * EN: The TSMetaFilePath on device to receive
 * CN: 设备端目标文件路径
 *
 * @param progress
 * EN: Transfer progress callback (0.0 - 100.0), called multiple times during transfer
 * CN: 传输进度回调（0.0 - 100.0），在传输过程中会被多次调用
 *
 * @param success
 * EN: Success callback, called when file transfer completes successfully
 * CN: 成功回调，当文件传输成功完成时调用
 *
 * @param failure
 * EN: Failure callback, called when file transfer fails
 * CN: 失败回调，当文件传输失败时调用
 *
 * @discussion
 * EN: This method starts receiving a file from the device. The progress callback will be
 *     called multiple times during the transfer to report current progress. The success
 *     callback will be called once when transfer completes successfully, and the failure
 *     callback will be called if transfer fails.
 * CN: 此方法开始从设备接收文件。进度回调在传输过程中会被多次调用来报告当前进度。
 *     成功回调在传输成功完成时会被调用一次，失败回调在传输失败时会被调用。
 *
 * @note
 * EN: Only one file transfer operation can be active at a time
 * CN: 同时只能有一个文件传输操作处于活跃状态
 */
+ (void)fetchFileWithPath:(TSMetaFilePath *)filePath
                 progress:(TSFileTransferProgressCallback _Nullable)progress
                  success:(TSReceiveFileSuccessCallback)success
                  failure:(TSReceiveFileFailureCallback)failure;


/**
 * @brief Start send file to device (Facade API)
 * @chinese 开始向设备发送文件（外观层接口）
 *
 * @param filePath
 * EN: Local file path to send
 * CN: 要发送的本地文件路径
 *
 * @param remoteFolder
 * EN: Target folder on device (e.g. "music", "dials_push", "ota")
 * CN: 设备端目标文件夹（如 "music"、"dials_push"、"ota"）
 *
 * @param fileName
 * EN: Target file name on device (e.g. "song.mp3", "12345.tar")
 * CN: 设备端目标文件名（如 "song.mp3"、"12345.tar"）
 *
 * @param progress
 * EN: Transfer progress callback (0.0 - 100.0), called multiple times during transfer
 * CN: 传输进度回调（0.0 - 100.0），在传输过程中会被多次调用
 *
 * @param success
 * EN: Success callback, called when file transfer completes successfully
 * CN: 成功回调，当文件传输成功完成时调用
 *
 * @param failure
 * EN: Failure callback, called when file transfer fails
 * CN: 失败回调，当文件传输失败时调用
 *
 * @discussion
 * EN: This method starts sending a local file to the device. The remote path is constructed
 *     internally as "remoteFolder/fileName". The progress callback will be called multiple
 *     times during the transfer to report current progress.
 * CN: 此方法开始向设备发送本地文件。远程路径由内部拼接为 "remoteFolder/fileName"。
 *     进度回调在传输过程中会被多次调用来报告当前进度。
 *
 * @note
 * EN: Only one file transfer operation can be active at a time
 * CN: 同时只能有一个文件传输操作处于活跃状态
 */
+ (void)sendFileWithLocalPath:(NSString *)filePath
                 remoteFolder:(NSString *)remoteFolder
                     fileName:(NSString *)fileName
                     progress:(TSFileTransferProgressCallback _Nullable)progress
                      success:(TSSendFileSuccessCallback)success
                      failure:(TSSendFileFailureCallback)failure;

/**
 * @brief Cancel current file transfer operation
 * @chinese 取消当前文件传输操作
 *
 * @param completion
 * EN: Completion callback with success flag and error information
 * CN: 完成回调，包含成功标志和错误信息
 *
 * @discussion
 * EN: This method cancels the current file transfer operation (either sending or receiving).
 *     The transfer process will be stopped and the device will remain in its current state.
 *     This operation cannot be undone once completed.
 * CN: 此方法取消当前的文件传输操作（发送或接收）。传输过程将被停止，设备将保持在当前状态。
 *     此操作一旦完成将无法撤销。
 *
 * @note
 * EN: If no transfer operation is currently active, this method will return success immediately
 * CN: 如果当前没有活跃的传输操作，此方法将立即返回成功
 * EN: A reserved PB transfer requires its original preparation token. An ongoing cancellation can be observed.
 * CN: PB 预留事务只接受原令牌的取消。已在清场时可共用原取消结果。
 */
+ (void)cancelFileTransferWithCompletion:(TSMetaCompletionBlock)completion;

/**
 * @brief Check whether a timed out PB or TP reservation is awaiting or just received its terminal acknowledgement.
 * @chinese 判断指定 PB 或 TP 预留事务超时后是否正在等待或刚收到清场确认。
 * @param operationIdentifier Original file operation / 原文件事务标识。
 * @return YES only for the matching pending or acknowledged operation / 仅匹配待取消或已确认的事务时返回 YES。
 */
+ (BOOL)isRecoveringFromTimeoutForOperation:(nullable NSUUID *)operationIdentifier;

/** @brief Start PB upload and return its preparation identity for scoped cancellation.
 * @chinese 开始 PB 上传并返回准备身份，仅用于所属任务取消；沿用原电量、空间和协议流程。
 * @param filePath EN: Local input. CN: 本地输入。
 * @param remoteFolder EN: Device folder. CN: 设备目录。
 * @param fileName EN: Device filename. CN: 设备文件名。
 * @param progress EN: Progress. CN: 进度。
 * @param success EN: Protocol success. CN: 协议成功。
 * @param failure EN: Failure. CN: 失败。
 * @return EN: Preparation identity or nil if rejected. CN: 准备身份，拒绝时为 nil。
 */
+ (nullable NSNumber *)beginSendingFileAtPath:(NSString *)filePath
                                 remoteFolder:(NSString *)remoteFolder
                                     fileName:(NSString *)fileName
                                     progress:(nullable TSFileTransferProgressCallback)progress
                                      success:(TSSendFileSuccessCallback)success
                                      failure:(TSSendFileFailureCallback)failure;

/**
 * @brief Start a PB upload from a pre-admitted file guard operation
 * @chinese 使用预留文件门闩登记启动 PB 上传
 * @param operationIdentifier EN: File operation returned by realtime handoff.
 * CN: 实时 owner 转换返回的文件登记。
 */
+ (nullable NSNumber *)beginSendingFileAtPath:(NSString *)filePath
                                 remoteFolder:(NSString *)remoteFolder
                                     fileName:(NSString *)fileName
                            operationIdentifier:(NSUUID *)operationIdentifier
                                      progress:(nullable TSFileTransferProgressCallback)progress
                                       success:(TSSendFileSuccessCallback)success
                                       failure:(TSSendFileFailureCallback)failure;

/** @brief Upload using the task's inclusive minimum.
 * @chinese 使用业务受理时捕获的门槛，相等可发送。旧入口按 OTA 或普通文件取出厂值。
 * @param operationIdentifier EN: Optional realtime handoff reservation. A failure closes it before the callback.
 *        A successful upload keeps it available to resume the realtime session.
 *        CN: 可选的实时会话预留登记。失败时在回调前释放，成功时保留以恢复实时会话。
 * @param minimum Inclusive minimum percentage. 包含边界的最低百分比。
 * @return Preparation identity. 准备阶段身份。
 */
+ (nullable NSNumber *)beginSendingFileAtPath:(NSString *)filePath remoteFolder:(NSString *)remoteFolder
                                    fileName:(NSString *)fileName operationIdentifier:(nullable NSUUID *)operationIdentifier
                       minimumBatteryPercent:(NSInteger)minimum progress:(nullable TSFileTransferProgressCallback)progress
                                     success:(TSSendFileSuccessCallback)success failure:(TSSendFileFailureCallback)failure;

/**
 * @brief Release a file operation reserved by a realtime handoff
 * @chinese 释放实时转换预留的文件登记
 * @param operationIdentifier EN: Operation returned by realtime handoff. CN: 实时转换返回的事务标识。
 * @param clean EN: Whether the device cleanup barrier is known. CN: 是否已知设备清场屏障完成。
 */
+ (void)finishPreacquiredOperation:(nullable NSUUID *)operationIdentifier
              deviceStateKnownClean:(BOOL)clean;
/** @brief Cancel only when the PB preparation identity still owns the sender.
 * @chinese 仅当 PB 准备身份仍持有发送器时取消，不影响其他任务。
 * @param token EN: Returned preparation identity. CN: 返回的准备身份。
 * @param completion EN: Cancellation result. CN: 取消结果。
 */
+ (void)cancelFileTransferWithPrepareToken:(NSNumber *)token completion:(TSMetaCompletionBlock)completion;


+ (void)getAvailableSpaceForPath:(TSMetaFilePath *)filePath
                      completion:(void(^)(TSMetaDirSpace * _Nullable dirSpace, NSError * _Nullable error))completion ;

@end

NS_ASSUME_NONNULL_END
