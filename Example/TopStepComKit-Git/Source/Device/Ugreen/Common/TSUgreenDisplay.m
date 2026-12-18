//
//  TSUgreenDisplay.m
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/14.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSUgreenDisplay.h"

#import <TopStepToolKit/TopStepToolKit.h>

#import "TSRootVC.h"
#import "TSDeviceCoordinator.h"
#import "TSHsdErrorText.h"

/** 0xRRGGBB → UIColor */
static UIColor *TSUgreenRGB(NSInteger hex) {
    return [UIColor colorWithRed:((hex >> 16) & 0xFF) / 255.f green:((hex >> 8) & 0xFF) / 255.f blue:(hex & 0xFF) / 255.f alpha:1.f];
}

/** 未上报屏幕信息时的示意尺寸与圆角 */
static const CGFloat kTSUgreenFallbackScreenSide = 360.f;
static const CGFloat kTSUgreenFallbackScreenRadius = 40.f;

#pragma mark - TSUgreenScreenSpec

@implementation TSUgreenScreenSpec

/** 由设备屏幕信息生成规格 */
+ (instancetype)specWithScreen:(nullable TSPeripheralScreen *)screen {
    TSUgreenScreenSpec *spec = [[self alloc] init];
    TSPeriphShape shape = screen ? screen.shape : eTSPeriphShapeUnknow;
    CGSize size = screen ? screen.screenSize : CGSizeZero;
    BOOL known = (shape != eTSPeriphShapeUnknow) && size.width > 0 && size.height > 0;
    spec->_known = known;
    spec->_shape = known ? shape : eTSPeriphShapeUnknow;
    spec->_size = known ? size : CGSizeMake(kTSUgreenFallbackScreenSide, kTSUgreenFallbackScreenSide);
    spec->_circle = known && shape == eTSPeriphShapeCircle;
    CGFloat half = MIN(spec->_size.width, spec->_size.height) / 2.f;
    if (!known) {
        spec->_cornerRadius = kTSUgreenFallbackScreenRadius;
    } else if (spec->_circle) {
        spec->_cornerRadius = half;
    } else {
        spec->_cornerRadius = MIN(MAX(screen.screenBorderRadius, 0), half);
    }
    return spec;
}

/** 当前连接设备的屏幕规格 */
+ (instancetype)currentSpec {
    return [self specWithScreen:[TopStepComKit sharedInstance].connectedPeripheral.screenInfo];
}

/** 规格文案 */
- (NSString *)specText {
    if (!self.known) { return TSLocalizedString(@"ugreen.spec.unknown"); }
    return [NSString stringWithFormat:TSLocalizedString(@"ugreen.spec.format"), [self ts_shapeName],
            self.size.width, self.size.height, self.cornerRadius];
}

/** 形状中文名 */
- (NSString *)ts_shapeName {
    switch (self.shape) {
        case eTSPeriphShapeCircle:              return TSLocalizedString(@"ugreen.shape.circle");
        case eTSPeriphShapeSquare:              return TSLocalizedString(@"ugreen.shape.square");
        case eTSPeriphShapeVerticalRectangle:   return TSLocalizedString(@"ugreen.shape.vertical");
        case eTSPeriphShapeTransverseRectangle: return TSLocalizedString(@"ugreen.shape.transverse");
        default:                                return TSLocalizedString(@"ugreen.shape.unknown");
    }
}

@end

#pragma mark - TSUgreenDisplay

@implementation TSUgreenDisplay

#pragma mark - 颜色

// 绿联页强调色。
+ (UIColor *)hue { return TSAdaptiveColor(TSUgreenRGB(0x13A150), TSUgreenRGB(0x4FD58A)); }

// 预览卡渐变起点。
+ (UIColor *)heroColor { return TSAdaptiveColor(TSUgreenRGB(0x141726), TSUgreenRGB(0x1A1E2C)); }

// 预览卡渐变终点。
+ (UIColor *)heroColor2 { return TSAdaptiveColor(TSUgreenRGB(0x232846), TSUgreenRGB(0x262C48)); }

