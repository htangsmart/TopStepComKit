//
//  TSDialPreviewView.m
//  TopStepComKit_Example
//

#import "TSDialPreviewView.h"
#import <AVFoundation/AVFoundation.h>
#import <ImageIO/ImageIO.h>
#import "TSDialEditorState.h"
#import "TSDialEditorAppearance.h"

// 管理表盘预览的屏幕布局、内容图层和播放资源。
@interface TSDialPreviewView ()
// 生成预览时使用的表盘编辑状态。
@property (nonatomic, strong) TSDialEditorState *state;
// 确定屏幕比例、形状和圆角的设备参数。
@property (nonatomic, strong) TSPeripheralScreen *screen;
// 约束时间位置和颜色的样式配置。
@property (nonatomic, strong) TSCustomDialStyleConstraint *constraint;
// 普通预览的表带视图，AI 模式单独绘制表带。
@property (nonatomic, strong) UIView *strapView;
// 承载表盘屏幕的表壳视图。
@property (nonatomic, strong) UIView *watchView;
// 按实际屏幕形状裁切内容的容器。
@property (nonatomic, strong) UIView *screenView;
// 普通表壳的金属渐变图层。
@property (nonatomic, strong) CAGradientLayer *metalLayer;
// 普通预览的表冠视图。
@property (nonatomic, strong) UIView *crownView;
// 按屏幕比例填充的表盘背景图。
@property (nonatomic, strong) UIImageView *backgroundView;
// 独立叠加在背景上的时间图。
@property (nonatomic, strong) UIImageView *timeView;
// 预览左上角的实时展示标记。
@property (nonatomic, strong) UILabel *liveLabel;
// 当前素材名称标签。
@property (nonatomic, strong) UILabel *nameLabel;
// 当前表盘类型和播放进度说明。
@property (nonatomic, strong) UILabel *detailLabel;
// 请求放大表盘预览的按钮。
@property (nonatomic, strong) UIButton *expandButton;
@property (nonatomic, strong) UIButton *playButton;
@property (nonatomic, strong) UILabel *playLabel;
// 播放资源。
@property (nonatomic, strong) AVPlayer *player;
@property (nonatomic, strong) AVPlayerLayer *playerLayer;
@property (nonatomic, strong) NSURL *loadedVideoURL;
@property (nonatomic, copy) NSString *loadedVideoCrop;
// 播放合成还依赖成品画布，不能仅按源文件和裁剪字符串复用。
@property (nonatomic, assign) CGSize loadedVideoCanvasSize;
@property (nonatomic, strong) NSTimer *playbackTimer;
@property (nonatomic, strong) NSMutableArray<UILabel *> *textLabels;
@property (nonatomic, strong) NSMutableArray<UIImageView *> *gifViews;
@property (nonatomic, strong) NSMutableDictionary<NSString *, UIImage *> *gifImages;
// 瞬时播放游标不写入草稿。
@property (nonatomic, assign) NSUInteger displayedImage;
@property (nonatomic, assign) NSTimeInterval playbackElapsed;
@property (nonatomic, assign) BOOL suspended;
// 管理页成品模式不生成任何编辑器内容。
@property (nonatomic, assign) BOOL displaysInstalledImage;
// 无成品图时的明确占位。
@property (nonatomic, strong) UILabel *unavailableLabel;
@end

@implementation TSDialPreviewView

#pragma mark - 生命周期

// 预览部件始终使用一棵渲染树。
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        _playing = YES;
        _installedPreviewScale = 0.67;
        self.clipsToBounds = YES;
        [self addSubview:self.strapView];
        [self addSubview:self.crownView];
        [self addSubview:self.watchView];
        [self.watchView addSubview:self.screenView];
        [self.screenView addSubview:self.backgroundView];
        [self.screenView addSubview:self.timeView];
        [self.screenView addSubview:self.unavailableLabel];
        [self addSubview:self.liveLabel];
        [self addSubview:self.nameLabel];
        [self addSubview:self.detailLabel];
        [self addSubview:self.expandButton];
        [self addSubview:self.playButton];
        [self addSubview:self.playLabel];
    }
    return self;
}

// 释放播放器与定时器。
- (void)dealloc {
    [_playbackTimer invalidate];
    [_player pause];
}

// 使用与 HTML 一致的浅色径向预览背景。
- (void)drawRect:(CGRect)rect {
    CGContextRef context = UIGraphicsGetCurrentContext();
    if (self.aiWatchFaceMode) {
        [self drawAIWatchInContext:context];
        return;
    }
    NSArray *colors = @[(id)[TSDialEditorAppearance color:0xFCFCF8].CGColor,
                        (id)[TSDialEditorAppearance color:0xEDEFE5].CGColor];
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGGradientRef gradient = CGGradientCreateWithColors(space, (__bridge CFArrayRef)colors, NULL);
    CGPoint center = CGPointMake(CGRectGetMidX(rect), CGRectGetMidY(rect));
    CGContextDrawRadialGradient(context, gradient, center, 0, center, MAX(rect.size.width, rect.size.height) / 2, 3);
    CGGradientRelease(gradient);
    CGColorSpaceRelease(space);
}

