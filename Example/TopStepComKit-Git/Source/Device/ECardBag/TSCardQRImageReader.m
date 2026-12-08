#import "TSCardQRImageReader.h"
#import <CoreImage/CoreImage.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

@implementation TSCardQRImageReader

#pragma mark - 公开方法

// 临时 URL 仅在系统回调内有效，在此完成解码后只传递文字。
+ (void)readFromProvider:(NSItemProvider *)provider completion:(void (^)(NSArray<NSString *> *))completion {
    [provider loadFileRepresentationForTypeIdentifier:UTTypeImage.identifier
                                    completionHandler:^(NSURL *url, NSError *error) {
        NSArray *messages = url && !error ? [self messagesAtURL:url] : nil;
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(messages);
        });
    }];
}

#pragma mark - 私有方法

// 按拍摄方向缩小大图，限制解码所需的像素内存。
+ (NSArray<NSString *> *)messagesAtURL:(NSURL *)url {
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)url, NULL);
    if (!source) {
        return nil;
    }
    NSDictionary *options = @{(id)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
                              (id)kCGImageSourceCreateThumbnailWithTransform: @YES,
                              (id)kCGImageSourceThumbnailMaxPixelSize: @3072};
    CGImageRef bitmap = CGImageSourceCreateThumbnailAtIndex(source, 0, (__bridge CFDictionaryRef)options);
    CFRelease(source);
    if (!bitmap) {
        return nil;
    }
    CIImage *image = [CIImage imageWithCGImage:bitmap];
    CGImageRelease(bitmap);
    CIDetector *detector = [CIDetector detectorOfType:CIDetectorTypeQRCode
                                              context:nil
                                              options:@{CIDetectorAccuracy: CIDetectorAccuracyHigh}];
    if (!detector) {
        return nil;
    }
    NSMutableArray<NSString *> *messages = [NSMutableArray array];
    for (CIQRCodeFeature *feature in [detector featuresInImage:image]) {
        if (feature.messageString.length) {
            [messages addObject:feature.messageString];
        }
    }
    return messages;
}

@end
