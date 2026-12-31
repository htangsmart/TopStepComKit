//
//  TSVideoRecordInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2026/4/30.
//

#import "TSKitBaseInterface.h"
#import "TSVideoRecordingSample.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Delivers one complete recording sample.
 * @chinese 交付一个完整的录像样本。
 *
 * @param sample
 * EN: A timestamped video or audio sample delivered on the recording's serial queue.
 * CN: 在本次录像的串行队列上交付的样本，包含视频或音频数据及其时间戳。
 */
typedef void (^TSVideoRecordingSampleBlock)(TSVideoRecordingSample *sample);

/**
 * @brief Signals the end of sample delivery for one recording.
 * @chinese 通知调用方本次录像的样本已交付完毕。
 *
 * @param error
 * EN: nil when delivery ends normally, or the error that interrupted the stream.
 * CN: 样本正常交付完毕时为 nil，录像流中断时为对应错误。
 */
typedef void (^TSVideoRecordingFinishBlock)(NSError * _Nullable error);

/**
 * @brief Delivers the RTSP stream URL after the device Wi-Fi hotspot is connected, or an error on startup failure.
 * @chinese 设备 Wi-Fi 热点连接就绪后交付 RTSP 拉流地址，启动失败时返回错误。
 */
typedef void (^TSRTSPPreviewAddressBlock)(NSString * _Nullable rtspUrl, NSError * _Nullable error);

/**
 * @brief Signals that an active RTSP live preview session has ended.
 * @chinese 通知调用方活动的 RTSP 实况预览会话已结束。
 */
typedef void (^TSRTSPPreviewFinishBlock)(NSError * _Nullable error);

/**
 * @brief Reports the configured time limit for a single recording.
 * @chinese 返回设备设置的单次录像时长上限。
 *
 * @param maximumDuration
 * EN: The limit in minutes (1–12) on success, or 0 on failure.
 * CN: 成功时为 1 至 12 分钟，失败时为 0。
 *
 * @param error
 * EN: nil on success, or the reason the duration could not be read.
 * CN: 成功时为 nil，读取失败时为对应错误。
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
 * @brief Delivers the JPEG images available for an AI capture.
 * @chinese 返回设备在本次 AI 拍照中提供的 JPEG 图像。
 *
 * @discussion
 * [EN]: On success, at least one image contains data. Check each image independently before use.
 * [CN]: 成功时至少有一张图包含数据。使用原图或增强图前，请分别检查其数据长度。
 *
 * @param photoData
 * EN: Original JPEG data, if available.
 * CN: 设备提供的原始 JPEG 数据，可能为 nil。
 *
 * @param enhancedPhotoData
 * EN: Enhanced JPEG data, if available.
 * CN: 设备提供的增强 JPEG 数据，可能为 nil。
 *
 * @param error
 * EN: nil on success. On command or image delivery failure, both images are nil and error describes the cause.
 * CN: 成功时为 nil。拍照命令或回图失败时，两份图像数据均为 nil，error 给出失败原因。
 */
typedef void(^TSCameraAIPhotoResultHandler)(NSData * _Nullable photoData,
                                            NSData * _Nullable enhancedPhotoData,
                                            NSError * _Nullable error);

/**
 * @brief Controls photo capture, video recording and live preview on the connected device.
 * @chinese 控制已连接设备的拍照、录像和实况预览。
 *
 * @discussion
 * [EN]: Use normal capture for a shutter command, instant capture to receive a normal JPEG over BLE,
 *       or AI capture to receive the original or enhanced JPEG images available from the device.
 *       Check optional selectors with respondsToSelector: before calling them.
 * [CN]: 只需触发快门时用普通拍照，需要蓝牙回传普通 JPEG 时用即时拍照，需要原图或增强图时用 AI 拍照。
 *       调用可选接口前，请先用 respondsToSelector: 检查当前实现是否提供该接口。
 */
@protocol TSVideoRecordInterface <TSKitBaseInterface>

/**
 * @brief Sets the time limit for a single video recording.
 * @chinese 设置单次录像的时长上限。
 *
 * @param maximumDuration
 * EN: Time limit in whole minutes, from 1 through 12 inclusive.
 * CN: 时长上限，单位为整分钟，有效范围为 1 至 12（含）。
 *
 * @param completion
 * EN: Called once on the main queue with YES on success or NO and an error on failure.
 * CN: 在主队列回调一次。设置成功时返回 YES，失败时返回 NO 和错误。
 */