// 屏幕保持真实比例，表壳随圆形和方形切换。
- (void)layoutSubviews {
    [super layoutSubviews];
    if (self.aiWatchFaceMode) {
        [self layoutAIWatch];
        return;
    }
    CGFloat width = CGRectGetWidth(self.bounds), height = CGRectGetHeight(self.bounds);
    BOOL round = self.screen.shape == eTSPeriphShapeCircle;
    BOOL video = self.state.draftType == TSDialDraftTypeVideo && !self.displaysInstalledImage;
    CGFloat factor = self.enlarged ? 1.05 : height < 220 ? 0.57 : 0.65;
    if (self.displaysInstalledImage) {
        factor = self.installedPreviewScale;
    }
    CGFloat watchWidth = (round ? 278 : 241) * factor;
    CGFloat watchHeight = round ? watchWidth : 295 * factor;
    CGFloat inset = (round ? 13 : 12) * factor;
    if ((!round || video) && self.screen.screenSize.width > 0 && self.screen.screenSize.height > 0) {
        CGFloat ratio = self.screen.screenSize.width / self.screen.screenSize.height;
        // 横屏同样应用预览缩放系数，避免表壳被可用宽度撑大。
        CGFloat maximumWidth = MIN(width - 50, 280 * factor);
        // 横屏上下各预留 50 点，避开顶部提示和底部名称、播放操作。
        CGFloat verticalPadding = ratio > 1.0 ? 100 : 35;
        CGFloat maximumHeight = MIN(height - verticalPadding, 295 * factor);
        watchWidth = maximumWidth;
        watchHeight = (watchWidth - inset * 2) / ratio + inset * 2;
        if (watchHeight > maximumHeight) {
            watchHeight = maximumHeight;
            watchWidth = (watchHeight - inset * 2) * ratio + inset * 2;
        }
    }
    self.watchView.frame = CGRectMake((width - watchWidth) / 2, (height - watchHeight) / 2, watchWidth, watchHeight);
    self.metalLayer.frame = self.watchView.bounds;
    CGFloat shellRadius = round ? watchWidth / 2 : 56 * factor;
    if (!round && self.screen.screenSize.width > 0 && self.screen.screenBorderRadius > 0) {
        CGFloat screenScale = (watchWidth - inset * 2) / self.screen.screenSize.width;
        shellRadius = self.screen.screenBorderRadius * screenScale + inset;
    }
    shellRadius = MIN(shellRadius, MIN(watchWidth, watchHeight) / 2);
    self.watchView.layer.cornerRadius = shellRadius;
    self.metalLayer.cornerRadius = self.watchView.layer.cornerRadius;
    self.strapView.frame = CGRectMake((width - 104 * factor / 0.65) / 2, (height - 235 * factor / 0.65) / 2,
                                     104 * factor / 0.65, 235 * factor / 0.65);
    self.strapView.layer.cornerRadius = 30;
    self.crownView.frame = CGRectMake(CGRectGetMaxX(self.watchView.frame) - 1,
                                     CGRectGetMinY(self.watchView.frame) + watchHeight * 0.34, 6, 23);
    self.screenView.frame = CGRectInset(self.watchView.bounds, inset, inset);
    CGFloat pixelScale = self.screen.screenSize.width > 0 ? CGRectGetWidth(self.screenView.bounds) / self.screen.screenSize.width : 1;
    self.screenView.layer.cornerRadius = round ? CGRectGetWidth(self.screenView.bounds) / 2 :
        self.screen.screenBorderRadius * pixelScale;
    self.backgroundView.frame = self.screenView.bounds;
    self.unavailableLabel.frame = CGRectInset(self.screenView.bounds, 12, 12);
    self.playerLayer.frame = self.screenView.bounds;
    if (video) {
        self.screenView.layer.cornerRadius = 0;
        UIBezierPath *path = [self videoCanvasPathInBounds:self.screenView.bounds];
        // 整个屏幕共用画布遮罩，避免黑色容器和边框露出圆形视频之外。
        CAShapeLayer *mask = [CAShapeLayer layer];
        mask.frame = self.screenView.bounds;
        mask.path = path.CGPath;
        self.screenView.layer.mask = mask;
    } else {
        self.screenView.layer.mask = nil;
    }
    [self layoutTime];
    [self layoutText];
    self.liveLabel.frame = CGRectMake(21, 16, 110, 25);
    self.expandButton.frame = CGRectMake(width - 65, 13, 48, 30);
    self.nameLabel.frame = CGRectMake(20, height - 45, width * 0.48, 15);
    self.detailLabel.frame = CGRectMake(20, height - 27, width * 0.55, 12);
    self.playButton.frame = CGRectMake(width - 105, height - 44, 29, 29);
    self.playLabel.frame = CGRectMake(width - 69, height - 39, 64, 20);
    self.liveLabel.hidden = self.enlarged;
    self.expandButton.hidden = self.enlarged;
    self.detailLabel.hidden = height < 220 && !self.enlarged;
    if (self.displaysInstalledImage) {
        self.liveLabel.hidden = YES;
        self.expandButton.hidden = YES;
        self.nameLabel.hidden = YES;
        self.detailLabel.hidden = YES;
        self.playButton.hidden = YES;
        self.playLabel.hidden = YES;
    }
}

#pragma mark - 公开方法

// AI 模式只替换表壳外观，不改变编辑器背景图、时间图的合成方式。
- (void)setAiWatchFaceMode:(BOOL)aiWatchFaceMode {
    if (_aiWatchFaceMode == aiWatchFaceMode) {
        return;
    }
    _aiWatchFaceMode = aiWatchFaceMode;
    self.contentMode = aiWatchFaceMode ? UIViewContentModeRedraw : UIViewContentModeScaleToFill;
    self.strapView.hidden = self.crownView.hidden = self.metalLayer.hidden = aiWatchFaceMode;
    self.watchView.layer.shadowOpacity = aiWatchFaceMode ? 0 : 0.25;
    self.screenView.layer.borderWidth = aiWatchFaceMode ? 0 : 1;
    self.screenView.isAccessibilityElement = aiWatchFaceMode;
    self.screenView.accessibilityIdentifier = aiWatchFaceMode ? @"AIWatchFace.localPreview" : nil;
    self.screenView.accessibilityLabel = aiWatchFaceMode ? @"手机表盘预览" : nil;
    self.screenView.accessibilityTraits = UIAccessibilityTraitImage;
    UIButton *expand = self.expandButton;
    [expand setTitle:aiWatchFaceMode ? nil : @"⌗ 放大" forState:UIControlStateNormal];
    UIImage *icon = aiWatchFaceMode ? [TSDialEditorAppearance icon:@"expand"] : nil;
    if (aiWatchFaceMode && !icon) {
        [expand setTitle:@"放大" forState:UIControlStateNormal];
    }
    if (icon) {
        // 仅缩小图标，保持 44 点的点击区域。
        UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(18, 18)];
        UIImage *glyph = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
            [icon drawInRect:CGRectMake(0, 0, 18, 18)];
        }];
        icon = [glyph imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];
    }
    [expand setImage:icon forState:UIControlStateNormal];
    expand.accessibilityIdentifier = aiWatchFaceMode ? @"AIWatchFace.expand" : nil;
    expand.tintColor = [TSDialEditorAppearance color:aiWatchFaceMode ? 0x4D5848 : 0x939888];
    self.nameLabel.hidden = aiWatchFaceMode || self.displaysInstalledImage;
    [self setNeedsDisplay];
    [self setNeedsLayout];
}

