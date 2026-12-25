//
//  TSVideoRecordInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSKitBaseInterface.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Video recording maximum duration result callback
 * @chinese 录像最大时长结果回调
 *
 * @param maximumDuration
 * EN: Maximum video recording duration in minutes, valid range is 1~12
 * CN: 最大录像时长，单位分钟，有效范围 1~12
 *
 * @param error
 * EN: Error information, nil when successful
 * CN: 错误信息，成功时为 nil
 */
typedef void(^TSCameraMaxVideoRecordDurationBlock)(NSUInteger maximumDuration, NSError * _Nullable error);

/**
 * @brief Result of transferring an instant photo from the glasses over BLE.
 * @chinese 眼镜通过蓝牙回传即时照片的结果。
 *
 * @param photoData
 * EN: Complete JPEG data on success, or nil if the transfer fails.
 * CN: 回传成功时为完整 JPEG 数据，失败时为 nil。
 *
 * @param error
 * EN: Transfer error on failure, or nil on success.
 * CN: 回传失败时的错误，成功时为 nil。
 */
typedef void(^TSCameraInstantPhotoResultHandler)(NSData * _Nullable photoData,
                                                 NSError * _Nullable error);

/**
 * @brief AI photo result callback
 * @chinese AI 拍照结果回调
 *
 * @param photoData
 * EN: Original photo data returned by device, jpeg format
 * CN: 设备返回的原始照片数据，jpeg 格式
 *
 * @param enhancedPhotoData
 * EN: Enhanced photo data returned by device, jpeg format
 * CN: 设备返回的增强照片数据，jpeg 格式
 *
 * @param error
 * EN: Error information, nil when successful
 * CN: 错误信息，成功时为 nil
 */
typedef void(^TSCameraAIPhotoResultHandler)(NSData * _Nullable photoData,
                                            NSData * _Nullable enhancedPhotoData,
                                            NSError * _Nullable error);

/**
 * @brief Camera interface
 * @chinese 相机功能接口
 *
 * @discussion
 * EN: This interface defines camera related operations, including photo capture
 *     in normal or AI mode and video recording with configurable maximum duration.
 * CN: 该接口定义了与相机相关的操作，包括普通或 AI 模式拍照，以及支持设置最大时长的录像功能。
 */
@protocol TSVideoRecordInterface <TSKitBaseInterface>

/**
 * @brief Set maximum video recording duration
 * @chinese 设置最大录像时长
 *
 * @param maximumDuration
 * EN: Maximum video recording duration in minutes, valid range is 1~12
 * CN: 最大录像时长，单位分钟，有效范围 1~12
 *
 * @param completion
 * EN: Callback invoked when the setting command finishes
 * CN: 设置命令完成时回调
 */
- (void)setMaxVideoRecordDuration:(NSUInteger)maximumDuration
                       completion:(TSCompletionBlock)completion;

/**
 * @brief Get maximum video recording duration
 * @chinese 获取最大录像时长
 *
 * @param completion
 * EN: Callback invoked when the query finishes
 * CN: 查询完成时回调
 */
- (void)getMaxVideoRecordDuration:(nullable TSCameraMaxVideoRecordDurationBlock)completion;

/**
 * @brief Take a normal photo
 * @chinese 普通拍照
 *
 * @param completion
 * EN: Callback invoked when the capture command finishes
 * CN: 拍照命令完成时回调
 */
- (void)takeNormalPhotoWithCompletion:(TSCompletionBlock)completion;

@optional

