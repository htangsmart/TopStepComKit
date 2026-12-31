//
//  TSPeripheralDialInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/2/18.
//
//  文件说明:
//  外设表盘管理接口，提供表盘能力、查询、选择、构建、安装、卸载、
//  存储、预览与变化监听能力

/**
 * @brief Peripheral watch face management interface
 * @chinese 外设表盘管理接口
 *
 * @discussion
 * [EN]: Defines the public watch face lifecycle for peripheral devices: capability,
 *       query, selection, build, install, uninstall, storage, preview and change events.
 *
 * [CN]: 定义外设表盘生命周期公共能力，包括能力、查询、选择、构建、安装、卸载、
 *       存储、预览与变化事件。
 *
 * @note
 * [EN]: Model roles: TSDialModel describes device watch faces, TSDialDraft describes
 *       custom build inputs, and TSDialArtifact is the only install input.
 * [CN]: 模型职责：TSDialModel 表示设备表盘，TSDialDraft 表示自定义构建输入，
 *       TSDialArtifact 是安装唯一入参。
 */

#import "TSKitBaseInterface.h"
#import "TSDialModel.h"
#import "TSDialDefines.h"
#import "TSDialCapability.h"
#import "TSStorageSpace.h"
#import "TSDialSlotModel.h"
#import "TSDialInstallOptions.h"
#import "TSDialArtifact.h"
#import "TSComposePreviewInput.h"
#import "TSDialDraft.h"
#import "TSDialTemplateResource.h"
#import "TSCustomDialStyleConstraint.h"

#define TS_DIAL_LOCAL_TEMPLATE_LAYOUT 1

NS_ASSUME_NONNULL_BEGIN

@class TSPeripheral;

/**
 * @brief Watch face operation completion callback
 * @chinese 表盘操作完成回调
 *
 * @param result
 * EN: Operation result.
 * CN: 操作结果。
 *
 * @param error
 * EN: Error information if failed, nil if successful.
 * CN: 操作失败时的错误信息，成功时为 nil。
 */
typedef void (^TSDialInstallCompletionBlock)(TSDialInstallResult result, NSError *_Nullable error);

/**
 * @brief Watch face install progress callback
 * @chinese 表盘安装进度回调
 *
 * @param result
 * EN: Current install state.
 * CN: 当前安装状态。
 *
 * @param progress
 * EN: Current progress from 0 to 100.
 * CN: 当前进度，范围 0 到 100。
 */
typedef void (^TSDialInstallProgressBlock)(TSDialInstallResult result, NSInteger progress);

/**
 * @brief Watch face list callback
 * @chinese 表盘列表回调
 *
 * @param dials
 * EN: Watch face models, or nil if retrieval fails.
 * CN: 表盘模型列表；获取失败时为 nil。
 *
 * @param error
 * EN: Error information if failed, nil if successful.
 * CN: 获取失败时的错误信息，成功时为 nil。
 */
typedef void (^TSDialListBlock)(NSArray<TSDialModel *> *_Nullable dials, NSError *_Nullable error);

/**
 * @brief Watch face widget list callback
 * @chinese 表盘挂件列表回调
 *
 * @param widgets
 * EN: Widget information dictionary, or nil if unsupported or failed.
 * CN: 挂件信息字典；不支持或获取失败时为 nil。
 *
 * @param error
 * EN: Error information if failed, nil if successful.
 * CN: 获取失败时的错误信息，成功时为 nil。
 */
typedef void (^TSDialWidgetsBlock)(NSDictionary *_Nullable widgets, NSError *_Nullable error);

/**
 * @brief Custom watch face style constraint callback
 * @chinese 自定义表盘样式约束回调
 *
 * @param constraint
 * EN: Provider-neutral style constraint, or nil when retrieval fails.
 * CN: Provider 无关的样式约束；获取失败时为 nil。
 *
 * @param error
 * EN: Error information if retrieval fails, nil on success.
 * CN: 获取失败时的错误信息，成功时为 nil。
 */
typedef void (^TSCustomDialStyleConstraintBlock)(TSCustomDialStyleConstraint *_Nullable constraint,
                                                 NSError *_Nullable error);

