#import "TSBudsAIConnectionBridge.h"
#import <TopStepInterfaceKit/TSDeviceAICommand.h>
#import <TopStepInterfaceKit/TSVideoRecordInterface.h>
#import <TopStepInterfaceKit/TSDeviceAudioRecordInterface.h>
#import <TopStepInterfaceKit/TSWorkStateInterface.h>
#import <TopStepInterfaceKit/TSStorageInterface.h>
#import <TopStepInterfaceKit/TSBatteryInterface.h>

NS_ASSUME_NONNULL_BEGIN
/** @brief Original command receipt channel. @chinese 原桥独立命令回执通路。 */
@interface TSBudsAIConnectionBridge (TSBudsAICommands) <TSDeviceAICommandExecuting>
/** @brief Use the same capture receiver as the device integration. @chinese 与设备入口复用原拍照接收者。
 * @param camera Original camera / 原相机。
 */
- (void)bindCommandCamera:(nullable id<TSVideoRecordInterface>)camera;
/** @brief Bind the original device services for ordinary recording.
 * @chinese 绑定原连接的普通录制服务，录像与拍照共用相机。
 * @param audio Audio recorder / 录音接口
 * @param workState Device state source / 设备状态源
 * @param storage Device storage / 设备存储
 * @param battery Battery components / 电池部件
 */
- (void)bindRecordingAudio:(nullable id<TSDeviceAudioRecordInterface>)audio
                 workState:(nullable id<TSWorkStateInterface>)workState
                   storage:(nullable id<TSStorageInterface>)storage
                   battery:(nullable id<TSBatteryInterface>)battery;
/** @brief Withdraw command ownership. @chinese 只撤回当前操作的命令资格。
 * @param operation Original operation / 原操作。
 * @param completion Drain receipt / 排空结果。
 */
- (void)drainCommandOperation:(id<TSDeviceAIOperationToken>)operation completion:(TSDeviceAICompletionBlock)completion;
@end
NS_ASSUME_NONNULL_END