// 复用相同表壳和纹理，仅渲染设备成品预览。
- (void)configureWithInstalledImage:(UIImage *)image screen:(TSPeripheralScreen *)screen {
    [self suspend];
    self.displaysInstalledImage = YES;
    self.state = nil;
    self.constraint = nil;
    self.screen = screen;
    self.backgroundView.image = image;
    self.screenView.backgroundColor = [TSDialEditorAppearance color:0xE9ECE2];
    self.unavailableLabel.hidden = image != nil;
    self.timeView.hidden = YES;
    [self updateVideo];
    [self rebuildText];
    [self setNeedsLayout];
}

// 更新画面时保留播放器，避免调整颜色引起视频重新加载。
- (void)configureWithState:(TSDialEditorState *)state screen:(TSPeripheralScreen *)screen
               constraint:(TSCustomDialStyleConstraint *)constraint timeImage:(UIImage *)timeImage {
    self.displaysInstalledImage = NO;
    self.unavailableLabel.hidden = YES;
    self.nameLabel.hidden = NO;
    self.screenView.backgroundColor = UIColor.blackColor;
    self.state = state;
    self.screen = screen;
    self.constraint = constraint;
    self.displayedImage = state.images.count ? MIN(state.selectedImage, state.images.count - 1) : 0;
    NSDictionary *image = state.images.count ? state.images[self.displayedImage] : nil;
    self.backgroundView.image = image[@"image"];
    self.nameLabel.text = state.draftType == TSDialDraftTypeVideo ? @"视频表盘" :
        state.draftType == TSDialDraftTypeDanMu ? @"让心情动起来" : image[@"name"];
    self.detailLabel.text = [self detailText];
    self.timeView.image = [timeImage imageWithRenderingMode:constraint.allowColorTint ?
                           UIImageRenderingModeAlwaysTemplate : UIImageRenderingModeAlwaysOriginal];
    self.timeView.tintColor = [TSDialEditorAppearance colorFromHex:state.timeColor];
    self.timeView.hidden = !state.showsTime || !timeImage;
    self.playButton.hidden = self.playLabel.hidden = state.draftType == TSDialDraftTypeSingleImage;
    [self.playButton setImage:[TSDialEditorAppearance icon:self.isPlaying ? @"pause" : @"play"]
                    forState:UIControlStateNormal];
    self.playLabel.text = self.isPlaying ? @"正在预览" : @"已暂停";
    [self updateVideo];
    [self rebuildText];
    [self setNeedsLayout];
    [self resume];
}

// 播放选择由组件管理，与素材修改相互独立。
- (void)setPlaying:(BOOL)playing {
    _playing = playing;
    [self.playButton setImage:[TSDialEditorAppearance icon:playing ? @"pause" : @"play"]
                    forState:UIControlStateNormal];
    self.playLabel.text = playing ? @"正在预览" : @"已暂停";
    if (playing) {
        [self resume];
    } else {
        [self.player pause];
        [self.playbackTimer invalidate];
        self.playbackTimer = nil;
        for (UIImageView *imageView in self.gifViews) {
            [imageView stopAnimating];
        }
    }
}

// 退到后台或显示裁切页时停止资源消耗。
- (void)suspend {
    self.suspended = YES;
    [self.player pause];
    [self.playbackTimer invalidate];
    self.playbackTimer = nil;
    for (UIImageView *imageView in self.gifViews) {
        [imageView stopAnimating];
    }
}

// 恢复用户期望的播放状态。
- (void)resume {
    if (self.displaysInstalledImage) {
        return;
    }
    self.suspended = NO;
    if (!self.window || !self.isPlaying || UIApplication.sharedApplication.applicationState != UIApplicationStateActive) {
        return;
    }
    [self.player play];
    for (UIImageView *imageView in self.gifViews) {
        [imageView startAnimating];
    }
    if (!self.playbackTimer && self.state.draftType != TSDialDraftTypeSingleImage) {
        __weak typeof(self) weakSelf = self;
        self.playbackTimer = [NSTimer scheduledTimerWithTimeInterval:0.05 repeats:YES block:^(NSTimer *timer) {
            [weakSelf advancePlayback];
        }];
    }
}

#pragma mark - 私有方法