- (void)setMaxVideoRecordDuration:(NSUInteger)maximumDuration
                       completion:(TSCompletionBlock)completion;

/**
 * @brief Reads the configured time limit for a single video recording.
 * @chinese 读取设备设置的单次录像时长上限。
 *
 * @param completion
 * EN: Optional callback invoked once on the main queue with the duration in minutes or a read error.
 * CN: 可传 nil。提供回调时，在主队列回调一次，返回时长（分钟）或读取错误。
 */
- (void)getMaxVideoRecordDuration:(nullable TSCameraMaxVideoRecordDurationBlock)completion;

/**
 * @brief Triggers a normal photo and reports the command result.
 * @chinese 触发设备的普通拍照并返回命令结果。
 *
 * @discussion
 * [EN]: This method completes with the command acknowledgement. To receive the normal photo on the phone
 *       over BLE, use takeInstantPhotoWithCompletion:resultHandler: on a device that supports it.
 * [CN]: 此方法在收到命令结果后结束。若手机需要通过蓝牙接收这张普通照片，
 *       请在支持即时回图的设备上使用 takeInstantPhotoWithCompletion:resultHandler:。
 *
 * @param completion
 * EN: Called once on the main queue with YES when the device accepts the command, or NO and an error on failure.
 * CN: 在主队列回调一次。设备接受拍照命令时返回 YES，失败时返回 NO 和错误。
 */
- (void)takeNormalPhotoWithCompletion:(TSCompletionBlock)completion;

/**
 * @brief Starts a video recording that the device saves locally.
 * @chinese 启动录像并由设备保存视频文件。
 *
 * @discussion
 * [EN]: Once the recording is saved, use the file interface to retrieve it.
 * [CN]: 录像文件保存完成后，可通过文件接口获取。
 *
 * @param completion
 * EN: Reports the start command result on the main queue. YES means the device accepted the command.
 *     On failure, the callback receives NO and an error.
 * CN: 在主队列返回启动命令的结果。设备接受命令时返回 YES，失败时返回 NO 和错误。
 */
- (void)startVideoRecording:(TSCompletionBlock)completion;

/**
 * @brief Requests that the device stop its current video recording.
 * @chinese 请求设备停止当前录像。
 *
 * @param completion
 * EN: Reports the stop command result on the main queue. YES means the device accepted the command.
 *     On failure, the callback receives NO and an error.
 * CN: 在主队列返回停止命令的结果。设备接受命令时返回 YES，失败时返回 NO 和错误。
 */
- (void)stopVideoRecording:(TSCompletionBlock)completion;


@optional

/**
 * @brief Takes a normal photo and delivers the complete JPEG to the phone over BLE.
 * @chinese 拍摄普通照片，并通过蓝牙向手机回传一张完整的 JPEG。
 *
 * @discussion
 * [EN]: Uses the same capture mode as takeNormalPhotoWithCompletion: and waits for the JPEG.
 *       Check this optional selector with respondsToSelector: before use. The device firmware must support
 *       instant photo transfer. To save the JPEG to the phone's photo library, do so in resultHandler.
 * [CN]: 与 takeNormalPhotoWithCompletion: 使用相同的普通拍照模式，并等待照片回传。
 *       调用前请用 respondsToSelector: 检查此可选方法，设备固件也须支持即时回图。
 *       如需保存到手机系统相册，请在 resultHandler 中写入收到的 JPEG。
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
 * @brief Receives one instant photo already triggered on the connected device.
 * @chinese 接收当前设备主动拍摄的一张即时照片。
 *
 * @discussion
 * [EN]: Call on the main thread when the device enters the confirmed takingPhoto state.
 *       No shutter command is sent. An existing capture keeps its own callbacks.
 * [CN]: 设备确认进入普通拍照状态时在主线程调用。不会发送快门命令，已有拍照仍由原请求接收。
 *
 * @param resultHandler
 * EN: Called once on the main queue after acceptance with JPEG data or a transfer, timeout or connection error.
 * CN: 接收成功登记后在主队列回调一次，返回 JPEG 数据或传输、超时、断连错误。
 *
 * @return
 * EN: YES if registered. NO if unavailable or busy, in which case no callback follows.
 * CN: 成功登记返回 YES。不可用或忙碌时返回 NO，不触发回调。
 */
- (BOOL)receiveDeviceInstantPhotoWithResultHandler:(TSCameraInstantPhotoResultHandler)resultHandler
    NS_SWIFT_NAME(receiveDeviceInstantPhoto(resultHandler:));

