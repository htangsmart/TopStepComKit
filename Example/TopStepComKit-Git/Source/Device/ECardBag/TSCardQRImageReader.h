#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Extract QR text from a photo selected for an electronic card.
 * @chinese 读取电子卡片所选图片中的二维码文字。
 */
@interface TSCardQRImageReader : NSObject

/**
 * @brief Decode the selected image and deliver its QR messages on the main queue.
 * @chinese 在后台识别所选图片，回到主线程交付结果。
 * @param provider Selected photo / 用户选择的图片。
 * @param completion Messages in the image, empty for no code, nil for a read failure.
 * 图片中的二维码原文。无二维码返回空数组，读取失败返回 nil。
 */
+ (void)readFromProvider:(NSItemProvider *)provider
              completion:(void (^)(NSArray<NSString *> * _Nullable messages))completion;

@end
NS_ASSUME_NONNULL_END