// 屏幕尺寸按实屏像素换算。放大时仅展示表盘，圆角同样跟随有效画布。
- (void)layoutAIWatch {
    CGFloat width = CGRectGetWidth(self.bounds);
    CGFloat height = CGRectGetHeight(self.bounds);
    CGSize canvas = self.screen.screenSize;
    BOOL round = self.screen.shape == eTSPeriphShapeCircle;
    CGFloat ratio = !round && canvas.width > 0 && canvas.height > 0 ? canvas.width / canvas.height : 1;
    CGFloat edge = self.enlarged ? 0 : MIN(14, MIN(width, height) * 0.065);
    CGFloat maxWidth = self.enlarged ? width : MIN(206, MAX(0, width - 95));
    CGFloat maxHeight = self.enlarged ? height : MAX(0, height * (ratio > 1 ? 0.74 : 0.8) - edge * 2);
    CGFloat screenWidth = MIN(maxWidth, maxHeight * ratio);
    CGFloat screenHeight = screenWidth / ratio;
    CGFloat scale = canvas.width > 0 ? screenWidth / canvas.width : 0;
    CGFloat radius = round ? screenWidth / 2 : MAX(0, self.screen.screenBorderRadius * scale);
    radius = MIN(radius, MIN(screenWidth, screenHeight) / 2);
    CGRect display = CGRectMake((width - screenWidth) / 2, (height - screenHeight) / 2, screenWidth, screenHeight);
    CGRect shell = CGRectInset(display, -edge, -edge);
    if (!CGRectEqualToRect(shell, self.watchView.frame) || self.screenView.layer.cornerRadius != radius) {
        [self setNeedsDisplay];
    }
    self.watchView.frame = shell;
    self.screenView.frame = CGRectInset(self.watchView.bounds, edge, edge);
    self.screenView.layer.cornerRadius = radius;
    self.screenView.layer.mask = nil;
    self.backgroundView.frame = self.screenView.bounds;
    self.unavailableLabel.frame = CGRectInset(self.screenView.bounds, 12, 12);
    [self layoutTime];
    self.liveLabel.hidden = self.nameLabel.hidden = self.detailLabel.hidden = YES;
    self.playButton.hidden = self.playLabel.hidden = YES;
    BOOL hideExpansion = self.enlarged || !self.onExpandRequested || !self.backgroundView.image;
    if (self.expandButton.hidden != hideExpansion) {
        [self setNeedsDisplay];
    }
    self.expandButton.hidden = hideExpansion;
    self.expandButton.frame = CGRectMake(width - 59, 9, 44, 44);
}

// 渐变始终限制在指定形状内，表带和金属外壳都不会写入用户的图片。
- (void)shadeShape:(UIBezierPath *)shape colors:(NSArray<NSNumber *> *)colors vertical:(BOOL)vertical {
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    [shape addClip];
    NSMutableArray *stops = [NSMutableArray arrayWithCapacity:colors.count];
    for (NSNumber *value in colors) {
        [stops addObject:(id)[TSDialEditorAppearance color:value.unsignedIntegerValue].CGColor];
    }
    CGGradientRef gradient = CGGradientCreateWithColors(NULL, (__bridge CFArrayRef)stops, NULL);
    CGRect bounds = shape.bounds;
    CGPoint end = vertical ? CGPointMake(CGRectGetMinX(bounds), CGRectGetMaxY(bounds)) :
        CGPointMake(CGRectGetMaxX(bounds), CGRectGetMinY(bounds));
    CGContextDrawLinearGradient(context, gradient, bounds.origin, end, 0);
    CGGradientRelease(gradient);
    CGContextRestoreGState(context);
}

// 表带两向交织纹理仅在表壳尺寸改变时重绘，切换时间位置只移动上层时间图。
- (void)drawAIWatchBand:(CGRect)bounds context:(CGContextRef)context {
    UIBezierPath *band = [UIBezierPath bezierPathWithRoundedRect:bounds cornerRadius:CGRectGetWidth(bounds) * 0.13];
    CGContextSaveGState(context);
    CGContextSetShadowWithColor(context, CGSizeMake(0, 6), 10, [UIColor colorWithWhite:0 alpha:0.23].CGColor);
    [[TSDialEditorAppearance color:0x80836E] setFill];
    [band fill];
    CGContextRestoreGState(context);
    [self shadeShape:band colors:@[@0x595F4C, @0xA5AA96, @0x989D89, @0xA1A691, @0x636955] vertical:NO];
    CGContextSaveGState(context);
    [band addClip];
    CGFloat top = CGRectGetMinY(bounds);
    CGFloat bottom = CGRectGetMaxY(bounds);
    CGFloat left = CGRectGetMinX(bounds);
    CGFloat right = CGRectGetMaxX(bounds);
    CGFloat diagonal = (right - left) * 0.74;
    for (NSUInteger index = 0; index < 2; index++) {
        UIBezierPath *thread = [UIBezierPath bezierPath];
        for (CGFloat offset = top - diagonal; offset < bottom; offset += 3) {
            [thread moveToPoint:CGPointMake(index ? right : left, offset)];
            [thread addLineToPoint:CGPointMake(index ? left : right, offset + diagonal)];
        }
        thread.lineWidth = index ? 1.4 : 1;
        UIColor *tint = [TSDialEditorAppearance color:index ? 0x333927 : 0xFFF8D6];
        [[tint colorWithAlphaComponent:index ? 0.39 : 0.49] setStroke];
        [thread stroke];
    }
    CGContextSetStrokeColorWithColor(context, [UIColor colorWithWhite:1 alpha:0.28].CGColor);
    CGContextStrokeRectWithWidth(context, CGRectInset(bounds, 6, -1), 1);
    CGContextStrokeRectWithWidth(context, CGRectInset(bounds, 8, -1), 1);
    CGRect overlap = CGRectInset(self.watchView.frame, -5, 1);
    CGContextSetShadowWithColor(context, CGSizeZero, 15, [UIColor colorWithWhite:0 alpha:0.9].CGColor);
    CGContextFillRect(context, overlap);
    CGContextRestoreGState(context);
}

