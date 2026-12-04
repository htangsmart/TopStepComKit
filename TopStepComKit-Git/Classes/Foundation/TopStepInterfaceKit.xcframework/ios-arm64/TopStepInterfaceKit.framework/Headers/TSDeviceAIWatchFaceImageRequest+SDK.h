#import <TopStepInterfaceKit/TSDeviceAIBridgeModels.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Build preview requests from device protocol events inside platform SDKs.
 * @chinese 平台 SDK 根据原生表盘事件创建预览请求。
 */
@interface TSDeviceAIWatchFaceImageRequest (SDK)

/**
 * @brief Freeze a prompt, its revision and its required dimensions.
 * @chinese 保存提示词、预览版本和设备要求的像素尺寸。
 * @param revision Version assigned to the preview in this interaction / 该交互内的预览版本。
 * @param prompt Prompt to deliver to the AI / 交给 AI 的提示词。
 * @param pixelWidth Positive width / 像素宽度，必须大于零。
 * @param pixelHeight Positive height / 像素高度，必须大于零。
 * @return Preview request, or nil for missing dimensions or prompt / 预览请求，缺少尺寸或提示词时为空。
 */
+ (nullable instancetype)requestWithRevision:(NSUInteger)revision
                                      prompt:(NSString *)prompt
                                  pixelWidth:(NSUInteger)pixelWidth
                                 pixelHeight:(NSUInteger)pixelHeight;
@end

NS_ASSUME_NONNULL_END