// 预览卡次要文字色。
+ (UIColor *)heroInk2 { return TSUgreenRGB(0xA9AFC6); }

// 预览卡状态标记色。
+ (UIColor *)glowGreen { return TSUgreenRGB(0x4FD58A); }

#pragma mark - 字段

// 按保存与回读顺序返回五个字段。
+ (NSArray<NSNumber *> *)allFields {
    return [TSUgreenConfigSession allFields];
}

// 复用保存会话的十进制范围检查，确保截断前完成校验。
+ (nullable NSNumber *)colorIndexFromText:(NSString *)text {
    return [TSUgreenConfigSession colorIndexFromText:text];
}

/** 返回字段的本地化名称。 */
+ (NSString *)fieldName:(TSUgreenField)field {
    switch (field) {
        case TSUgreenFieldDesktopMode:   return TSLocalizedString(@"ugreen.field.desk");
        case TSUgreenFieldTriplePress:   return TSLocalizedString(@"ugreen.field.triple");
        case TSUgreenFieldAlwaysOnPages: return TSLocalizedString(@"ugreen.field.aon");
        case TSUgreenFieldPlayerTheme:   return TSLocalizedString(@"ugreen.field.theme");
        case TSUgreenFieldDanMuColorIndex: return TSLocalizedString(@"ugreen.field.danmu_color");
    }
    return @"";
}

/** SDK 属性名 */
+ (NSString *)sdkFieldName:(TSUgreenField)field {
    switch (field) {
        case TSUgreenFieldDesktopMode:   return @"desktopModeEnabled";
        case TSUgreenFieldTriplePress:   return @"triplePressFunction";
        case TSUgreenFieldAlwaysOnPages: return @"alwaysOnPages";
        case TSUgreenFieldPlayerTheme:   return @"playerTheme";
        case TSUgreenFieldDanMuColorIndex: return @"danMuColorIndex";
    }
    return @"";
}

// 返回与保存事务一致的比较值。
+ (NSString *)compareValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model {
    return [TSUgreenConfigSession compareValueOfField:field model:model];
}

/** 展示用取值 */
+ (NSString *)displayValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model {
    switch (field) {
        case TSUgreenFieldDesktopMode:
            return model.isDesktopModeEnabled ? TSLocalizedString(@"ugreen.value.on") : TSLocalizedString(@"ugreen.value.off");
        case TSUgreenFieldTriplePress:   return [self tripleName:model.triplePressFunction];
        case TSUgreenFieldAlwaysOnPages: return [self alwaysOnPagesText:model.alwaysOnPages];
        case TSUgreenFieldPlayerTheme:   return [self themeName:model.playerTheme];
        case TSUgreenFieldDanMuColorIndex: return @(model.danMuColorIndex).stringValue;
    }
    return @"";
}

/** 差异表里的 SDK 取值 */
+ (NSString *)sdkValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model {
    switch (field) {
        case TSUgreenFieldDesktopMode:   return model.isDesktopModeEnabled ? @"YES" : @"NO";
        case TSUgreenFieldTriplePress:
            return [NSString stringWithFormat:@"%ld (%@)", (long)model.triplePressFunction, [self tripleEnumName:model.triplePressFunction]];
        case TSUgreenFieldAlwaysOnPages: return [NSString stringWithFormat:@"0x%02lX", (unsigned long)model.alwaysOnPages];
        case TSUgreenFieldPlayerTheme:
            return [NSString stringWithFormat:@"%ld (%@)", (long)model.playerTheme, [self themeEnumName:model.playerTheme]];
        case TSUgreenFieldDanMuColorIndex: return @(model.danMuColorIndex).stringValue;
    }
    return @"";
}

// 页面和保存会话使用相同的五项比较规则。
+ (NSArray<NSNumber *> *)changedFieldsFrom:(TSUgreenConfigModel *)from to:(TSUgreenConfigModel *)to {
    return [TSUgreenConfigSession changedFieldsFrom:from to:to];
}