// 侧键与橙色滚花表冠贴紧表壳右侧。
- (void)drawAIWatchCrown:(CGRect)shell context:(CGContextRef)context {
    CGFloat extent = CGRectGetHeight(shell);
    CGFloat right = CGRectGetMaxX(shell);
    CGRect crown = CGRectMake(right - 5, CGRectGetMinY(shell) + extent * 0.23, 12, extent * 0.25);
    CGRect key = CGRectMake(right - 3, CGRectGetMinY(shell) + extent * 0.56, 6, extent * 0.16);
    NSArray *metal = @[@0x484A48, @0xBFC1B8, @0x555753, @0x252621];
    [self shadeShape:[UIBezierPath bezierPathWithRoundedRect:key cornerRadius:3] colors:metal vertical:YES];
    UIBezierPath *knob = [UIBezierPath bezierPathWithRoundedRect:crown cornerRadius:5];
    [self shadeShape:knob colors:metal vertical:YES];
    CGContextSaveGState(context);
    [knob addClip];
    CGContextSetFillColorWithColor(context, [UIColor colorWithWhite:0 alpha:0.48].CGColor);
    for (CGFloat row = CGRectGetMinY(crown); row < CGRectGetMaxY(crown); row += 1.9) {
        CGContextFillRect(context, CGRectMake(right, row, 7, 0.95));
    }
    CGContextSetFillColorWithColor(context, [TSDialEditorAppearance color:0xDD6826].CGColor);
    CGContextFillRect(context, CGRectMake(right + 3, CGRectGetMinY(crown), 1.6, CGRectGetHeight(crown)));
    CGContextRestoreGState(context);
}

// 表壳沿实屏圆角扩展，保留窄金属边与深色玻璃压圈。
- (void)drawAIWatchInContext:(CGContextRef)context {
    CGRect shell = self.watchView.frame;
    [[TSDialEditorAppearance color:self.enlarged ? 0xFFFFFF : 0xF6F5F2] setFill];
    UIRectFill(self.bounds);
    if (self.enlarged || CGRectIsEmpty(shell)) {
        return;
    }
    CGPoint center = self.watchView.center;
    NSArray *colors = @[(id)[TSDialEditorAppearance color:0xFFFDF6].CGColor,
                        (id)[TSDialEditorAppearance color:0xE8EBE0].CGColor,
                        (id)[TSDialEditorAppearance color:0xF6F5F2].CGColor];
    CGGradientRef halo = CGGradientCreateWithColors(NULL, (__bridge CFArrayRef)colors, NULL);
    CGFloat haloRadius = MIN(CGRectGetWidth(self.bounds) / 2, CGRectGetHeight(self.bounds) * 0.62);
    CGContextDrawRadialGradient(context, halo, center, 0, center, haloRadius, 0);
    CGGradientRelease(halo);
    for (NSUInteger index = 0; index < 2; index++) {
        CGFloat radius = MIN(140, CGRectGetHeight(self.bounds) * 0.46) + index * 16;
        [[[TSDialEditorAppearance color:0xC4CBBB] colorWithAlphaComponent:index ? 0.14 : 0.27] setStroke];
        CGContextStrokeEllipseInRect(context, CGRectMake(center.x - radius, center.y - radius, radius * 2, radius * 2));
    }
    CGFloat bandWidth = CGRectGetWidth(shell) * 0.56;
    CGFloat bandHeight = MIN(271, CGRectGetHeight(self.bounds) * 0.90);
    [self drawAIWatchBand:CGRectMake(center.x - bandWidth / 2, center.y - bandHeight / 2, bandWidth, bandHeight)
                  context:context];
    [self drawAIWatchCrown:shell context:context];
    CGFloat radius = self.screenView.layer.cornerRadius + CGRectGetMinX(self.screenView.frame);
    UIBezierPath *body = [UIBezierPath bezierPathWithRoundedRect:shell cornerRadius:radius];
    CGContextSaveGState(context);
    CGContextSetShadowWithColor(context, CGSizeMake(0, 7), 10, [UIColor colorWithWhite:0 alpha:0.55].CGColor);
    [[TSDialEditorAppearance color:0x151716] setFill];
    [body fill];
    CGContextRestoreGState(context);
    [self shadeShape:body colors:@[@0x797B74, @0xD2D1C9, @0x888A84, @0xD8D8CF, @0x696A63] vertical:NO];
    [[TSDialEditorAppearance color:0x3D3F38] setStroke];
    [body stroke];
    UIBezierPath *glass = [UIBezierPath bezierPathWithRoundedRect:CGRectInset(shell, 3.5, 3.5)
                                                    cornerRadius:MAX(0, radius - 3.5)];
    [self shadeShape:glass colors:@[@0x303331, @0x111210, @0x050606, @0x171817] vertical:YES];
    [[TSDialEditorAppearance color:0x090A0A] setStroke];
    [glass stroke];
    if (!self.expandButton.hidden) {
        CGRect button = CGRectInset(self.expandButton.frame, 4.5, 4.5);
        [[UIColor colorWithWhite:1 alpha:0.79] setFill];
        CGContextFillEllipseInRect(context, button);
        [[TSDialEditorAppearance color:0xE7E8E0] setStroke];
        CGContextStrokeEllipseInRect(context, button);
    }
}

// 时间区域按设备像素等比换算。
- (void)layoutTime {
    CGSize target = self.screenView.bounds.size;
    CGSize source = self.constraint.screenSize;
    if (source.width <= 0 || source.height <= 0) {
        self.timeView.frame = CGRectZero;
        return;
    }
    for (TSCustomDialPositionOption *option in self.constraint.positions) {
        if (option.position == self.state.timePosition) {
            CGRect frame = option.frame;
            self.timeView.frame = CGRectMake(frame.origin.x * target.width / source.width,
                                            frame.origin.y * target.height / source.height,
                                            frame.size.width * target.width / source.width,
                                            frame.size.height * target.height / source.height);
            break;
        }
    }
}

// 每种类型自己的预览说明。
- (NSString *)detailText {
    switch (self.state.draftType) {
        case TSDialDraftTypeMultipleImage:
            return [NSString stringWithFormat:@"多图表盘 · %lu / %lu", self.displayedImage + 1, self.state.images.count];
        case TSDialDraftTypeVideo:
            return self.state.videoURL ? @"本机视频 · 片段循环预览" : @"选择视频后预览";
        case TSDialDraftTypeDanMu:
            return [NSString stringWithFormat:@"弹幕表盘 · %lu 条内容", self.state.textItems.count];
        default:
            return self.screen.shape == eTSPeriphShapeCircle ? @"单图表盘 · 圆形预览" : @"单图表盘 · 方形预览";
    }
}

