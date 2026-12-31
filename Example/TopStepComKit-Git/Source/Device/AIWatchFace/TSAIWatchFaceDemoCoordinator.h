#import <Foundation/Foundation.h>

#import <TopStepComKit/TopStepComKit.h>

@class TSDeviceConnectionSnapshot;
@class UIImage;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Posted when the demo has a new watch face state to display.
 * @chinese 示例应用收到可展示的表盘新状态时发送的通知。
 */
FOUNDATION_EXPORT NSNotificationName const TSAIWatchFaceDemoDidChangeNotification;

/**
 * @brief Observes the bound watch and presents new previews even when the editor is closed.
 * @chinese 持续订阅当前绑定手表的表盘状态，编辑页关闭后仍可接收并展示新预览。
 */
@interface TSAIWatchFaceDemoCoordinator : NSObject

/**
 * @brief Dial interface available when the bound watch is ready and supports AI watch faces.
 * @chinese 绑定手表业务就绪且支持 AI 表盘时可用的表盘接口。
 */
@property (nonatomic, strong, readonly, nullable) id<TSPeripheralDialInterface> dial;

/**
 * @brief Latest AI watch face snapshot for the current binding.
 * @chinese 当前绑定设备的最新 AI 表盘快照。
 */
@property (nonatomic, strong, readonly, nullable) TSAIWatchFaceSnapshot *snapshot;

/**
 * @brief Generation counter incremented when a binding ends so pages can discard stale data.
 * @chinese 绑定结束时递增的版本号，页面据此丢弃旧数据。
 */
@property (nonatomic, assign, readonly) NSUInteger bindingGeneration;

/**
 * @brief Identifier of the preview hidden only on this phone.
 * @chinese 仅在本机隐藏的预览图标识。
 */
@property (nonatomic, copy, nullable) NSString *hiddenImageID;

/**
 * @brief Reason why AI watch face controls are unavailable for the current device.
 * @chinese 当前设备无法操作 AI 表盘的原因。
 */
@property (nonatomic, copy, readonly, nullable) NSString *unavailableMessage;

/**
 * @brief Update the AI watch face subscription using the host’s connection observer.
 * @chinese 根据宿主统一监听的连接状态更新 AI 表盘订阅。
 *
 * @param connection
 * EN: Current connection snapshot from the host.
 * CN: 宿主提供的当前连接快照。
 */
- (void)updateConnection:(TSDeviceConnectionSnapshot *)connection;

/**
 * @brief Find the bundled template used for both preview and installation without downloading it.
 * @chinese 查找预览与安装共用的随包模板，不发起下载。
 *
 * @param peripheral
 * EN: Connected watch whose project determines template compatibility.
 * CN: 当前连接的手表，用于匹配兼容模板。
 *
 * @return
 * EN: Path to a readable ZIP file, or nil to let the SDK select a template.
 * CN: 可读的 ZIP 文件路径，无匹配模板时返回 nil，由 SDK 自动选择。
 */
- (nullable NSString *)localTemplatePathForPeripheral:(TSPeripheral *)peripheral;

/**
 * @brief Save a time position for the current watch preview on the main thread.
 * @chinese 在主线程为当前手表预览保存时间位置，手机确认后才生效，手表直接安装仍使用顶部。
 *
 * @param position
 * EN: Time position to use if the app confirms the preview, either top, bottom, left or right.
 * CN: 手机确认时使用的时间位置，可选上、下、左、右。
 *
 * @param snapshot
 * EN: Preview displayed when the user began selecting a position.
 * CN: 用户开始选择位置时看到的预览快照。
 *
 * @return
 * EN: YES if the preview still allows app confirmation and the position was saved without submitting an installation.
 * CN: 当前预览仍允许手机确认且已保存位置时返回 YES，选择位置本身不会提交安装。
 */
- (BOOL)selectWatchPosition:(TSDialTimePosition)position forSnapshot:(TSAIWatchFaceSnapshot *)snapshot;

/**
 * @brief Restore the selected time position on the main thread, including after the preview is closed and reopened.
 * @chinese 在主线程恢复手表预览的时间位置，关闭手机预览后仍保留选择。
 *
 * @param snapshot
 * EN: Snapshot of the watch image to display.
 * CN: 待展示的手表图片快照。
 *
 * @return
 * EN: The saved position, or the top position if the watch confirmed, selection is unavailable, the image differs or no selection was made.
 * CN: 已保存的位置，手表已确认、不可选择、图片不匹配或未选择时返回顶部。
 */
- (TSDialTimePosition)watchPositionForSnapshot:(TSAIWatchFaceSnapshot *)snapshot;

/**
 * @brief Submit a phone image for installation on the main thread. Closing the editor leaves the task running.
 * @chinese 在主线程提交手机创作的纯背景图以独立安装，关闭编辑页不影响任务。
 *
 * @param image
 * EN: Background image without the time overlay.
 * CN: 未叠加预览时间的背景图。
 *
 * @param position
 * EN: Time position for this installation only. The default is the top of the dial.
 * CN: 本次安装使用的时间位置，默认为顶部。
 *
 * @param completion
 * EN: Main-thread callback with the accepted session ID or a rejection error. Snapshots report the installation result.
 * CN: 在主线程返回受理后的会话标识或拒绝原因，安装结果通过快照交付。
 */
- (void)installLocalImage:(UIImage *)image
                 position:(TSDialTimePosition)position
               completion:(void (^)(NSString * _Nullable sessionID, NSError * _Nullable error))completion;

/**
 * @brief Refresh the current snapshot without replaying old alerts.
 * @chinese 刷新当前快照，不重放历史提示。
 */
- (void)refresh;

/**
 * @brief End the subscription and discard data from the previous binding.
 * @chinese 结束订阅并清除旧绑定的数据。
 */
- (void)endBinding;

@end

NS_ASSUME_NONNULL_END