// 与设备写入时复用同一套字段拷贝规则。
+ (void)copyField:(TSUgreenField)field from:(TSUgreenConfigModel *)source to:(TSUgreenConfigModel *)target {
    [TSUgreenConfigSession copyField:field from:source to:target];
}

#pragma mark - 枚举

/** 三击功能名 */
+ (NSString *)tripleName:(TSUgreenTriplePressFunction)function {
    switch (function) {
        case TSUgreenTriplePressFunctionOnSiteRecording: return TSLocalizedString(@"ugreen.triple.recording");
        case TSUgreenTriplePressFunctionVoiceAssistant:  return TSLocalizedString(@"ugreen.triple.assistant");
    }
    return [NSString stringWithFormat:TSLocalizedString(@"ugreen.unknown_format"), (long)function];
}

/** 三击功能说明 */
+ (NSString *)tripleDescription:(TSUgreenTriplePressFunction)function {
    switch (function) {
        case TSUgreenTriplePressFunctionOnSiteRecording: return TSLocalizedString(@"ugreen.triple.recording.sub");
        case TSUgreenTriplePressFunctionVoiceAssistant:  return TSLocalizedString(@"ugreen.triple.assistant.sub");
    }
    return @"";
}

/** 三击功能图标 */
+ (NSString *)tripleSymbol:(TSUgreenTriplePressFunction)function {
    return function == TSUgreenTriplePressFunctionVoiceAssistant ? @"sparkles" : @"waveform";
}

/** 三击功能枚举名 */
+ (NSString *)tripleEnumName:(TSUgreenTriplePressFunction)function {
    switch (function) {
        case TSUgreenTriplePressFunctionOnSiteRecording: return @"OnSiteRecording";
        case TSUgreenTriplePressFunctionVoiceAssistant:  return @"VoiceAssistant";
    }
    return @"Unknown";
}

/** 全部三击功能 */
+ (NSArray<NSNumber *> *)allTripleFunctions {
    return @[@(TSUgreenTriplePressFunctionOnSiteRecording), @(TSUgreenTriplePressFunctionVoiceAssistant)];
}

/** 播放器主题名 */
+ (NSString *)themeName:(TSUgreenPlayerTheme)theme {
    switch (theme) {
        case TSUgreenPlayerThemeCustom:    return TSLocalizedString(@"ugreen.theme.custom");
        case TSUgreenPlayerThemeDeepSea:   return TSLocalizedString(@"ugreen.theme.deep_sea");
        case TSUgreenPlayerThemeAurora:    return TSLocalizedString(@"ugreen.theme.aurora");
    }
    return [NSString stringWithFormat:TSLocalizedString(@"ugreen.unknown_format"), (long)theme];
}

/** 播放器主题枚举名 */
+ (NSString *)themeEnumName:(TSUgreenPlayerTheme)theme {
    switch (theme) {
        case TSUgreenPlayerThemeCustom:    return @"Custom";
        case TSUgreenPlayerThemeDeepSea:   return @"DeepSea";
        case TSUgreenPlayerThemeAurora:    return @"Aurora";
    }
    return @"Unknown";
}

/** 全部播放器主题 */
+ (NSArray<NSNumber *> *)allThemes {
    return @[@(TSUgreenPlayerThemeCustom), @(TSUgreenPlayerThemeDeepSea), @(TSUgreenPlayerThemeAurora)];
}

/** 常亮页面文案 */
+ (NSString *)alwaysOnPagesText:(TSUgreenAlwaysOnPage)pages {
    NSMutableArray<NSString *> *names = [NSMutableArray array];
    if (pages & TSUgreenAlwaysOnPageMusicControl) { [names addObject:TSLocalizedString(@"ugreen.page.music")]; }
    if (pages & TSUgreenAlwaysOnPageStatus) { [names addObject:TSLocalizedString(@"ugreen.page.status")]; }
    NSUInteger unknownBits = pages & ~TSUgreenAlwaysOnPageAll;
    if (unknownBits) { [names addObject:[NSString stringWithFormat:TSLocalizedString(@"ugreen.unknown_format"), (long)unknownBits]]; }
    return names.count ? [names componentsJoinedByString:TSLocalizedString(@"ugreen.list_separator")] : TSLocalizedString(@"ugreen.page.none");
}

