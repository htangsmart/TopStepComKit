#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSDeviceAIDefines.h>
@class UIImage, TSNpkAISpeechRequest, TSNpkAISpeechSession, TSMetaPeripheralShape, TSFileTransferBatteryConfig;
NS_ASSUME_NONNULL_BEGIN

/** @brief Device file transactions for one original watch-face capture.
 * @chinese 一次设备表盘请求的预览及安装事务。 */
@interface TSNpkDeviceWatchFaceTransfer : NSObject
/** @brief Bind native owners and the callback queue. @chinese 冻结本次传输的原始请求与回调队列。
 * @param session Original speech transport. / 原语音传输。
 * @param request Original capture. / 原设备请求。
 * @param queue Serial owner queue. / 归属串行队列。
 * @param batteryConfig Per-host battery policy. / 宿主电量策略。
 * @return Bound transaction controller. / 绑定到本次请求的文件控制器。 */
- (instancetype)initWithSession:(TSNpkAISpeechSession *)session request:(TSNpkAISpeechRequest *)request
                          queue:(dispatch_queue_t)queue batteryConfig:(nullable TSFileTransferBatteryConfig *)batteryConfig;
/** @brief Upload the device-shaped preview and reclaim the voice transport. @chinese 上传固件形状的预览并回收实时传输。
 * @param image Full size dial source. / 表盘源图。
 * @param shape Preview dimensions and clipping from firmware. / 固件预览尺寸与裁剪形状。
 * @param completion Physical write and channel restoration result. / 实际写入与通道恢复结果。 */
- (void)uploadImage:(UIImage *)image previewShape:(TSMetaPeripheralShape *)shape completion:(TSDeviceAICompletionBlock)completion;
/** @brief Build and install the previously previewed dial. @chinese 构建并安装已预览的表盘。
 * @param completion Installation and channel restoration result. / 安装及通道恢复结果。 */
- (void)installWithCompletion:(TSDeviceAICompletionBlock)completion;
/** @brief Cancel this original transaction and wait for pending file ownership. @chinese 取消本次传输并等待原文件所有权清理。
 * @param completion Cleanup result. / 清理结果。 */
- (void)cancelWithCompletion:(TSDeviceAICompletionBlock)completion;
@end
NS_ASSUME_NONNULL_END
