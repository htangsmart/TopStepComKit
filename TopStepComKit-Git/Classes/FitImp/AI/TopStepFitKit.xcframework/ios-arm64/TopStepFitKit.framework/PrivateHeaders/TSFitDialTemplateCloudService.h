//
//  TSFitDialTemplateCloudService.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/11.
//

#import <Foundation/Foundation.h>

@class TSFitDialTemplateCloudConfiguration;
@class TSFitDialTemplateRequestContext;
@class TSFitDialTemplateResource;
@class TSFitDialTemplateResponseParser;
@class TSDownloader;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Completion for resolving a cloud dial-template resource
 * @chinese 解析云端表盘模板资源的完成回调
 *
 * @param resource
 * EN: The first compatible template, or nil if none was found.
 * CN: 首个兼容模板，未找到时为 nil。
 *
 * @param error
 * EN: The error if the operation failed, otherwise nil.
 * CN: 操作失败时的错误，成功时为 nil。
 */
typedef void (^TSFitDialTemplateCloudCompletion)(TSFitDialTemplateResource *_Nullable resource,
                                                  NSError *_Nullable error);

/**
 * @brief Template-catalog completion
 * @chinese 模板目录完成回调
 *
 * @param resources
 * EN: Compatible templates in service order, or nil on failure.
 * CN: 按服务端顺序排列的兼容模板，失败时为 nil。
 *
 * @param error
 * EN: The error if the operation failed, otherwise nil.
 * CN: 操作失败时的错误，成功时为 nil。
 */
typedef void (^TSFitDialTemplateCatalogCompletion)(
    NSArray<TSFitDialTemplateResource *> *_Nullable resources,
    NSError *_Nullable error);

/**
 * @brief Cancellation handle for a template request and its legacy fallback
 * @chinese 模板请求及其旧接口回退共用的取消句柄
 */
@interface TSFitDialTemplateCloudRequest : NSObject

/**
 * @brief Cancel the active attempt and prevent further fallback
 * @chinese 取消当前尝试并阻止后续回退
 *
 * @discussion
 * [EN]: An unfinished request completes once with a cancellation error on the main queue.
 * [CN]: 尚未结束的请求在主队列以取消错误完成一次。
 */
- (void)cancel;

@end

/**
 * @brief Production cloud service for Fit dial templates
 * @chinese Fit 表盘模板的生产云服务
 */
@interface TSFitDialTemplateCloudService : NSObject

/**
 * @brief Initialize with production endpoints and ToolKit networking
 * @chinese 使用生产接口和 ToolKit 网络能力初始化
 *
 * @return
 * EN: Initialized service.
 * CN: 初始化后的服务。
 */
- (instancetype)init;

/**
 * @brief Initialize the service and network executor with the same configuration
 * @chinese 使用同一配置初始化云服务和网络执行器
 *
 * @param configuration
 * EN: Endpoint, cache and request timeout configuration.
 * CN: 接口、缓存及请求超时配置。
 *
 * @return
 * EN: Initialized service, or nil for invalid configuration.
 * CN: 初始化后的服务，配置无效时为 nil。
 */
- (nullable instancetype)initWithConfiguration:(TSFitDialTemplateCloudConfiguration *)configuration;

/**
 * @brief Initialize with injectable networking dependencies
 * @chinese 使用可注入的网络依赖初始化
 *
 * @param configuration
 * EN: Endpoint and timing configuration.
 * CN: 接口与时间配置。
 *
 * @param downloader
 * EN: Network executor using configuration.requestTimeout.
 * CN: 使用 configuration.requestTimeout 的网络执行器。
 *
 * @param parser
 * EN: Response parser.
 * CN: 响应解析器。
 *
 * @return
 * EN: Initialized service, or nil for invalid dependencies.
 * CN: 初始化后的服务，依赖无效时为 nil。
 */
- (nullable instancetype)initWithConfiguration:(TSFitDialTemplateCloudConfiguration *)configuration
                                     downloader:(TSDownloader *)downloader
                                         parser:(TSFitDialTemplateResponseParser *)parser
    NS_DESIGNATED_INITIALIZER;

/**
 * @brief Fetch the first compatible template resource
 * @chinese 获取首个兼容模板资源
 *
 * @param context
 * EN: Current device request context.
 * CN: 当前设备请求上下文。
 *
 * @param completion
 * EN: Completion called asynchronously on the main thread once.
 * CN: 在主线程异步调用一次。
 *
 * @return
 * EN: The cancellable request, or nil for cached or immediate results.
 * CN: 可取消的请求，命中缓存或立即完成时返回 nil。
 */
- (nullable TSFitDialTemplateCloudRequest *)fetchTemplateResourceWithContext:(TSFitDialTemplateRequestContext *)context
                                                      completion:(TSFitDialTemplateCloudCompletion)completion;

/**
 * @brief Fetch the complete compatible template catalog
 * @chinese 获取完整兼容模板目录
 *
 * @param context
 * EN: Current device request context.
 * CN: 当前设备请求上下文。
 *
 * @param completion
 * EN: Main-thread completion called once; an empty success means an eligible device has no template.
 * CN: 主线程单次完成回调；空数组成功表示符合条件的设备无模板。
 *
 * @return
 * EN: Cancellable metadata task, or nil for cached/immediate results.
 * CN: 可取消元数据任务，缓存或立即完成时为 nil。
 */
- (nullable TSFitDialTemplateCloudRequest *)fetchTemplateResourcesWithContext:(TSFitDialTemplateRequestContext *)context
                                                        completion:(TSFitDialTemplateCatalogCompletion)completion;

/**
 * @brief Clear cached template catalogs
 * @chinese 清空模板目录缓存
 */
- (void)invalidateCache;

/**
 * @brief Build the production-compatible multipart request
 * @chinese 构建兼容生产接口的 multipart 请求
 *
 * @param context
 * EN: Current device request context.
 * CN: 当前设备请求上下文。
 *
 * @param error
 * EN: Request construction error.
 * CN: 请求构造错误。
 *
 * @return
 * EN: Multipart POST request, or nil.
 * CN: multipart POST 请求，失败时为 nil。
 */
- (nullable NSURLRequest *)multipartRequestWithContext:(TSFitDialTemplateRequestContext *)context
                                                  error:(NSError *_Nullable *_Nullable)error;

@end

NS_ASSUME_NONNULL_END