#pragma mark - 主题配色

/** 主题当前行颜色 */
+ (UIColor *)themeAccent:(TSUgreenPlayerTheme)theme {
    switch (theme) {
        case TSUgreenPlayerThemeDeepSea:   return TSUgreenRGB(0x8FE3FF);
        case TSUgreenPlayerThemeAurora:    return TSUgreenRGB(0xB8FFE2);
        case TSUgreenPlayerThemeCustom:
        default:                           return [UIColor whiteColor];
    }
}

/** 套主题底色：渐变 */
+ (void)applyTheme:(TSUgreenPlayerTheme)theme toLayer:(CALayer *)layer {
    layer.backgroundColor = [UIColor blackColor].CGColor;
    NSArray<UIColor *> *colors = nil;
    NSArray<NSNumber *> *locations = nil;
    CGFloat angle = 180.f;
    switch (theme) {
        case TSUgreenPlayerThemeDeepSea:
            colors = @[TSUgreenRGB(0x051A3D), TSUgreenRGB(0x0A4F86), TSUgreenRGB(0x0D78AD)];
            locations = @[@0, @0.65, @1];
            angle = 165.f;
            break;
        case TSUgreenPlayerThemeAurora:
            colors = @[TSUgreenRGB(0x052523), TSUgreenRGB(0x11735A), TSUgreenRGB(0x5A3FB5)];
            locations = @[@0, @0.48, @1];
            angle = 160.f;
            break;
        case TSUgreenPlayerThemeCustom:
        default:
            return;
    }
    CAGradientLayer *gradient = [CAGradientLayer layer];
    gradient.frame = layer.bounds;
    NSMutableArray *cgColors = [NSMutableArray array];
    for (UIColor *color in colors) { [cgColors addObject:(__bridge id)color.CGColor]; }
    gradient.colors = cgColors;
    gradient.locations = locations;
    [self applyCSSAngle:angle toGradient:gradient];
    [layer insertSublayer:gradient atIndex:0];
}

/** CSS 线性渐变角度 → 起止点 */
+ (void)applyCSSAngle:(CGFloat)degrees toGradient:(CAGradientLayer *)gradient {
    CGFloat rad = degrees * M_PI / 180.f;
    CGFloat dx = 0.5f * sin(rad), dy = 0.5f * cos(rad);
    gradient.startPoint = CGPointMake(0.5f - dx, 0.5f + dy);
    gradient.endPoint = CGPointMake(0.5f + dx, 0.5f - dy);
}

#pragma mark - 文案与错误

// 当前硬件平台名称。
+ (NSString *)platformName {
    switch ([TSDeviceCoordinator sharedInstance].snapshot.activeSDKType) {
        case eTSSDKTypeFIT:  return @"FitCloud";
        case eTSSDKTypeTPB:  return @"NPK";
        case eTSSDKTypeFW:   return @"Persimwear";
        case eTSSDKTypeSJ:   return @"SJWatch";
        case eTSSDKTypeCRP:  return @"CRP";
        case eTSSDKTypeUTE:  return @"UTE";
        case eTSSDKTypeBuds: return @"Buds";
        default:             return @"Unknown";
    }
}

