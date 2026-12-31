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
#import "TSAIWatchFaceObservation.h"
#import "TSAIWatchFaceSnapshot.h"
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
 * [EN]: Exposes watch face capability, query, selection, build, install, uninstall,
 *     storage, preview, widget and event APIs.
 * [CN]: 提供表盘能力、查询、选择、构建、安装、卸载、存储、预览、挂件与事件接口。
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
 * EN: Called once on the main thread with the resolved constraints or an error.
 * CN: 在主线程回调一次，返回解析后的约束或错误。
 */
- (void)resolveCustomDialStyleConstraint:(TSCustomDialStyleConstraint *)constraint
                       templateFilePath:(NSString *)templateFilePath
                              draftType:(TSDialDraftType)draftType
                             completion:(TSCustomDialStyleConstraintBlock)completion;

#pragma mark - AI Watch Face

/**
 * @brief Register a local template provider for AI watch faces.
 * @chinese 为 AI 表盘注册本地模板回调。
 *
 * @discussion
 * [EN]: Check respondsToSelector: before registering. Register again after switching SDK platforms.
 *       Both watch requests and installAIWatchFaceWithImage:options:completion: may use the provider.
 *       After selecting template metadata, the SDK calls the provider on a background queue only
 *       if a template download is needed. Return a ready file immediately. Style images and previews
 *       follow the usual flow. Ordinary custom watch faces never use this provider.
 *       A new registration replaces the old one. If no provider is registered or the provider returns nil
 *       or an unusable file, the SDK downloads the selected template.
 * [CN]: 注册前用 respondsToSelector: 检查支持情况，切换 SDK 平台后需重新注册。
 *       手表发起的请求和手机调用 installAIWatchFaceWithImage:options:completion: 均可能使用此回调。
 *       SDK 仅在成功获取模板信息且即将下载模板时，在后台队列调用回调。请直接返回已就绪的文件。
 *       样式图和预览图仍按原流程处理，普通自定义表盘不会调用此回调。
 *       重复注册会替换原回调。未注册、回调返回 nil 或文件不可用时，SDK 会下载已选中的模板。
 *
 * @param provider
 * EN: Returns a compatible local template for the connected device. Pass nil to unregister.
 * CN: 根据当前连接的设备返回兼容的本地模板。传 nil 可注销回调。
 */
- (void)registerAIWatchFaceTemplateProvider:
    (TSDialTemplateResource * _Nullable (^ _Nullable)(TSPeripheral *peripheral))provider;

/**
 * @brief Subscribe to the current AI watch face snapshot and subsequent updates.
 * @chinese 订阅当前 AI 表盘快照及后续变化。
 *
 * @discussion
 * [EN]: Registration returns immediately without invoking either callback inline. Once the device
 *       identity is ready, the first snapshot includes any available preview awaiting confirmation.
 *       New previews arrive as updates. Reconnecting the same binding delivers a fresh snapshot.
 *       Redraw from it without replaying past previews, countdowns or alerts. Use the existing BLE
 *       observer for connection state and invalidate the subscription when the user signs out.
 *       Capture the page weakly to avoid a retain cycle. Ignore previewImage for state-only updates.
 *       Invalidation can precede the first snapshot. Clear the old page and references, then subscribe
 *       again for the new binding. Temporary disconnection, explicit cancellation and token release do not
 *       trigger invalidation callbacks.
 * [CN]: 注册后立即返回，回调均异步执行。设备身份就绪后才交付首份快照，若有待确认的可用预览，
 *       首份快照会携带该图片，后续新图就绪时自动更新。同一绑定重连就绪后再次交付恢复快照。
 *       页面应据此重绘，避免重放历史图片、倒计时或提示。连接状态沿用现有 BLE 监听，
 *       用户退出登录时由 App 主动注销订阅。
 *       请弱引用页面以免循环引用。只关注状态时可忽略 previewImage。失效通知可能早于首份快照。
 *       收到失效通知后，请清理旧页面和引用，为新绑定重新订阅。临时断连、主动注销或释放凭据均不会触发失效回调。
 *
 * @param handler
 * EN: Receives nonnull snapshots in order on the main thread.
 * CN: 在主线程按序接收非空快照。
 *
 * @param invalidated
 * EN: Called once on the main thread only when the SDK invalidates the subscription.
 * CN: 仅当 SDK 主动作废订阅时在主线程回调一次。
 *
 * @return
 * EN: An independent token that the caller must retain. Observing consumes no device transfer resources.
 * CN: 需由调用方强引用的独立订阅凭据。订阅不占用设备传输资源。
 */
- (id<TSAIWatchFaceObservation>)observeAIWatchFace:(void (^)(TSAIWatchFaceSnapshot *snapshot))handler
    invalidated:(void (^)(TSAIWatchFaceInvalidationReason reason))invalidated;