// 新视频才重建播放对象，并保持填充比例及静音。
- (void)updateVideo {
    NSURL *url = self.state.draftType == TSDialDraftTypeVideo ? self.state.videoURL : nil;
    NSString *cropString = self.state.draftType == TSDialDraftTypeVideo ? self.state.images.firstObject[@"crop"] : nil;
    BOOL compositionMissing = cropString.length > 0 && self.screen.screenSize.width > 0 &&
        self.player.currentItem.videoComposition == nil;
    BOOL canvasChanged = !CGSizeEqualToSize(self.loadedVideoCanvasSize, self.screen.screenSize);
    if (![url isEqual:self.loadedVideoURL] || ![cropString isEqualToString:self.loadedVideoCrop] ||
        canvasChanged || compositionMissing) {
        [self.player pause];
        [self.playerLayer removeFromSuperlayer];
        self.loadedVideoURL = url;
        self.loadedVideoCrop = [cropString copy];
        self.loadedVideoCanvasSize = self.screen.screenSize;
        AVPlayerItem *item = url ? [AVPlayerItem playerItemWithURL:url] : nil;
        AVVideoComposition *videoComposition = item ? [self videoCompositionForAsset:item.asset cropString:cropString] : nil;
        item.videoComposition = videoComposition;
        self.player = item ? [AVPlayer playerWithPlayerItem:item] : nil;
        self.player.muted = YES;
        self.playerLayer = self.player ? [AVPlayerLayer playerLayerWithPlayer:self.player] : nil;
        self.playerLayer.videoGravity = videoComposition ? AVLayerVideoGravityResize : AVLayerVideoGravityResizeAspectFill;
        if (self.playerLayer) {
            [self.screenView.layer insertSublayer:self.playerLayer above:self.backgroundView.layer];
        }
    }
    NSTimeInterval current = CMTimeGetSeconds(self.player.currentTime);
    if (url && (current < self.state.videoStart || current >= self.state.videoEnd)) {
        [self.player seekToTime:CMTimeMakeWithSeconds(self.state.videoStart, 600)
               toleranceBefore:kCMTimeZero toleranceAfter:kCMTimeZero];
    }
}

// 仅视频使用成品画布的居中短边圆或像素圆角；照片和已安装表盘保持原有外形。
- (UIBezierPath *)videoCanvasPathInBounds:(CGRect)bounds {
    if (self.screen.shape == eTSPeriphShapeCircle) {
        CGFloat diameter = MIN(CGRectGetWidth(bounds), CGRectGetHeight(bounds));
        CGRect circle = CGRectMake(CGRectGetMidX(bounds) - diameter / 2,
                                   CGRectGetMidY(bounds) - diameter / 2, diameter, diameter);
        return [UIBezierPath bezierPathWithOvalInRect:circle];
    }
    CGFloat radius = self.screen.screenBorderRadius * CGRectGetWidth(bounds) / MAX(1, self.screen.screenSize.width);
    return [UIBezierPath bezierPathWithRoundedRect:bounds
        cornerRadius:MAX(0, MIN(radius, MIN(CGRectGetWidth(bounds), CGRectGetHeight(bounds)) / 2))];
}

// 预览播放器使用与安装导出相同的空间裁切区域。
- (AVVideoComposition *)videoCompositionForAsset:(AVAsset *)asset cropString:(NSString *)cropString {
    AVAssetTrack *track = [asset tracksWithMediaType:AVMediaTypeVideo].firstObject;
    CGSize target = self.screen.screenSize;
    CGRect crop = CGRectFromString(cropString ?: NSStringFromCGRect(CGRectZero));
    BOOL hasCrop = track && target.width > 0 && target.height > 0 && crop.size.width > 0 && crop.size.height > 0 &&
        crop.origin.x >= 0 && crop.origin.y >= 0 && CGRectGetMaxX(crop) <= 1.001 && CGRectGetMaxY(crop) <= 1.001;
    if (!hasCrop) {
        return nil;
    }
    CGRect rotated = CGRectApplyAffineTransform((CGRect){CGPointZero, track.naturalSize}, track.preferredTransform);
    CGRect cropRect = CGRectMake(crop.origin.x * CGRectGetWidth(rotated), crop.origin.y * CGRectGetHeight(rotated),
                                  crop.size.width * CGRectGetWidth(rotated), crop.size.height * CGRectGetHeight(rotated));
    CGFloat horizontalScale = target.width / cropRect.size.width;
    CGFloat verticalScale = target.height / cropRect.size.height;
    CGAffineTransform transform = track.preferredTransform;
    transform.tx -= CGRectGetMinX(rotated);
    transform.ty -= CGRectGetMinY(rotated);
    transform.a *= horizontalScale;
    transform.b *= verticalScale;
    transform.c *= horizontalScale;
    transform.d *= verticalScale;
    transform.tx = (transform.tx - CGRectGetMinX(cropRect)) * horizontalScale;
    transform.ty = (transform.ty - CGRectGetMinY(cropRect)) * verticalScale;
    AVMutableVideoCompositionLayerInstruction *layer = [AVMutableVideoCompositionLayerInstruction
        videoCompositionLayerInstructionWithAssetTrack:track];
    [layer setTransform:transform atTime:kCMTimeZero];
    AVMutableVideoCompositionInstruction *instruction = [AVMutableVideoCompositionInstruction videoCompositionInstruction];
    instruction.timeRange = CMTimeRangeMake(kCMTimeZero, asset.duration);
    instruction.layerInstructions = @[layer];
    AVMutableVideoComposition *composition = [AVMutableVideoComposition videoComposition];
    composition.renderSize = target;
    composition.frameDuration = CMTimeMake(1, 30);
    composition.instructions = @[instruction];
    return composition;
}

