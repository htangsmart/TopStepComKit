#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSDialDefines.h>
@class TSDialDraft, TSNpkDialDeviceProfile, TSPeripheral;
NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Holds the input and isolated paths for a single dial build. The entry point owns the public task state.
 * @chinese 保存单次表盘构建的输入和独立路径，对外任务状态由构建入口维护。
 */
@interface TSNpkDialBuildContext : NSObject
/**
 * @brief Normalized working draft
 * @chinese 归一后的草稿工作副本
 *
 * @discussion
 * [EN]: Validated and copied by the capability resolver for this task. Referenced source files are not copied here.
 * [CN]: 由能力解析器校验并复制，供本任务使用；此处不复制草稿引用的磁盘源文件。
 */
@property (nonatomic, strong, readonly) TSDialDraft *draft;
/**
 * @brief Target watch used to select an AI watch face template, or nil for a standard build.
 * @chinese 选择 AI 表盘模板时使用的目标手表，普通表盘为 nil。
 */
@property (nonatomic, strong, nullable) TSPeripheral *aiWatchFacePeripheral;
/**
 * @brief Captured device profile
 * @chinese 已捕获的设备信息快照
 *
 * @discussion
 * [EN]: Retains the supplied validated profile for all stages; later peripheral changes do not refresh it.
 * [CN]: 各阶段共用传入且已校验的快照；外围设备后续变化不会刷新此对象。
 */
@property (nonatomic, strong, readonly) TSNpkDialDeviceProfile *deviceProfile;
/**
 * @brief Whether this GUI build uses the original BIN when a template is available.
 * @chinese 当前 GUI 任务在有模板时是否基于原始 BIN 造包。
 */
@property (nonatomic, assign, readonly) BOOL usesGuiTemplate;
/**
 * @brief Build task identifier
 * @chinese 构建任务标识
 *
 * @discussion
 * [EN]: Required UUID supplied by the entry to isolate paths and reject stale callbacks; distinct from dialId.
 * [CN]: 入口提供的必填 UUID，用于路径隔离及排除过期回调；与 dialId 不同。
 */
@property (nonatomic, copy, readonly) NSUUID *taskToken;
/**
 * @brief Task working directory
 * @chinese 本任务工作目录
 *
 * @discussion
 * [EN]: Created under Working/taskToken during context creation. The task entry owns eventual cleanup.
 * [CN]: 创建上下文时生成 Working/taskToken 目录；任务入口负责最终清理。
 */
@property (nonatomic, copy, readonly) NSString *workingDirectory;
/**
 * @brief Planned artifact publication directory
 * @chinese 产物的预定发布目录
 *
 * @discussion
 * [EN]: Artifacts/taskToken path reserved for this task; context creation does not create this directory.
 * [CN]: 本任务使用的 Artifacts/taskToken 路径；创建上下文时不会创建该目录。
 */
@property (nonatomic, copy, readonly) NSString *publicationDirectory;
/**
 * @brief Cooperative cancellation check
 * @chinese 协作取消检查
 *
 * @discussion
 * [EN]: Optional entry-owned check, invoked by worker stages. YES requests cancellation; nil disables checking.
 * [CN]: 入口提供的可选检查，可能由后台阶段调用；YES 表示请求取消，nil 表示不检查，不代表立即完成清理。
 */
@property (nonatomic, copy, nullable) BOOL (^cancellationCheck)(void);

/**
 * @brief Update only the template file and time position of this AI image draft.
 * @chinese 仅替换本次 AI 单图草稿的模板文件与时间位置。
 *
 * @param path
 * EN: Path to the validated local template file.
 * CN: 已校验的本地模板文件路径。
 *
 * @param position
 * EN: Selected position of the time display.
 * CN: 选定的时间显示位置。
 */
- (void)applyAIWatchFaceTemplateAtPath:(NSString *)path position:(TSDialTimePosition)position;

/**
 * @brief Capture normalized inputs and create a working directory for the build.
 * @chinese 保存归一化的输入，为本次表盘构建创建独立工作目录。
 *
 * @param draft
 * EN: Source dial draft.
 * CN: 原始表盘草稿。
 *
 * @param profile
 * EN: Validated device profile.
 * CN: 已校验的设备信息。
 *
 * @param taskToken
 * EN: Unique identifier of this build.
 * CN: 本次构建的唯一标识。
 *
 * @param error
 * EN: Receives a validation or directory creation error, if requested.
 * CN: 如需获取失败原因，通过此参数接收校验或目录创建错误。
 *
 * @return
 * EN: The build context, or nil on failure.
 * CN: 构建上下文，失败时返回 nil。
 */
+ (nullable instancetype)contextWithDraft:(TSDialDraft *)draft profile:(TSNpkDialDeviceProfile *)profile
                               taskToken:(NSUUID *)taskToken error:(NSError *_Nullable *_Nullable)error;
@end
NS_ASSUME_NONNULL_END