/**
 * @brief Take a normal photo on glasses that push the JPEG to the phone over BLE.
 * @chinese 在支持蓝牙即时回图的眼镜上拍摄普通照片，并接收完整 JPEG。
 *
 * @discussion
 * [EN]: Use this method with glasses whose firmware supports instant photo transfer (0xBD).
 *       Check that the provider implements this optional selector before calling it.
 *       The caller is responsible for saving the JPEG to the photo library.
 * [CN]: 适用于固件支持即时照片回传（0xBD）的眼镜。调用前请确认当前 Provider 实现了此可选方法。
 *       收到 JPEG 后，由调用方负责写入系统相册。
 *
 * @param completion
 * EN: Called once on the main queue. YES means the glasses accepted the command.
 *     Any command failure, including a rejection or timeout, ends the request
 *     with NO and an error. Only an accepted command proceeds to resultHandler.
 * CN: 在主队列回调一次。YES 表示眼镜已接受命令，随后通过 resultHandler 交付回图结果。
 *     命令阶段失败（如设备拒绝或回执超时）时返回 NO 和错误，本次请求到此结束。
 *
 * @param resultHandler
 * EN: Called once on the main queue after a successful completion. Delivers the
 *     complete JPEG, or an error if transfer fails, times out or is interrupted by disconnection.
 * CN: 仅在 completion 成功后于主队列回调一次。回传成功时交付完整 JPEG；
 *     传输失败、等待照片超时或传输期间断连时交付错误。
 */
- (void)takeInstantPhotoWithCompletion:(TSCompletionBlock)completion
                         resultHandler:(TSCameraInstantPhotoResultHandler)resultHandler;

/**
 * @brief Start a BLE JPEG preview on the connected glasses. Callbacks run on the main queue.
 * @chinese 启动已连接眼镜的蓝牙 JPEG 预览。回调在主队列执行。
 * @param completion Reports whether the SDK accepted the start. 报告 SDK 是否成功启动。
 * @param frameHandler Receives complete JPEG frames after startup. 启动成功后交付完整 JPEG 帧。
 * @param finishHandler Called once after a successful start, with nil on requested stop.
 * 启动成功后结束时回调一次，主动停止成功时错误为 nil。
 */
- (void)startJPEGPreviewWithCompletion:(TSCompletionBlock)completion
                          frameHandler:(void (^)(NSData *jpeg))frameHandler
                         finishHandler:(void (^)(NSError * _Nullable error))finishHandler
    NS_SWIFT_NAME(startJPEGPreview(completion:frameHandler:finishHandler:));

/**
 * @brief Stop the owned JPEG preview. An idle session completes successfully.
 * @chinese 停止本服务启动的 JPEG 预览。空闲时直接返回成功。
 * @param completion Called on the main queue when the session ends. 会话结束时在主队列回调。
 */
- (void)stopJPEGPreviewWithCompletion:(TSCompletionBlock)completion
    NS_SWIFT_NAME(stopJPEGPreview(completion:));

@required

/**
 * @brief Take an AI photo
 * @chinese AI 拍照
 *
 * @param completion
 * EN: Callback invoked when the capture command finishes
 * CN: 拍照命令完成时回调
 *
 * @param resultHandler
 * EN: Callback invoked when device returns AI photo result data
 * CN: 设备返回 AI 拍照结果数据时回调
 */
- (void)takeAIPhotoWithCompletion:(TSCompletionBlock)completion
                    resultHandler:(nullable TSCameraAIPhotoResultHandler)resultHandler;

/**
 * @brief Start video recording
 * @chinese 开始录像
 *
 * @param completion
 * EN: Callback invoked when the start command finishes.
 *     After the command succeeds, the device starts recording and stores the video file on the device.
 *     Use the file interface to retrieve the recorded video file later.
 * CN: 开始录像命令完成时回调。
 *     命令成功后，设备会开始录像，并将视频文件保存在设备端。
 *     录像文件需要后续通过文件接口获取。
 */
- (void)startVideoRecording:(TSCompletionBlock)completion;

/**
 * @brief Stop video recording
 * @chinese 停止录像
 *
 * @param completion
 * EN: Callback invoked when the stop command finishes
 * CN: 停止录像命令完成时回调
 */
- (void)stopVideoRecording:(TSCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
