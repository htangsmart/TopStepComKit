#import <TopStepInterfaceKit/TSDeviceAIBridgeBase.h>
#import <FitCloudKit/FitCloudKit.h>

/** @brief Check optional recording and translation settings against the device scene and input.
 * @chinese 按设备场景与音源校验录音及翻译选项。
 * @param coordination Device scene and route / 设备场景和路由。
 * @return YES for matching or absent options / 选项与场景一致或未指定时为 YES。
 */
FOUNDATION_EXPORT BOOL TSFitAISceneOptionsMatch(TSAIDeviceCoordination *coordination);

/** @brief Send one native scene transition. @chinese 向 FitCloud 提交对应场景的一次启停应答。
 * @param action Native action / 原生动作。 @param scene Device scene / 设备场景。
 * @param rejection Rejection reason / 拒绝原因。 @param completion Actual response / 设备应答。 */
FOUNDATION_EXPORT void TSFitWriteAIScene(TSDeviceAIBridgeAction action, TSAIDeviceAIScene scene,
    TSDeviceAIRejectionReason rejection, TSDeviceAICompletionBlock completion);
/** @brief Wrap native write receipts. @chinese 转换原始命令回执及底层错误。
 * @param completion Public completion / 公开回调。 @return Native completion / 厂商回调。 */
FOUNDATION_EXPORT FitCloudCompletionHandler TSFitAIWriteReceipt(TSDeviceAICompletionBlock completion);
/** @brief Build a public device error. @chinese 构造公共设备错误。
 * @param code Error code / 错误码。 @param message Description / 描述。 @return Error / 错误。 */
FOUNDATION_EXPORT NSError *TSFitAIError(TSDeviceAIErrorCode code, NSString *message);