/** 错误类别 → 本地化键前缀 */
+ (NSString *)ts_errorKey:(nullable NSError *)error {
    if (![error.domain isEqualToString:kTSErrorDomainUgreenName]) {
        return @"ugreen.error.unknown";
    }
    switch (error.code) {
        case eTSErrorNotSupport:              return @"ugreen.error.not_support";
        case eTSErrorTimeoutError:            return @"ugreen.error.timeout";
        case eTSErrorDataSetFailed:           return @"ugreen.error.set_failed";
        case eTSErrorDataGetFailed:           return @"ugreen.error.get_failed";
        case eTSErrorUnConnected:
        case eTSErrorConnectionReset:
        case eTSErrorTransmissionInterrupted: return @"ugreen.error.disconnected";
        case eTSErrorIsBusy:                  return @"ugreen.error.busy";
        case eTSErrorNotReady:                return @"ugreen.error.preparing";
        case eTSErrorInvalidParam:
        case eTSErrorParamError:
        case eTSErrorInvalidTypeError:
        case eTSErrorParamSizeError:          return @"ugreen.error.invalid";
        default:                              return @"ugreen.error.unknown";
    }
}

// 错误提示标题。
+ (NSString *)errorTitle:(nullable NSError *)error {
    return TSLocalizedString([[self ts_errorKey:error] stringByAppendingString:@".title"]);
}

// 错误提示正文。
+ (NSString *)errorText:(nullable NSError *)error {
    NSString *key = [self ts_errorKey:error];
    // 参数错误与未知错误用 SDK 的原始描述，其余用固定说明
    if ([key isEqualToString:@"ugreen.error.invalid"] || [key isEqualToString:@"ugreen.error.unknown"]) {
        if (error.localizedDescription.length) { return error.localizedDescription; }
    }
    return TSLocalizedString([key stringByAppendingString:@".text"]);
}

// 用于诊断的错误域、名称和错误码。
+ (NSString *)errorCode:(nullable NSError *)error {
    if (!error) {
        return @"";
    }
    NSString *domain = error.domain.length ? error.domain : @"-";
    if (![domain isEqualToString:kTSErrorDomainUgreenName]) {
        return [NSString stringWithFormat:@"%@ (%ld)", domain, (long)error.code];
    }
    return [NSString stringWithFormat:@"%@ · %@ (%ld)", domain, [self errorShortName:error], (long)error.code];
}

// 接口日志中使用的错误名称。
+ (NSString *)errorShortName:(nullable NSError *)error {
    if (!error) {
        return @"UNKNOWN";
    }
    return [error.domain isEqualToString:kTSErrorDomainUgreenName] ?
        [TSHsdErrorText codeNameForCode:error.code] : [self errorCode:error];
}

// 格式化精确到秒的读取时间。
+ (NSString *)clockSecondsString:(NSDate *)date {
    static NSDateFormatter *formatter = nil;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        formatter = [[NSDateFormatter alloc] init];
        formatter.dateFormat = @"HH:mm:ss";
    });
    return [formatter stringFromDate:date];
}

// 格式化精确到分钟的同步时间。
+ (NSString *)clockString:(NSDate *)date {
    return [[self clockSecondsString:date] substringToIndex:5];
}

// 绘制标识已修改字段的圆点。
+ (UIImage *)dotImageWithColor:(UIColor *)color diameter:(CGFloat)diameter {
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(diameter, diameter)];
    return [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [color setFill];
        [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(0, 0, diameter, diameter)] fill];
    }];
}

// 为已修改的字段标题追加圆点。
+ (NSAttributedString *)title:(NSString *)title font:(UIFont *)font color:(UIColor *)color modifiedDotColor:(nullable UIColor *)dotColor {
    NSMutableAttributedString *text = [[NSMutableAttributedString alloc] initWithString:title ?: @""
                                                                             attributes:@{NSFontAttributeName: font, NSForegroundColorAttributeName: color}];
    if (!dotColor || !title.length) { return text; }
    // 标题与圆点间距 7（原型 .mod margin-left 7）
    [text addAttribute:NSKernAttributeName value:@7 range:NSMakeRange(title.length - 1, 1)];
    NSTextAttachment *attachment = [[NSTextAttachment alloc] init];
    attachment.image = [self dotImageWithColor:dotColor diameter:7.f];
    attachment.bounds = CGRectMake(0, (font.capHeight - 7.f) / 2.f, 7.f, 7.f);
    [text appendAttributedString:[NSAttributedString attributedStringWithAttachment:attachment]];
    return text;
}

@end