/**
 * @brief Peripheral watch face management interface
 * @chinese 外设表盘管理接口
 *
 * @discussion
 * EN: Exposes watch face capability, query, selection, build, install, uninstall,
 *     storage, preview, widget and event APIs.
 * CN: 提供表盘能力、查询、选择、构建、安装、卸载、存储、预览、挂件与事件接口。
 */
@protocol TSPeripheralDialInterface <TSKitBaseInterface>

#pragma mark - Capability

/**
 * @brief Fetch static watch face capability snapshot
 * @chinese 获取表盘静态能力快照
 *
 * @return
 * EN: Capability flags and numeric limits from cached device info, or nil when unavailable.
 * CN: 基于本地缓存设备信息生成的能力与限制；不可用时返回 nil。
 */
- (nullable TSDialCapability *)dialCapability;

#pragma mark - Custom Dial Style

/**
 * @brief Check whether custom watch face style constraints are supported
 * @chinese 检查是否支持自定义表盘样式约束
 *
 * @return
 * EN: YES when the current device and Provider support custom watch face style constraints.
 * CN: 当前设备和 Provider 支持自定义表盘样式约束时返回 YES。
 */
- (BOOL)isSupportCustomDialStyleConstraint;

/**
 * @brief Fetch custom watch face style constraints
 * @chinese 获取自定义表盘样式约束
 *
 * @param completion
 * EN: Called exactly once on the main thread with the constraint or error.
 * CN: 在主线程恰好回调一次，返回样式约束或错误信息。
 */
- (void)fetchCustomDialStyleConstraint:(TSCustomDialStyleConstraintBlock)completion;

/**
 * @brief Fetch custom watch face style constraints with a custom URL
 * @chinese 使用自定义 URL 获取自定义表盘样式约束
 *
 * @param urlString
 * EN: HTTPS endpoint. Pass nil or an empty string to use the provider default endpoint.
 * CN: HTTPS 服务地址；传入 nil 或空字符串时使用 Provider 默认地址。
 *
 * @param completion
 * EN: Called exactly once on the main thread with the constraint or error.
 * CN: 在主线程恰好回调一次，返回样式约束或错误信息。
 */
- (void)fetchCustomDialStyleConstraintWithURLString:(nullable NSString *)urlString
                                         completion:(TSCustomDialStyleConstraintBlock)completion;

@optional
/**
 * @brief Resolve the editable time layout of a local template without a network request.
 * @chinese 离线解析本地模板的时间布局。
 *
 * @discussion
 * [EN]: Check respondsToSelector: before calling. Use the returned frames for the editor and
 *       any supplied preview. Keep the original constraints for automatic template selection.
 *       Templates without independent position data retain their existing layout.
 * [CN]: 调用前用 respondsToSelector: 查询支持情况。编辑器和自备预览图使用返回的位置区域，
 *       恢复自动匹配时使用原始约束。没有独立位置数据的模板沿用原有布局。
 *
 * @param constraint
 * EN: Original device constraints including preview image URLs.
 * CN: 含预览图地址的原始设备约束。
 *
 * @param templateFilePath
 * EN: Readable local template path.
 * CN: 可读取的本地模板路径。
 *
 * @param draftType
 * EN: Draft type to build.
 * CN: 将要制作的草稿类型。
 *
 * @param completion
 * EN: Called once on the main thread with constraints or an error.
 * CN: 主线程回调一次，返回约束或错误。
 */
- (void)resolveCustomDialStyleConstraint:(TSCustomDialStyleConstraint *)constraint
                       templateFilePath:(NSString *)templateFilePath
                              draftType:(TSDialDraftType)draftType
                             completion:(TSCustomDialStyleConstraintBlock)completion;

#pragma mark - AI Watch Face