/**
 * @brief Read the latest AI watch face snapshot synchronously.
 * @chinese 同步读取当前绑定下最新的 AI 表盘快照。
 *
 * @discussion
 * [EN]: Reading uses the same image and deadline as observation without extending the confirmation
 *       window, communicating with the watch, registering an observer or triggering callbacks.
 *       A subscribed page can use the delivered snapshot directly.
 * [CN]: 读取与订阅使用相同的图片和截止时间，不延长确认窗口，也不触发蓝牙通信、注册或额外回调。
 *       已订阅的页面可直接使用收到的快照。
 *
 * @return
 * EN: An active, idle or image-free terminal snapshot, or nil if the device is not ready or the binding is invalid.
 * CN: 当前任务快照、空闲快照或无图的终态摘要。设备未就绪或绑定已失效时返回 nil。
 */
- (nullable TSAIWatchFaceSnapshot *)currentAIWatchFaceSnapshot;

/**
 * @brief Confirm the exact AI watch face preview displayed in the app.
 * @chinese 确认 App 当前展示的 AI 表盘预览图。
 *
 * @discussion
 * [EN]: Submit the displayed version when the user taps Next. Once accepted, the SDK builds and
 *       installs the watch face without further confirmation on the watch. If the watch has already
 *       confirmed, update the page without submitting another command.
 *       Unsubscribing does not cancel the command callback. On acceptance, active observers receive
 *       PreparingDial with source App before the callback. An expired confirmation may produce Timeout or,
 *       after timeout handling, StaleImage. Check snapshots for installation and timeout outcomes. A
 *       command error alone should not trigger a retry or be taken as a session failure.
 * [CN]: 用户点击下一步时提交页面展示的版本。受理后 SDK 沿用已有制表和安装流程，无需手表再次确认。
 *       若手表已确认，App 只需更新页面，无需重复提交。
 *       注销订阅不影响已提交命令的回调。受理时先向有效观察者交付来源为 App 的 PreparingDial 快照，再回调。
 *       以处理命令时的状态为准。确认窗口已过期时可能返回 Timeout，超时处理完成后则返回 StaleImage。
 *       安装结果和超时失败由快照报告，请勿根据命令错误重试或自行判定会话失败。
 *
 * @param imageID
 * EN: Nonempty version identifier bound to the button. Never substitute a newly fetched identifier.
 * CN: 按钮绑定的非空图片版本标识。请勿临时读取新标识替换旧页面的参数。
 *
 * @param completion
 * EN: Called asynchronously once on the main thread with YES and nil on acceptance, or NO and an error on rejection.
 * CN: 在主线程异步回调一次，受理时返回 YES 和 nil，拒绝时返回 NO 和错误。
 */
- (void)confirmAIWatchFaceWithImageID:(NSString *)imageID
    completion:(void (^)(BOOL accepted, NSError * _Nullable error))completion;

/**
 * @brief Build and install a watch face from an image selected in the app.
 * @chinese 使用 App 自选图片独立制作并安装表盘。
 *
 * @discussion
 * [EN]: Use an existing image or one generated from text or speech in the app. The watch does not
 *       prompt for confirmation. For a shared watch preview, use confirmAIWatchFaceWithImageID:completion:
 *       instead of starting a separate installation that would replace the active task.
 *       On acceptance, the callback delivers the new sessionID before observers receive PreparingDial with
 *       source App. Rejection creates no session. Observe the same snapshot stream for the final result.
 *       An unavailable target slot causes rejection or a slot selection failure.
 * [CN]: 支持已有图片及手机端通过文字或语音生成的图片，无需手表二次确认。对于手表共享的预览图，
 *       请调用 confirmAIWatchFaceWithImageID:completion:，禁止用独立安装替换当前任务。
 *       受理时先回调新的 sessionID，再交付来源为 App 的 PreparingDial 快照。拒绝时不创建会话。
 *       最终结果由同一订阅的快照报告。指定的槽位不可用时，请求会被拒绝或报告选位失败。
 *
 * @param image
 * EN: A decodable still image, fixed on acceptance and cropped to match the target size, orientation and template.
 * CN: 可解码的静态源图。SDK 在受理时固定输入，按目标像素尺寸、方向和模板裁剪适配。
 *
 * @param options
 * EN: Installation options. Pass nil for default slot selection.
 * CN: 安装选项。传 nil 使用默认选位策略。
 *
 * @param completion
 * EN: Called asynchronously once on the main thread with a new sessionID and nil, or nil and an error on rejection.
 * CN: 在主线程异步回调一次，受理时返回新 sessionID 和 nil，拒绝时返回 nil 和错误。
 */
- (void)installAIWatchFaceWithImage:(UIImage *)image
    options:(nullable TSDialInstallOptions *)options
    completion:(void (^)(NSString * _Nullable sessionID, NSError * _Nullable error))completion;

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
 * [EN]: available and total describe watch face storage only.
 *     total is 0 when unknown or not reported by the device.
 * [CN]: available 和 total 仅表示表盘存储空间。
 *     total 为 0 表示未知或设备未上报。
 */