// 播放推进不修改草稿选择或脏标记。
- (void)advancePlayback {
    if (!self.window || self.suspended || !self.isPlaying ||
        UIApplication.sharedApplication.applicationState != UIApplicationStateActive) {
        return;
    }
    self.playbackElapsed += 0.05;
    if (self.state.draftType == TSDialDraftTypeMultipleImage && self.state.images.count &&
        self.playbackElapsed >= self.state.interval) {
        self.playbackElapsed = 0;
        self.displayedImage = (self.displayedImage + 1) % self.state.images.count;
        self.backgroundView.image = self.state.images[self.displayedImage][@"image"];
        self.nameLabel.text = self.state.images[self.displayedImage][@"name"];
        self.detailLabel.text = [self detailText];
    } else if (self.state.draftType == TSDialDraftTypeVideo) {
        [self updateVideo];
        if (self.player.rate == 0) {
            [self.player play];
        }
    } else if (self.state.draftType == TSDialDraftTypeDanMu) {
        [self layoutText];
    }
}

// 播放暂停按钮。
- (void)togglePlayback {
    self.playing = !self.isPlaying;
}

// 放大由宿主呈现。
- (void)expandPreview {
    if (self.onExpandRequested) {
        self.onExpandRequested();
    }
}

// 更新弹幕内容，动画位置继续使用已有播放时间。
- (void)rebuildText {
    for (UIView *view in self.textLabels) {
        [view removeFromSuperview];
    }
    for (UIView *view in self.gifViews) {
        [view removeFromSuperview];
    }
    self.textLabels = [NSMutableArray array];
    self.gifViews = [NSMutableArray array];
    if (self.state.draftType != TSDialDraftTypeDanMu) {
        return;
    }
    for (NSUInteger index = 0; index < self.state.textItems.count; index++) {
        NSDictionary *item = self.state.textItems[index];
        UILabel *label = [TSDialEditorAppearance label:[item[@"text"] length] ? item[@"text"] : @"输入你的弹幕"
                                                size:22 color:0xF4F6C3];
        label.textColor = [TSDialEditorAppearance colorFromHex:item[@"color"]];
        [self.screenView addSubview:label];
        [self.textLabels addObject:label];
        NSString *path = item[@"gif"];
        if (path.length && index == self.state.selectedText) {
            UIImage *image = [self animatedGIFAtPath:path];
            if (image) {
                UIImageView *imageView = [[UIImageView alloc] init];
                imageView.image = image.images.firstObject ?: image;
                imageView.animationImages = image.images;
                imageView.animationDuration = image.duration;
                imageView.contentMode = UIViewContentModeScaleAspectFit;
                [self.screenView addSubview:imageView];
                [self.gifViews addObject:imageView];
            }
        }
    }
}

// 高度百分比以完整屏幕为基准，文字受圆形遮罩裁切。
- (void)layoutText {
    CGFloat width = CGRectGetWidth(self.screenView.bounds);
    CGFloat height = CGRectGetHeight(self.screenView.bounds);
    CGFloat reference = self.screen.shape == eTSPeriphShapeCircle ? 252 : 217;
    CGFloat scale = width / reference;
    for (NSUInteger index = 0; index < self.textLabels.count; index++) {
        NSDictionary *item = self.state.textItems[index];
        UILabel *label = self.textLabels[index];
        label.font = [UIFont systemFontOfSize:[item[@"size"] doubleValue] * scale weight:UIFontWeightBold];
        CGSize textSize = [label sizeThatFits:CGSizeMake(CGFLOAT_MAX, 100)];
        CGFloat distance = width + textSize.width;
        CGFloat offset = fmod((self.playbackElapsed + index * 1.4) * [item[@"speed"] doubleValue] * scale,
                              MAX(1, distance));
        CGFloat horizontal = [item[@"right"] boolValue] ? -textSize.width + offset : width - offset;
        label.frame = CGRectMake(horizontal, height * [item[@"position"] doubleValue] / 100,
                                 textSize.width, textSize.height);
    }
    for (UIImageView *imageView in self.gifViews) {
        CGFloat side = 45 * scale;
        imageView.frame = CGRectMake((width - side) / 2, (height - side) / 2, side, side);
    }
}

// 预览解码使用缩略帧，造包按同一显示比例生成独立动画副本。
- (UIImage *)animatedGIFAtPath:(NSString *)path {
    if (!self.gifImages) {
        self.gifImages = [NSMutableDictionary dictionary];
    }
    if (self.gifImages[path]) {
        return self.gifImages[path];
    }
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path], NULL);
    if (!source) {
        return nil;
    }
    NSMutableArray<UIImage *> *frames = [NSMutableArray array];
    NSTimeInterval duration = 0;
    for (NSUInteger index = 0; index < CGImageSourceGetCount(source); index++) {
        @autoreleasepool {
            NSDictionary *properties = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(source, index, NULL));
            NSDictionary *gif = properties[(NSString *)kCGImagePropertyGIFDictionary];
            NSNumber *delay = gif[(NSString *)kCGImagePropertyGIFUnclampedDelayTime] ?: gif[(NSString *)kCGImagePropertyGIFDelayTime];
            NSTimeInterval frameDuration = MAX(0.02, delay ? delay.doubleValue : 0.1);
            NSDictionary *options = @{(NSString *)kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                                       (NSString *)kCGImageSourceThumbnailMaxPixelSize:@128};
            CGImageRef frame = CGImageSourceCreateThumbnailAtIndex(source, index, (__bridge CFDictionaryRef)options);
            if (frame) {
                UIImage *image = [UIImage imageWithCGImage:frame];
                NSUInteger ticks = MAX(1, lround(frameDuration / 0.02));
                for (NSUInteger tick = 0; tick < ticks; tick++) {
                    [frames addObject:image];
                }
                duration += ticks * 0.02;
                CGImageRelease(frame);
            }
        }
    }
    CFRelease(source);
    UIImage *image = frames.count ? [UIImage animatedImageWithImages:frames duration:duration] : nil;
    if (image) {
        self.gifImages[path] = image;
    }
    return image;
}

#pragma mark - 属性懒加载