/**
 * @brief Register a local template provider for device-initiated AI watch faces only.
 * @chinese 仅为设备发起的 AI 表盘注册本地模板回调。
 *
 * @discussion
 * [EN] Check respondsToSelector: before registering. Register again after switching SDK
 * platforms. After selecting template metadata, the SDK calls the provider on a background
 * queue immediately before the template file download. Return a ready local file without
 * waiting for a download. Style images and preview processing follow the usual flow.
 * Ordinary custom watch face builds never call this block.
 * [CN] 调用前请用 respondsToSelector: 检查支持情况，切换 SDK 平台后需重新注册。
 * SDK 按原流程获取模板信息后，仅在即将下载模板文件时于后台队列调用回调。
 * 请直接返回已就绪的本地模板。样式图获取和预览处理保持原有流程。
 * 模板查询失败、无需下载模板或制作普通自定义表盘时，均不会调用该回调。
 *
 * @param provider
 * EN: Receives the connected device. Return a compatible template or nil to use the
 * selected download. A new block replaces the previous one. Pass nil to unregister.
 * CN: 接收当前连接设备，返回模板资源或 nil。重复注册会替换旧回调，传 nil 可注销。
 * 未注册、返回 nil 或文件不可用时，SDK 继续下载已选中的模板。
 */
- (void)registerAIWatchFaceTemplateProvider:
    (TSDialTemplateResource * _Nullable (^ _Nullable)(TSPeripheral *peripheral))provider;

@required
#pragma mark - Query

/**
 * @brief Fetch all watch faces on device
 * @chinese 获取设备上的全部表盘
 *
 * @param completion
 * EN: Returns built-in, custom and cloud watch faces, or error.
 * CN: 返回内置、自定义、云端表盘列表或错误信息。
 */
- (void)fetchAllDials:(TSDialListBlock)completion;

/**
 * @brief Fetch current watch face
 * @chinese 获取当前表盘
 *
 * @param completion
 * EN: Returns the selected watch face, or error.
 * CN: 返回当前选中的表盘或错误信息。
 */
- (void)fetchCurrentDial:(void (^)(TSDialModel *_Nullable dial,
                                   NSError *_Nullable error))completion;

/**
 * @brief Fetch watch face storage snapshot
 * @chinese 获取表盘存储空间快照
 *
 * @param completion
 * EN: Returns free and total bytes for watch face storage, or error.
 * CN: 返回表盘存储剩余空间与总空间（字节）或错误信息。
 *
 * @discussion
 * EN: available and total describe watch face storage only.
 *     total is 0 when unknown or not reported by the device.
 * CN: available 和 total 仅表示表盘存储空间。
 *     total 为 0 表示未知或设备未上报。
 */
- (void)fetchDialStorage:(void (^)(TSStorageSpace *_Nullable storage,
                                   NSError *_Nullable error))completion;

/**
 * @brief Whether the device exposes watch face slots
 * @chinese 设备是否支持表盘槽位查询
 *
 * @discussion
 * EN: When NO, fetchDialSlots: reports TSERROR_NOTSUPPORT(kTSErrorDomainDialName).
 * CN: 返回 NO 时，fetchDialSlots: 回调 TSERROR_NOTSUPPORT(kTSErrorDomainDialName)。
 */
- (BOOL)isSupportDialSlots;

/**
 * @brief Fetch watch face slots
 * @chinese 获取表盘槽位明细
 *
 * @param completion
 * EN: Slots ordered by slotIndex ascending, or error. Main thread, exactly once.
 * CN: 按 slotIndex 升序的槽位数组或错误。主线程回调，恰好一次。
 *
 * @discussion
 * EN: See TSDialSlotModel for per-provider semantics of `empty` and `installable`.
 * CN: empty / installable 的各平台语义见 TSDialSlotModel。
 */
- (void)fetchDialSlots:(void (^)(NSArray<TSDialSlotModel *> *_Nullable slots,
                                 NSError *_Nullable error))completion;

/**
 * @brief Whether a watch face can be installed into a specified slot
 * @chinese 设备是否支持把表盘安装到指定表盘位
 *
 * @discussion
 * EN: A device may support listing slots without allowing the caller to select the installation target.
 *     When NO, installDial:options:progressBlock:completion: with a target slot fails with
 *     TSERROR_NOTSUPPORT(kTSErrorDomainDialName).
 * CN: 部分设备允许查询槽位，但不支持指定安装位置。
 *     为 NO 时，指定了目标位的 installDial:options:progressBlock:completion: 返回
 *     TSERROR_NOTSUPPORT(kTSErrorDomainDialName)。
 */
- (BOOL)isSupportInstallToSlot;