- (void)fetchDialStorage:(void (^)(TSStorageSpace *_Nullable storage,
                                   NSError *_Nullable error))completion;

/**
 * @brief Whether the device exposes watch face slots
 * @chinese 设备是否支持表盘槽位查询
 *
 * @discussion
 * [EN]: When NO, fetchDialSlots: reports TSERROR_NOTSUPPORT(kTSErrorDomainDialName).
 * [CN]: 返回 NO 时，fetchDialSlots: 回调 TSERROR_NOTSUPPORT(kTSErrorDomainDialName)。
 *
 * @return
 * EN: YES if the device supports listing watch face slots, otherwise NO.
 * CN: 设备支持查询表盘槽位时返回 YES，否则返回 NO。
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
 * [EN]: See TSDialSlotModel for per-provider semantics of `empty` and `installable`.
 * [CN]: empty / installable 的各平台语义见 TSDialSlotModel。
 */
- (void)fetchDialSlots:(void (^)(NSArray<TSDialSlotModel *> *_Nullable slots,
                                 NSError *_Nullable error))completion;

/**
 * @brief Whether a watch face can be installed into a specified slot
 * @chinese 设备是否支持把表盘安装到指定表盘位
 *
 * @discussion
 * [EN]: A device may support listing slots without allowing the caller to select the installation target.
 *     When NO, installDial:options:progressBlock:completion: with a target slot fails with
 *     TSERROR_NOTSUPPORT(kTSErrorDomainDialName).
 * [CN]: 部分设备允许查询槽位，但不支持指定安装位置。
 *     为 NO 时，指定了目标位的 installDial:options:progressBlock:completion: 返回
 *     TSERROR_NOTSUPPORT(kTSErrorDomainDialName)。
 *
 * @return
 * EN: YES if the caller can choose the installation slot, otherwise NO.
 * CN: 允许调用方指定安装槽位时返回 YES，否则返回 NO。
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
 * EN: Watch face materials edited by the app to meet the provider’s input requirements.
 * CN: 由 App 编辑完成且满足服务提供方输入要求的自定义表盘素材。
 *
 * @param completion
 * EN: Returns an installable artifact, or error.
 * CN: 返回可安装产物或错误信息。
 *
 * @discussion
 * [EN]: The returned TSDialArtifact is passed to installDial:progressBlock:completion:.
 *     When draft.templateFilePath is nil, the Provider resolves a compatible template.
 *     Image and preview dimensions follow the captured device screen information.
 *     When dialCapability returns video requirements for draft.quality, prepare the
 *     complete video to that snapshot, including its input pixels, duration and
 *     audio restrictions. Build validates those requirements without editing the
 *     video; Providers without that snapshot retain their documented media behavior.
 * [CN]: 返回的 TSDialArtifact 用于 installDial:progressBlock:completion:。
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
 * [EN]: The artifact keeps the custom draft type used during build.
 * [CN]: artifact 会保留造包时使用的自定义草稿类型。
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
 * EN: Pass nil or set targetSlotIndex to TSDialSlotIndexAutomatic to match the default installation method.
 * CN: 传 nil 或设置 targetSlotIndex 为 TSDialSlotIndexAutomatic 时，行为与 installDial:progressBlock:completion: 一致。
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
 * [EN]: With a target slot the SDK installs into that slot or fails; it never falls back to
 *     automatic selection. Errors (kTSErrorDomainDialName):
 *     - TSERROR_NOTSUPPORT when isSupportInstallToSlot is NO;
 *     - TSDialErrorInvalidTargetSlot when the slot does not exist, is built-in, is not
 *       pushable, or does not accept this watch face type;
 *     - eTSErrorNoSpace when the package does not fit the slot.
 * [CN]: 指定目标位后，SDK 只会安装到该位或返回失败，不会退回自动选位。错误（kTSErrorDomainDialName）：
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
 * [EN]: On devices that support cancellation during preparation, an accepted cancellation ends the task and delivers
 *     its result through this callback. If installation is already committed, cancellation may be rejected and installation continues.
 *     A cancellation error leaves the device's transfer state unconfirmed.
 * [CN]: 支持在准备阶段取消时，取消成功会结束任务，并通过本回调返回结果。安装已提交时可能拒绝取消，原任务继续。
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
 * [EN]: Built-in watch faces cannot be uninstalled.
 * [CN]: 内置表盘不能卸载。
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
 * [EN]: Only one handler is retained; a later registration replaces the previous one.
 *     The device does not report whether the change was caused by install, uninstall or select.
 * [CN]: 仅保留一个回调；后注册的回调会覆盖之前的回调。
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
 * [EN]: Unsupported devices may return nil with an error.
 * [CN]: 设备不支持时可返回 nil 及对应错误。
 */
- (void)fetchSupportedDialWidgets:(TSDialWidgetsBlock)completion;

@end

NS_ASSUME_NONNULL_END
