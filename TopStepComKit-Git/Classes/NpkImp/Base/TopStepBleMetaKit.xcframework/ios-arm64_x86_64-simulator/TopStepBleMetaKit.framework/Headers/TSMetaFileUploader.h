//
//  TSMetaFileUploader.h
//  TopStepBleMetaKit
//

#import <Foundation/Foundation.h>
#import <TopStepBleMetaKit/TSFileTransferDefines.h>

@class TSMetaFileUploadRequest;
NS_ASSUME_NONNULL_BEGIN

/** @brief TP upload error domain. @chinese TP 文件上传错误域。 */
FOUNDATION_EXPORT NSErrorDomain const TSMetaFileUploadErrorDomain;

/** @brief Game upload failure userInfo flag. NO confirms no END bytes were submitted. YES means submission is possible. Absence gives no evidence.
 *  @chinese 游戏上传失败的 userInfo 标记。NO 确认 END 未提交任何字节，YES 表示可能已提交，缺失时无法据此判断。 */
static NSErrorUserInfoKey const TSMetaGameEndMayHaveBeenSubmittedKey = @"TSMetaGameEndMayHaveBeenSubmitted";

/** @brief Upload lifecycle errors. @chinese 上传生命周期错误。 */
typedef NS_ENUM(NSInteger, TSMetaFileUploadErrorCode) {
    TSMetaFileUploadErrorInvalidState = 41001,
    TSMetaFileUploadErrorConnectionChanged = 41002,
    TSMetaFileUploadErrorTimeout = 41003,
    TSMetaFileUploadErrorInvalidAcknowledgement = 41004,
    TSMetaFileUploadErrorDeviceRejected = 41005,
    TSMetaFileUploadErrorRetryExhausted = 41006,
    TSMetaFileUploadErrorCommitInProgress = 41007,
    TSMetaFileUploadErrorLowBattery = 41008,
    TSMetaFileUploadErrorNoSpace = 41009,
};

/** @brief Terminal callback delivered once on the main queue.
 *  @chinese 主线程上仅调用一次的上传终态回调。 */
typedef void (^TSMetaFileUploadCompletionBlock)(TSMetaFileTransferStatus status, NSError * _Nullable error);

/** @brief One TP file upload transaction; retain the instance to cancel it.
 *  @chinese 单次 TP 文件上传事务；保留本次实例以取消对应任务。
 *  @discussion Progress is confirmed body bytes, capped at 99 until END_ACK succeeds.
 *  进度按已确认的正文计算，END_ACK 成功之前最高为 99。 */
@interface TSMetaFileUploader : NSObject

/** @brief Current BLE connection generation. @chinese 当前 BLE 连接代次。
 *  @return Generation to capture before business preparation. / 业务准备前捕获的连接代次。 */
+ (NSUInteger)currentConnectionGeneration;

/** @brief Reserve TP before business preparation. @chinese 在业务异步准备前预留当前连接的 TP 通道。
 * @param generation Connection generation / 原连接代次。
 * @param operation Existing TP handoff or nil / 已有 TP 交接登记或 nil。
 * @param error Admission failure / 准入失败原因。
 * @return Reservation to pass to the uploader or release at preparation failure / 转交上传器或在准备失败时释放的登记。 */
+ (nullable NSUUID *)reserveForGeneration:(NSUInteger)generation preacquiredOperation:(nullable NSUUID *)operation
                                    error:(NSError * _Nullable * _Nullable)error;

/** @brief Release an unused preparation reservation. @chinese 仅释放尚未移交给上传器的同代 TP 登记。
 * @param operation Reserved upload / 预留登记。
 * @param generation Original connection generation / 原连接代次。 */
+ (void)releaseUploadReservation:(NSUUID *)operation generation:(NSUInteger)generation;

/**
 * @brief Cancel a TP upload handed off by a realtime owner, or wait for a submitted END.
 * @chinese 精确撤销实时会话移交的 TP 上传。END 已提交时等原任务完成。
 * @param identifier Original handoff identifier / 原文件交接标识。
 * @param completion Reports confirmed device cleanup after local release / 本地释放后回报设备清场是否已确认。
 * @return YES when this handoff was recognized / 匹配当前或刚结束的 TP 交接时返回 YES。
 */
+ (BOOL)cancelReservedUploadOperation:(nullable NSUUID *)identifier completion:(void (^)(BOOL clean))completion;

/** @brief Current connected peripheral identity. @chinese 当前已连接设备标识。
 *  @return Identifier, or nil when disconnected. / 已断连时返回 nil。 */
+ (nullable NSUUID *)currentPeripheralIdentifier;

/** @brief Create a single-use upload. @chinese 创建仅能启动一次的上传任务。
 *  @param request Immutable input and captured connection. / 不可变文件输入及连接上下文。
 *  @return Upload handle. / 上传句柄。 */
- (instancetype)initWithRequest:(TSMetaFileUploadRequest *)request NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/**
 * @brief Use a file guard operation reserved by a realtime handoff
 * @chinese 使用实时通道交接时预留的文件门闩登记
 * @param operationIdentifier
 * EN: File operation returned by the realtime handoff. CN: 实时交接返回的文件事务。
 */
- (void)setPreacquiredOperationIdentifier:(nullable NSUUID *)operationIdentifier;

/** @brief Prepare and start the upload. @chinese 准备文件并开始上传。
 *  @param progress Main-queue progress in percent. / 主线程百分比进度。
 *  @param completion Main-queue terminal result. / 主线程终态结果。 */
- (void)startWithProgress:(nullable TSFileTransferProgressCallback)progress
              completion:(TSMetaFileUploadCompletionBlock)completion;

/** @brief Cancel this upload before END is submitted. @chinese END 提交前取消本次上传。
 *  @param completion Main-queue cancellation result; a rejected cancellation keeps the upload alive.
 *  主线程取消结果；取消被拒绝时原上传继续。本地收尾后可在当前连接发起新的 TP 上传。 */
- (void)cancelWithCompletion:(void (^)(BOOL success, NSError * _Nullable error))completion;

@end
NS_ASSUME_NONNULL_END
