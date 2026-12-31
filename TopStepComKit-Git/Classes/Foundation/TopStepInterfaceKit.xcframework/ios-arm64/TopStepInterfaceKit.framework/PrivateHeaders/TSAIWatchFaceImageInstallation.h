#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSPeripheralDialInterface.h>

NS_ASSUME_NONNULL_BEGIN

@class TSAIWatchFaceStore;

/**
 * @brief Provide the canvas, file cleanup and installation operations for an AI watch face.
 * @chinese 提供 AI 表盘所需的画布尺寸、文件清理和安装能力。
 */
@protocol TSAIWatchFaceImageBuilding <TSPeripheralDialInterface>

/**
 * @brief Read the target canvas size.
 * @chinese 读取表盘目标画布尺寸。
 *
 * @return
 * EN: Canvas dimensions in pixels, or CGSizeZero when unavailable.
 * CN: 以像素为单位的画布尺寸，无法确定时返回 CGSizeZero。
 */
- (CGSize)ts_watchFaceCanvasSize;

/**
 * @brief Remove only the files created for this watch face.
 * @chinese 仅清理本次表盘制作生成的文件。
 *
 * @param artifact
 * EN: Watch face artifact whose files can be released.
 * CN: 待清理文件所属的表盘产物。
 */
- (void)ts_releaseWatchFaceArtifact:(TSDialArtifact *)artifact;
@optional
/**
 * @brief Install a watch face and report when the transfer actually starts.
 * @chinese 安装表盘并在实际开始传输时发出通知。
 *
 * @param artifact
 * EN: Built watch face to install.
 * CN: 待安装的表盘产物。
 *
 * @param options
 * EN: Target slot settings, or nil for automatic selection.
 * CN: 目标槽位设置，传 nil 自动选位。
 *
 * @param started
 * EN: Called when the transfer starts, after preflight checks.
 * CN: 预检通过且实际开始传输时调用。
 *
 * @param progress
 * EN: Receives the transfer status and progress percentage.
 * CN: 接收传输状态和进度百分比。
 *
 * @param completion
 * EN: Receives the final installation result and any error.
 * CN: 接收最终安装结果和错误信息。
 */
- (void)ts_installWatchFaceArtifact:(TSDialArtifact *)artifact options:(nullable TSDialInstallOptions *)options
    started:(dispatch_block_t)started progress:(TSDialInstallProgressBlock)progress
    completion:(TSDialInstallCompletionBlock)completion;
@end

/**
 * @brief Manage a single image installation independent of the watch preview.
 * @chinese 管理一次独立于手表预览的图片制表与安装任务。
 */
@interface TSAIWatchFaceImageInstallation : NSObject

/**
 * @brief Unique identifier for this installation session.
 * @chinese 本次独立安装的会话标识。
 */
@property (nonatomic, copy, readonly) NSString *sessionID;

/**
 * @brief Whether the artifact has been submitted for installation, even if the connection later drops.
 * @chinese 是否已将表盘产物提交安装，提交后发生断连时无法据此判断是否已写入。
 */
@property (atomic, assign, readonly) BOOL submitted;

/**
 * @brief Check the image, target slot and device capabilities before accepting a request.
 * @chinese 受理前检查静态图片、目标槽位和设备能力。
 *
 * @param image
 * EN: Static source image to build into a watch face.
 * CN: 用于制作表盘的静态源图。
 *
 * @param options
 * EN: Requested installation options, or nil for the default slot selection.
 * CN: 安装选项，传 nil 使用默认选位策略。
 *
 * @param dial
 * EN: Watch face interface of the connected device.
 * CN: 当前连接设备的表盘接口。
 *
 * @return
 * EN: An error describing the rejection, or nil if validation succeeds.
 * CN: 校验失败时返回拒绝原因，通过时返回 nil。
 */
+ (nullable NSError *)validateImage:(UIImage *)image options:(nullable TSDialInstallOptions *)options
    dial:(id<TSPeripheralDialInterface>)dial;

/**
 * @brief Initialize an installation for the current device and connection.
 * @chinese 为当前设备及连接创建独立安装任务。
 *
 * @param image
 * EN: Source image accepted for this installation.
 * CN: 本次安装已受理的源图。
 *
 * @param options
 * EN: Installation options to copy, or nil to use the default slot selection.
 * CN: 需要复制的安装选项，传 nil 使用默认选位策略。
 *
 * @param dial
 * EN: Watch face interface used throughout the task.
 * CN: 本次任务使用的表盘接口。
 *
 * @param store
 * EN: Snapshot store for the current device binding.
 * CN: 当前设备绑定对应的快照存储对象。
 *
 * @return
 * EN: A new installation bound to the original connection.
 * CN: 与初始连接绑定的新安装任务。
 */
- (instancetype)initWithImage:(UIImage *)image options:(nullable TSDialInstallOptions *)options
    dial:(id<TSPeripheralDialInterface>)dial store:(TSAIWatchFaceStore *)store;

/**
 * @brief Publish the initial preparation snapshot synchronously.
 * @chinese 同步发布本次安装的准备阶段快照。
 */
- (void)publishPreparation;

/**
 * @brief Build the watch face asynchronously and submit the result for installation.
 * @chinese 异步制作表盘并提交安装。
 */
- (void)start;
@end

NS_ASSUME_NONNULL_END