/**
 * @brief Starts a live JPEG preview over BLE.
 * @chinese 通过蓝牙启动 JPEG 实况预览。
 *
 * @param completion
 * EN: Called once on the main queue before any frames. On startup failure, receives NO and an error
 *     and the request ends here.
 * CN: 在首帧之前于主队列回调一次。启动失败时返回 NO 和错误，本次请求到此结束。
 *
 * @param frameHandler
 * EN: Receives one complete JPEG frame at a time on the main queue after startup succeeds.
 * CN: 启动成功后在主队列接收预览画面，每次回调提供一帧完整 JPEG。
 *
 * @param finishHandler
 * EN: Called once on the main queue when a started preview ends. Receives nil on a successful
 *     requested stop, or an error if the preview is interrupted.
 * CN: 已启动的预览结束时在主队列回调一次。按请求正常停止时返回 nil，异常中断时返回错误。
 */
- (void)startJPEGPreviewWithCompletion:(TSCompletionBlock)completion
                          frameHandler:(void (^)(NSData *jpeg))frameHandler
                         finishHandler:(void (^)(NSError * _Nullable error))finishHandler
    NS_SWIFT_NAME(startJPEGPreview(completion:frameHandler:finishHandler:));

/**
 * @brief Starts a JPEG preview and delivers the accompanying audio when available.
 * @chinese 启动 JPEG 实况，并交付设备随画面提供的音频。
 *
 * @param completion
 * EN: Receives the start result once on the main queue, before media delivery.
 * CN: 在交付媒体前，于主队列返回一次启动结果。
 *
 * @param frameHandler
 * EN: Receives complete JPEG frames on the main queue.
 * CN: 在主队列接收完整 JPEG 帧。
 *
 * @param audioHandler
 * EN: Receives decoded mono 16 kHz signed little-endian 16-bit PCM on the main queue.
 *     A video-only stream does not produce audio callbacks. Pass nil to receive frames only.
 * CN: 在主队列接收 16 kHz 单声道有符号 16 位小端 PCM。纯画面流没有音频回调，传 nil 仅订阅画面。
 *
 * @param finishHandler
 * EN: Called once on the main queue when a started session ends. An interruption supplies an error.
 * CN: 已启动的会话结束时在主队列回调一次，中断时返回错误。
 */
- (void)startJPEGPreviewWithCompletion:(TSCompletionBlock)completion
                          frameHandler:(void (^)(NSData *jpeg))frameHandler
                          audioHandler:(void (^ _Nullable)(NSData *pcm))audioHandler
                         finishHandler:(void (^)(NSError * _Nullable error))finishHandler
    NS_SWIFT_NAME(startJPEGPreview(completion:frameHandler:audioHandler:finishHandler:));

/**
 * @brief Stops the JPEG preview started through this interface.
 * @chinese 停止通过本接口启动的 JPEG 预览。
 *
 * @param completion
 * EN: Called once on the main queue. Stopping an active preview or finding it already idle returns YES.
 *     A failure to stop returns NO and an error.
 * CN: 在主队列回调一次。预览正常停止或已处于空闲状态时返回 YES，停止失败时返回 NO 和错误。
 */
- (void)stopJPEGPreviewWithCompletion:(TSCompletionBlock)completion
    NS_SWIFT_NAME(stopJPEGPreview(completion:));

/**
 * @brief Reports whether the connected device supports RTSP live streaming over Wi-Fi hotspot.
 * @chinese 返回当前已连接设备是否支持通过 Wi-Fi 热点进行 RTSP 实况直播。
 */
- (BOOL)isSupportRTSPPreview;

/**
 * @brief Starts an RTSP live streaming session (configures and connects device Wi-Fi hotspot) and delivers the RTSP URL.
 * @chinese 启动 RTSP 实况会话（自动配置并连接设备 Wi-Fi 热点），并在就绪后于主队列交付 RTSP 拉流地址。
 *
 * @param addressHandler
 * EN: Called once on the main queue with a non-empty RTSP URL on success, or nil and an error on startup failure.
 * CN: 在主队列回调一次。成功时交付非空 RTSP 地址与 nil 错误；失败、取消或超时时返回 nil 与对应错误。
 *
 * @param finishHandler
 * EN: Called once on the main queue when an active RTSP session ends. Receives nil on requested stop, or an error on interruption.
 * CN: 已建立的 RTSP 会话结束时在主队列回调一次。主动停止时返回 nil，热点断开或设备异常退出时返回错误。
 */