#pragma mark - Selection

/**
 * @brief Select current watch face
 * @chinese 选择当前表盘
 *
 * @param dialId
 * EN: Watch face identifier already installed on the device.
 * CN: 设备上已安装的表盘标识符。
 *
 * @param completion
 * EN: Required callback reporting whether the select command succeeds.
 * CN: 必传回调，返回选择指令是否成功。
 */
- (void)selectDial:(NSString *)dialId completion:(TSCompletionBlock)completion;

#pragma mark - Build

/**
 * @brief Build a custom watch face package from a draft
 * @chinese 根据草稿构建自定义表盘包
 *
 * @param draft
 * EN: Ready-made custom watch face materials. The app completes editing and follows
 *     the Provider's advertised input requirements.
 * CN: 自定义表盘成品素材；App 完成编辑，并遵循 Provider 宣告的输入要求。
 *
 * @param completion
 * EN: Returns an installable artifact, or error.
 * CN: 返回可安装产物或错误信息。
 *
 * @discussion
 * EN: The returned TSDialArtifact is passed to installDial:progressBlock:completion:.
 *     When draft.templateFilePath is nil, the Provider resolves a compatible template.
 *     Image and preview dimensions follow the captured device screen information.
 *     When dialCapability returns video requirements for draft.quality, prepare the
 *     complete video to that snapshot, including its input pixels, duration and
 *     audio restrictions. Build validates those requirements without editing the
 *     video; Providers without that snapshot retain their documented media behavior.
 * CN: 返回的 TSDialArtifact 用于 installDial:progressBlock:completion:。
 *     draft.templateFilePath 为空时，由 Provider 解析兼容模板。
 *     图片与预览尺寸遵循捕获的设备屏幕信息。dialCapability 对 draft.quality 返回
 *     视频要求时，App 应按快照的输入像素、时长及音轨约束准备完整视频；
 *     造包校验该合同，不再编辑视频。未提供该快照的 Provider 保留其既有媒体行为。
 */
- (void)buildDialWithDraft:(TSDialDraft *)draft
                completion:(void (^)(TSDialArtifact *_Nullable artifact, NSError *_Nullable error))completion;

/**
 * @brief Compose watch face preview image
 * @chinese 合成表盘预览图
 *
 * @param input
 * EN: Preview composition input, including background, time image, layout and size limit.
 * CN: 预览合成入参，包含背景、时间图、布局与大小限制。
 *
 * @param completion
 * EN: Returns preview image, or error.
 * CN: 返回预览图或错误信息。
 */
- (void)composeDialPreview:(TSComposePreviewInput *)input
                completion:(void (^)(UIImage *_Nullable previewImage, NSError *_Nullable error))completion;

#pragma mark - Install

/**
 * @brief Install a watch face artifact
 * @chinese 安装表盘产物
 *
 * @param artifact
 * EN: Installable custom or cloud artifact.
 * CN: 自定义或云端可安装产物。
 *
 * @param progressBlock
 * EN: Optional install progress, result plus 0-100 progress.
 * CN: 可选安装进度，包含 result 与 0-100 进度。
 *
 * @param completion
 * EN: Required callback reporting final install result and error.
 * CN: 必传回调，返回最终安装结果与错误信息。
 *
 * @discussion
 * EN: The artifact keeps the custom draft type used during build.
 * CN: artifact 会保留造包时使用的自定义草稿类型。
 */
- (void)installDial:(TSDialArtifact *)artifact
      progressBlock:(nullable TSDialInstallProgressBlock)progressBlock
         completion:(TSDialInstallCompletionBlock)completion;

