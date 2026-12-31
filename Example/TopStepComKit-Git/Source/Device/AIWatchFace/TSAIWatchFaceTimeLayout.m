#import "TSAIWatchFaceTimeLayout.h"

#import <ImageIO/ImageIO.h>

// 管理本次时间布局查询的图片下载和结果回调。
@interface TSAIWatchFaceTimeLayout ()
// 时间图下载任务，手表发起新任务、重连或换绑时可随查询实例释放而取消。
@property (nonatomic, strong) NSURLSessionDataTask *task;
// 交付时间布局和透明预览图的一次性回调。
@property (nonatomic, copy) void (^completion)(TSCustomDialStyleConstraint *, UIImage *);
@end

@implementation TSAIWatchFaceTimeLayout

#pragma mark - 生命周期

// 取消尚未完成的时间图下载。
- (void)dealloc {
    [_task cancel];
}

#pragma mark - 公开方法

// 与自定义表盘共用样式查询和模板布局解析。不能直接拿云端的组件坐标套本地模板。
- (void)loadWithDial:(id<TSPeripheralDialInterface>)dial templatePath:(NSString *)path
          completion:(void (^)(TSCustomDialStyleConstraint *, UIImage *))completion {
    self.completion = completion;
    if (!path.length || !dial.isSupportCustomDialStyleConstraint || !dial.dialCapability.supportsComponent ||
        ![dial respondsToSelector:@selector(resolveCustomDialStyleConstraint:templateFilePath:draftType:completion:)]) {
        [self finish:nil image:nil];
        return;
    }
    __weak typeof(self) weakSelf = self;
    [dial fetchCustomDialStyleConstraint:^(TSCustomDialStyleConstraint *original, NSError *error) {
        if (!weakSelf) return;
        if (error || !original.styles.count) {
            [weakSelf finish:nil image:nil];
            return;
        }
        [dial resolveCustomDialStyleConstraint:original templateFilePath:path draftType:TSDialDraftTypeSingleImage
            completion:^(TSCustomDialStyleConstraint *resolved, NSError *layoutError) {
                [weakSelf fetchImageForLayout:layoutError ? nil : resolved];
            }];
    }];
}

#pragma mark - 私有方法

// 独立 AI 安装固定使用第一种样式，不能以数组下标猜测样式标识。
- (void)fetchImageForLayout:(TSCustomDialStyleConstraint *)layout {
    NSURL *url = nil;
    for (TSCustomDialStyleOption *option in layout.styles) {
        if (option.style == eTSDialTimeStyle1) {
            url = option.previewImageURL;
            break;
        }
    }
    if (!url || !layout.positions.count) {
        [self finish:nil image:nil];
        return;
    }
    __weak typeof(self) weakSelf = self;
    void (^decode)(NSData *) = ^(NSData *data) {
        UIImage *image = nil;
        if (data.length) {
            CGImageSourceRef source = CGImageSourceCreateWithData((__bridge CFDataRef)data, NULL);
            if (source) {
                NSDictionary *options = @{(__bridge NSString *)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
                                          (__bridge NSString *)kCGImageSourceCreateThumbnailWithTransform: @YES,
                                          (__bridge NSString *)kCGImageSourceThumbnailMaxPixelSize: @1024};
                CGImageRef preview = CGImageSourceCreateThumbnailAtIndex(source, 0, (__bridge CFDictionaryRef)options);
                if (preview) {
                    image = [UIImage imageWithCGImage:preview];
                    CGImageRelease(preview);
                }
                CFRelease(source);
            }
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf finish:layout image:image];
        });
    };
    if (url.isFileURL) {
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            decode([NSData dataWithContentsOfURL:url]);
        });
    } else if ([url.scheme.lowercaseString isEqualToString:@"https"]) {
        NSURLRequest *request = [NSURLRequest requestWithURL:url cachePolicy:NSURLRequestUseProtocolCachePolicy timeoutInterval:15];
        self.task = [NSURLSession.sharedSession dataTaskWithRequest:request
            completionHandler:^(NSData *data, NSURLResponse *response, NSError *error) {
                NSInteger status = [(NSHTTPURLResponse *)response statusCode];
                decode(!error && status >= 200 && status < 300 ? data : nil);
            }];
        [self.task resume];
    } else {
        [self finish:nil image:nil];
    }
}

// 仅交付一次，不保留页面。
- (void)finish:(TSCustomDialStyleConstraint *)layout image:(UIImage *)image {
    self.task = nil;
    if (self.completion) self.completion(image ? layout : nil, image);
    self.completion = nil;
}

@end