- (void)startRTSPPreviewWithAddressHandler:(TSRTSPPreviewAddressBlock)addressHandler
                             finishHandler:(nullable TSRTSPPreviewFinishBlock)finishHandler
    NS_SWIFT_NAME(startRTSPPreview(addressHandler:finishHandler:));

/**
 * @brief Stops the active RTSP live streaming session and releases the device hotspot connection.
 * @chinese 停止当前活动的 RTSP 实况会话并释放设备热点连接。
 */
- (void)stopRTSPPreviewWithCompletion:(nullable TSCompletionBlock)completion
    NS_SWIFT_NAME(stopRTSPPreview(completion:));

/**
 * @brief Observes a recording stream started by the device on the current connection.
 * @chinese 监听当前连接上由设备主动发起的普通录像流。
 *
 * @param handler
 * EN: Called on the main queue before the first sample. Call startVideoRecordingStream synchronously
 *     in this handler to receive this recording without issuing a start command. Pass nil to unregister.
 * CN: 在首个样本交付前于主队列调用。在回调内同步调用 startVideoRecordingStream 可接收本段录像，
 *     设备不会再次收到开录命令。传 nil 取消监听。
 */
- (void)setDeviceVideoRecordingStartHandler:(nullable dispatch_block_t)handler;

/**
 * @brief Requests ordinary video recording and supplies handlers for any media the provider delivers.
 * @chinese 请求设备开始普通录像，并提供接收录像样本及其结束事件的回调。
 *
 * @param completion
 * EN: Reports the start command result, or successful attachment to a device-started stream, once.
 * CN: 返回一次开录命令结果，或确认已接入设备主动发起的录像流。
 *
 * @param sampleHandler
 * EN: Receives complete samples on a serial queue when the underlying SDK delivers media.
 * CN: 底层 SDK 交付音视频数据时，在同一串行队列上逐个接收完整样本。
 *
 * @param finishHandler
 * EN: Reports the end of media delivery on the sample queue. Providers that deliver only command
 *     responses do not invoke the sample or finish handler.
 * CN: 在样本队列通知媒体交付结束。仅交付命令回执的底层 SDK 不触发样本和结束回调。
 */
- (void)startVideoRecordingStreamWithCompletion:(TSCompletionBlock)completion
                                  sampleHandler:(TSVideoRecordingSampleBlock)sampleHandler
                                  finishHandler:(TSVideoRecordingFinishBlock)finishHandler
    NS_SWIFT_NAME(startVideoRecordingStream(completion:sampleHandler:finishHandler:));

/**
 * @brief Requests that the device stop the current recording stream.
 * @chinese 请求设备停止当前录像流。
 *
 * @param completion
 * EN: Reports the stop command result once. When receiving media, continue until finishHandler.
 * CN: 返回一次停录命令的结果。如有媒体回传，停录后继续接收尾包，直到媒体交付结束。
 */
- (void)stopVideoRecordingStreamWithCompletion:(TSCompletionBlock)completion
    NS_SWIFT_NAME(stopVideoRecordingStream(completion:));

@required

/**
 * @brief Captures a photo in AI mode and optionally delivers the resulting images.
 * @chinese 使用设备的 AI 模式拍照，可选择接收本次拍照的图像。
 *
 * @param completion
 * EN: Called once on the main queue before resultHandler. YES means the device accepted the command.
 *     On command failure, receives NO and an error.
 * CN: 在主队列回调一次，先于 resultHandler。设备接受命令时返回 YES，命令失败时返回 NO 和错误。
 *
 * @param resultHandler
 * EN: Pass nil if only the command result is needed. Otherwise called once on the main queue.
 *     On success, receives the original JPEG, the enhanced JPEG, or both. On command failure, image
 *     transfer failure, timeout or disconnection, receives nil for both images and the corresponding error.
 * CN: 只关心命令结果时可传 nil。提供回调时，在主队列回调一次。成功时可收到原图、增强图或两者，
 *     格式均为 JPEG。命令失败、回图失败、超时或断连时，两份图像数据均为 nil，并返回相应错误。
 */
- (void)takeAIPhotoWithCompletion:(TSCompletionBlock)completion
                    resultHandler:(nullable TSCameraAIPhotoResultHandler)resultHandler;


@end

NS_ASSUME_NONNULL_END