// 缺少成品图时不伪造时间或风景。
- (UILabel *)unavailableLabel {
    if (!_unavailableLabel) {
        _unavailableLabel = [TSDialEditorAppearance label:@"暂无预览" size:12 color:0x8E9984];
        _unavailableLabel.textAlignment = NSTextAlignmentCenter;
        _unavailableLabel.hidden = YES;
    }
    return _unavailableLabel;
}

// 浅色纹理表带。
- (UIView *)strapView {
    if (!_strapView) {
        _strapView = [[UIView alloc] init];
        _strapView.backgroundColor = [TSDialEditorAppearance color:0xE4E4DB];
        _strapView.layer.borderWidth = 1;
        _strapView.layer.borderColor = [TSDialEditorAppearance color:0xD1D2C7].CGColor;
        for (NSUInteger index = 0; index < 22; index++) {
            UIView *stripe = [[UIView alloc] initWithFrame:CGRectMake(index * 5, 0, 1, 400)];
            stripe.backgroundColor = [UIColor colorWithWhite:1 alpha:0.16];
            [_strapView addSubview:stripe];
        }
        _strapView.clipsToBounds = YES;
    }
    return _strapView;
}

// 金属表壳渐变与柔和阴影。
- (UIView *)watchView {
    if (!_watchView) {
        _watchView = [[UIView alloc] init];
        _watchView.layer.shadowColor = [TSDialEditorAppearance color:0x444A30].CGColor;
        _watchView.layer.shadowOpacity = 0.25;
        _watchView.layer.shadowRadius = 10;
        _watchView.layer.shadowOffset = CGSizeMake(0, 10);
        _metalLayer = [CAGradientLayer layer];
        _metalLayer.colors = @[(id)[TSDialEditorAppearance color:0xB9BBB0].CGColor,
                              (id)[TSDialEditorAppearance color:0x242620].CGColor,
                              (id)[TSDialEditorAppearance color:0x777B6C].CGColor];
        _metalLayer.startPoint = CGPointZero;
        _metalLayer.endPoint = CGPointMake(1, 1);
        _metalLayer.borderWidth = 2;
        _metalLayer.borderColor = [TSDialEditorAppearance color:0x33372A].CGColor;
        [_watchView.layer addSublayer:_metalLayer];
    }
    return _watchView;
}

// 所有叠层共用一个屏幕遮罩。
- (UIView *)screenView {
    if (!_screenView) {
        _screenView = [[UIView alloc] init];
        _screenView.clipsToBounds = YES;
        _screenView.backgroundColor = UIColor.blackColor;
        _screenView.layer.borderWidth = 1;
        _screenView.layer.borderColor = [TSDialEditorAppearance color:0x141A13].CGColor;
    }
    return _screenView;
}

// 表冠。
- (UIView *)crownView {
    if (!_crownView) {
        _crownView = [[UIView alloc] init];
        _crownView.backgroundColor = [TSDialEditorAppearance color:0x424639];
        _crownView.layer.cornerRadius = 2;
    }
    return _crownView;
}

// 背景填充不拉伸。
- (UIImageView *)backgroundView {
    if (!_backgroundView) {
        _backgroundView = [[UIImageView alloc] init];
        _backgroundView.contentMode = UIViewContentModeScaleAspectFill;
        _backgroundView.clipsToBounds = YES;
    }
    return _backgroundView;
}

// 设备样式图片叠层。
- (UIImageView *)timeView {
    if (!_timeView) {
        _timeView = [[UIImageView alloc] init];
        _timeView.contentMode = UIViewContentModeScaleToFill;
    }
    return _timeView;
}

// 左上实时预览标记。
- (UILabel *)liveLabel {
    if (!_liveLabel) {
        _liveLabel = [TSDialEditorAppearance label:@"L I V E  P R E V I E W" size:8 color:0x9A9E90];
        _liveLabel.font = [UIFont systemFontOfSize:8 weight:UIFontWeightSemibold];
    }
    return _liveLabel;
}

// 当前素材名。
- (UILabel *)nameLabel {
    if (!_nameLabel) {
        _nameLabel = [TSDialEditorAppearance label:@"" size:10 color:0x252823];
    }
    return _nameLabel;
}

// 当前类型及播放进度说明。
- (UILabel *)detailLabel {
    if (!_detailLabel) {
        _detailLabel = [TSDialEditorAppearance label:@"" size:8 color:0x9A9F90];
    }
    return _detailLabel;
}

// 右上放大按钮。
- (UIButton *)expandButton {
    if (!_expandButton) {
        _expandButton = [UIButton buttonWithType:UIButtonTypeSystem];
        [_expandButton setTitle:@"⌗ 放大" forState:UIControlStateNormal];
        _expandButton.titleLabel.font = [UIFont systemFontOfSize:10];
        _expandButton.tintColor = [TSDialEditorAppearance color:0x939888];
        _expandButton.accessibilityLabel = @"放大表盘预览";
        [_expandButton addTarget:self action:@selector(expandPreview) forControlEvents:UIControlEventTouchUpInside];
    }
    return _expandButton;
}

// 动态播放圆按钮。
- (UIButton *)playButton {
    if (!_playButton) {
        _playButton = [UIButton buttonWithType:UIButtonTypeSystem];
        _playButton.backgroundColor = [UIColor colorWithWhite:1 alpha:0.75];
        _playButton.layer.cornerRadius = 14.5;
        _playButton.tintColor = [TSDialEditorAppearance color:0x616B55];
        _playButton.imageEdgeInsets = UIEdgeInsetsMake(8, 8, 8, 8);
        _playButton.accessibilityLabel = @"播放或暂停动态预览";
        [_playButton addTarget:self action:@selector(togglePlayback) forControlEvents:UIControlEventTouchUpInside];
    }
    return _playButton;
}

// 播放状态。
- (UILabel *)playLabel {
    if (!_playLabel) {
        _playLabel = [TSDialEditorAppearance label:@"正在预览" size:9 color:0x93958E];
    }
    return _playLabel;
}

@end
