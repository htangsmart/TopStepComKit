//
//  TSFitCustomDialTemplateResolver.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/17.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

@class TSFitDialTemplateDownloader;
@class TSFitDialTemplateRepository;
@class TSFitDialTemplateRequestContextLoader;
@class TSFitDialTemplateResource;
@class TSFitDialTemplateSelector;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Resolved Fit template file and its ownership
 * @chinese 已解析的 Fit 模板文件及其所有权
 */
@interface TSFitResolvedDialTemplate : NSObject

/**
 * @brief Local raw .bin file URL.
 * @chinese 本地原始 .bin 文件地址。
 */
@property (nonatomic, strong, readonly) NSURL *fileURL;

/**
 * @brief Selected metadata, retained for AI file overrides.
 * @chinese 已选模板元数据，AI 替换文件时仍保留。
 */
@property (nonatomic, strong, readonly, nullable) TSFitDialTemplateResource *resource;

/**
 * @brief Time position for an app-owned AI template.
 * @chinese App 提供的 AI 模板时间位置。
 */
@property (nonatomic, assign, readonly) TSDialTimePosition aiTimePosition;

/**
 * @brief Whether the SDK owns the local file.
 * @chinese 本地文件是否由 SDK 持有。
 */
@property (nonatomic, assign, readonly) BOOL isSDKOwned;

/**
 * @brief Idempotently release an SDK-owned file.
 * @chinese 幂等释放 SDK 持有的文件。
 */
- (void)cleanup;

@end

/**
 * @brief Cancellable template-resolution task.
 * @chinese 可取消的模板解析任务。
 */
@interface TSFitCustomDialTemplateResolutionTask : NSObject

/**
 * @brief Cancel metadata or file download.
 * @chinese 取消元数据或文件下载。
 */
- (void)cancel;
@end

/**
 * @brief Receive the template resolution result.
 * @chinese 接收模板解析结果。
 *
 * @param resolution
 * EN: Resolved template and ownership information, or nil on failure.
 * CN: 解析后的模板及文件归属信息，失败时为 nil。
 *
 * @param error
 * EN: Resolution error, or nil on success.
 * CN: 模板解析错误，成功时为 nil。
 */
typedef void (^TSFitCustomDialTemplateResolutionCompletion)(
    TSFitResolvedDialTemplate *_Nullable resolution,
    NSError *_Nullable error);

/**
 * @brief Select a local AI watch face template or request the selected download.
 * @chinese 选择本地 AI 表盘模板或下载已选中的模板。
 *
 * @param path
 * EN: Path to a readable local BIN file. A nil or unusable path falls back to the download.
 * CN: 可读取的本地 BIN 文件路径，传 nil 或文件不可用时使用下载流程。
 *
 * @param position
 * EN: Time position to use with the local template.
 * CN: 使用本地模板时的时间显示位置。
 */
typedef void (^TSFitAIWatchFaceTemplateChoice)(NSString *_Nullable path, TSDialTimePosition position);

/**
 * @brief Ask for a template source after selecting the AI watch face metadata.
 * @chinese 选择 AI 表盘元数据后询问模板来源。
 *
 * @param choose
 * EN: Invoke once with a local template path and position, or pass a nil path to download.
 * CN: 调用一次以提供本地模板路径和时间位置，传入 nil 路径时下载模板。
 */
typedef void (^TSFitAIWatchFaceBeforeDownload)(TSFitAIWatchFaceTemplateChoice choose);

/**
 * @brief Resolves a valid raw Fit .bin for a custom dial
 * @chinese 为自定义表盘解析有效的 Fit 原始 .bin
 */
@interface TSFitCustomDialTemplateResolver : NSObject

/**
 * @brief Initialize with production dependencies.
 * @chinese 使用生产依赖初始化。
 *
 * @return
 * EN: Initialized resolver.
 * CN: 初始化后的解析器。
 */
- (instancetype)init;

/**
 * @brief Initialize with injectable dependencies.
 * @chinese 使用可注入依赖初始化。
 *
 * @param contextLoader
 * EN: Current-device context loader.
 * CN: 当前设备上下文加载器。
 *
 * @param repository
 * EN: Shared metadata repository.
 * CN: 共享元数据仓库。
 *
 * @param selector
 * EN: Provider template selector.
 * CN: Provider 模板选择器。
 *
 * @param downloader
 * EN: Managed Fit resource downloader.
 * CN: Fit 受管资源下载器。
 *
 * @return
 * EN: Initialized resolver, or nil.
 * CN: 初始化后的解析器，参数无效时为 nil。
 */
- (nullable instancetype)initWithContextLoader:(TSFitDialTemplateRequestContextLoader *)contextLoader
                                    repository:(TSFitDialTemplateRepository *)repository
                                      selector:(TSFitDialTemplateSelector *)selector
                                    downloader:(TSFitDialTemplateDownloader *)downloader
    NS_DESIGNATED_INITIALIZER;

/**
 * @brief Resolve a local override or download the matching cloud template.
 * @chinese 解析本地覆盖文件，或下载匹配的云端模板。
 *
 * @param style
 * EN: Requested time style.
 * CN: 请求的时间样式。
 *
 * @param localFilePath
 * EN: Optional caller-owned .bin path.
 * CN: 可选的调用方持有 .bin 路径。
 *
 * @param completion
 * EN: Main-thread completion.
 * CN: 主线程完成回调。
 *
 * @return
 * EN: Cancellable resolution task.
 * CN: 可取消的解析任务。
 */
- (TSFitCustomDialTemplateResolutionTask *)resolveTemplateForTimeStyle:(TSDialTimeStyle)style
                                                         localFilePath:(nullable NSString *)localFilePath
                                                            completion:(TSFitCustomDialTemplateResolutionCompletion)completion;

/**
 * @brief Select AI watch face metadata before choosing a local file or downloading the selected template.
 * @chinese 先选择 AI 表盘模板元数据，再决定使用本地文件或下载选中的模板。
 *
 * @param beforeDownload
 * EN: Receives a callback to choose the file once after metadata selection and before download.
 * CN: 选定元数据后、下载前调用，通过传入的回调选择一次模板来源。
 *
 * @param completion
 * EN: Receives the resolved template or an error on the main thread.
 * CN: 在主线程接收解析后的模板或错误。
 *
 * @return
 * EN: A task that can cancel template resolution or download.
 * CN: 可用于取消模板解析或下载的任务。
 */
- (TSFitCustomDialTemplateResolutionTask *)resolveAIWatchFaceTemplateBeforeDownload:(TSFitAIWatchFaceBeforeDownload)beforeDownload
                                                                        completion:(TSFitCustomDialTemplateResolutionCompletion)completion;

@end

NS_ASSUME_NONNULL_END