/**
 * @brief Install a watch face artifact with install options
 * @chinese 按安装选项安装表盘产物
 *
 * @param artifact
 * EN: Installable custom or cloud artifact.
 * CN: 自定义或云端可安装产物。
 *
 * @param options
 * EN: Install options. nil, or a targetSlotIndex of TSDialSlotIndexAutomatic, behaves exactly
 *     like installDial:progressBlock:completion:.
 * CN: 安装选项。传 nil 或 targetSlotIndex 为 TSDialSlotIndexAutomatic 时，
 *     行为与 installDial:progressBlock:completion: 完全一致。
 *
 * @param progressBlock
 * EN: Optional install progress, result plus 0-100 progress.
 * CN: 可选安装进度，包含 result 与 0-100 进度。
 *
 * @param completion
 * EN: Required callback reporting final install result and error.
 * CN: 必传回调，返回最终安装结果与错误信息。
 *
 * @discussion
 * EN: With a target slot the SDK installs into that slot or fails; it never falls back to
 *     automatic selection. Errors (kTSErrorDomainDialName):
 *     - TSERROR_NOTSUPPORT when isSupportInstallToSlot is NO;
 *     - TSDialErrorInvalidTargetSlot when the slot does not exist, is built-in, is not
 *       pushable, or does not accept this watch face type;
 *     - eTSErrorNoSpace when the package does not fit the slot.
 * CN: 指定目标位后，SDK 只会安装到该位或返回失败，不会退回自动选位。错误（kTSErrorDomainDialName）：
 *     - isSupportInstallToSlot 为 NO：TSERROR_NOTSUPPORT；
 *     - 表盘位不存在、是内置位、不可推送或不接受该表盘类型：TSDialErrorInvalidTargetSlot；
 *     - 表盘包超出该位容量：eTSErrorNoSpace。
 */
- (void)installDial:(TSDialArtifact *)artifact
            options:(nullable TSDialInstallOptions *)options
      progressBlock:(nullable TSDialInstallProgressBlock)progressBlock
         completion:(TSDialInstallCompletionBlock)completion;

/**
 * @brief Cancel current watch face install task
 * @chinese 取消当前表盘安装任务
 *
 * @param completion
 * EN: Reports whether the cancel command succeeds.
 * CN: 返回取消指令是否成功。
 *
 * @discussion
 * EN: On devices that support cancellation during preparation, an accepted cancellation ends the task and delivers
 *     its result through this callback. If installation is already committed, cancellation may be rejected and installation continues.
 *     A cancellation error leaves the device's transfer state unconfirmed.
 * CN: 支持在准备阶段取消时，取消成功会结束任务，并通过本回调返回结果。安装已提交时可能拒绝取消，原任务继续。
 *     取消返回错误时，设备上的传输状态仍待确认。
 */
- (void)cancelDialInstall:(TSCompletionBlock)completion;

/**
 * @brief Uninstall watch face
 * @chinese 卸载表盘
 *
 * @param dialId
 * EN: Watch face identifier to uninstall.
 * CN: 要卸载的表盘标识符。
 *
 * @param completion
 * EN: Required callback reporting whether the uninstall command succeeds.
 * CN: 必传回调，返回卸载指令是否成功。
 *
 * @discussion
 * EN: Built-in watch faces cannot be uninstalled.
 * CN: 内置表盘不能卸载。
 */
- (void)uninstallDial:(NSString *)dialId completion:(TSCompletionBlock)completion;

#pragma mark - Event

/**
 * @brief Register watch face list change handler
 * @chinese 注册表盘列表变化回调
 *
 * @param handler
 * EN: Handler called after the watch face list changes. Returns all current watch faces, or error.
 * CN: 表盘列表变化后的回调，返回当前全部表盘或错误信息。
 *
 * @discussion
 * EN: Only one handler is retained; a later registration replaces the previous one.
 *     The device does not report whether the change was caused by install, uninstall or select.
 * CN: 仅保留一个回调；后注册的回调会覆盖之前的回调。
 *     设备不会上报该变化由安装、卸载或选择触发。
 */
- (void)registerDialListDidChangeHandler:(void (^)(NSArray<TSDialModel *> *_Nullable allDials,
                                                   NSError *_Nullable error))handler;

#pragma mark - Widget

/**
 * @brief Fetch supported watch face widgets
 * @chinese 获取支持的表盘挂件
 *
 * @param completion
 * EN: Returns widget information for supported devices, or error.
 * CN: 返回支持设备的挂件信息或错误信息。
 *
 * @discussion
 * EN: Unsupported devices may return nil with an error.
 * CN: 设备不支持时可返回 nil 及对应错误。
 */
- (void)fetchSupportedDialWidgets:(TSDialWidgetsBlock)completion;

@end

NS_ASSUME_NONNULL_END
