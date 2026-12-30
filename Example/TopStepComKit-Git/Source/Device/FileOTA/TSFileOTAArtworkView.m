//
//  TSFileOTAArtworkView.m
//  TopStepComKit-Git_Example
//

#import "TSFileOTAArtworkView.h"

#import <QuartzCore/QuartzCore.h>

#import "TSFileOTATheme.h"

// 传输环的刻度和读数使用当前配色，渐变和端点单独做动画。
@interface TSFileOTAGaugeView : UIView

// 当前百分比，负值表示等待首次进度。
@property (nonatomic, assign) NSInteger progress;
// 沿纵向渐变的传输弧。
@property (nonatomic, strong) CAGradientLayer *gradient;
// 限定已传输区域的遮罩。
@property (nonatomic, strong) CAShapeLayer *arc;
// 绕表心旋转的端点容器。
@property (nonatomic, strong) CALayer *pointer;
// 标出传输弧末端的圆点。
@property (nonatomic, strong) CALayer *dot;

@end

@implementation TSFileOTAGaugeView

#pragma mark - 生命周期

// 复用同一组图层，进度变化时不重建视图。
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        _progress = -1;
        self.opaque = NO;
        self.contentMode = UIViewContentModeRedraw;
        self.isAccessibilityElement = YES;
        self.accessibilityLabel = NSLocalizedString(@"ota.phase.transfer", nil);
        self.accessibilityTraits = UIAccessibilityTraitUpdatesFrequently;
        _arc = [CAShapeLayer layer];
        _arc.fillColor = nil;
        _arc.strokeColor = UIColor.blackColor.CGColor;
        _arc.lineCap = kCALineCapRound;
        _gradient = [CAGradientLayer layer];
        _gradient.hidden = YES;
        _gradient.mask = _arc;
        [self.layer addSublayer:_gradient];
        _pointer = [CALayer layer];
        _pointer.hidden = YES;
        _dot = [CALayer layer];
        [_pointer addSublayer:_dot];
        [self.layer addSublayer:_pointer];
    }
    return self;
}

// 按原型的 240 点画布缩放，刻度外沿始终位于视图内。
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat side = CGRectGetWidth(self.bounds);
    CGFloat scale = side / 240;
    UIColor *endColor = TSAdaptiveColor(TSOTAColor(0x19B7A2), TSOTAColor(0x169F9F));
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    self.gradient.frame = self.bounds;
    self.gradient.colors = @[(__bridge id)TSOTAAccentColor().CGColor, (__bridge id)endColor.CGColor];
    self.arc.frame = self.bounds;
    self.arc.path = [UIBezierPath bezierPathWithArcCenter:CGPointMake(side / 2, side / 2)
                                                   radius:94 * scale
                                               startAngle:-M_PI_2
                                                 endAngle:3 * M_PI_2
                                                clockwise:YES].CGPath;
    self.arc.lineWidth = 11 * scale;
    self.pointer.bounds = self.bounds;
    self.pointer.position = CGPointMake(side / 2, side / 2);
    self.dot.bounds = CGRectMake(0, 0, 5.6 * scale, 5.6 * scale);
    self.dot.position = CGPointMake(side / 2, 26 * scale);
    self.dot.cornerRadius = 2.8 * scale;
    self.dot.backgroundColor = TSOTAOnAccentColor().CGColor;
    [CATransaction commit];
}

// 更新深浅模式下的图层颜色和读数。
- (void)traitCollectionDidChange:(UITraitCollection *)previousTraitCollection {
    [super traitCollectionDidChange:previousTraitCollection];
    [self setNeedsLayout];
    [self setNeedsDisplay];
}

#pragma mark - 私有方法

// 从当前可见弧长继续过渡，首次进入或重进时直接显示快照。
- (void)setProgress:(NSInteger)progress {
    if (_progress == progress) {
        return;
    }
    CGFloat start = self.arc.presentationLayer ? self.arc.presentationLayer.strokeEnd : self.arc.strokeEnd;
    CGFloat end = MAX(0, progress) / 100.0;
    BOOL animated = _progress >= 0 && progress > _progress && self.window && !UIAccessibilityIsReduceMotionEnabled();
    _progress = progress;
    self.accessibilityValue = progress >= 0 ? [NSString stringWithFormat:@"%ld%%", (long)progress] : nil;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self.arc removeAllAnimations];
    [self.pointer removeAllAnimations];
    self.arc.strokeEnd = end;
    self.pointer.transform = CATransform3DMakeRotation(end * 2 * M_PI, 0, 0, 1);
    self.pointer.hidden = progress <= 0;
    self.gradient.hidden = progress <= 0;
    if (animated) {
        [self animateLayer:self.arc keyPath:@"strokeEnd" from:start to:end];
        [self animateLayer:self.pointer keyPath:@"transform.rotation.z" from:start * 2 * M_PI to:end * 2 * M_PI];
    }
    [CATransaction commit];
    [self setNeedsDisplay];
}

// 使用统一时长和曲线使弧长与指针同步。
- (void)animateLayer:(CALayer *)layer keyPath:(NSString *)keyPath from:(CGFloat)start to:(CGFloat)end {
    CABasicAnimation *animation = [CABasicAnimation animationWithKeyPath:keyPath];
    animation.fromValue = @(start);
    animation.toValue = @(end);
    animation.duration = 0.32;
    animation.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];
    [layer addAnimation:animation forKey:keyPath];
}

// 绘制 60 道刻度、底环和共用基线的百分比。
- (void)drawRect:(CGRect)rect {
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGFloat scale = CGRectGetWidth(self.bounds) / 240;
    CGContextScaleCTM(context, scale, scale);
    CGContextTranslateCTM(context, 120, 120);
    CGContextSetStrokeColorWithColor(context, [TSOTASecondaryColor() colorWithAlphaComponent:0.42].CGColor);
    CGContextSetLineWidth(context, 1.1);
    for (NSInteger index = 0; index < 60; index++) {
        CGContextMoveToPoint(context, 0, -115);
        CGContextAddLineToPoint(context, 0, index % 5 == 0 ? -107 : -111);
        CGContextRotateCTM(context, M_PI / 30);
    }
    CGContextStrokePath(context);
    CGContextSetStrokeColorWithColor(context, TSOTALineColor().CGColor);
    CGContextSetLineWidth(context, 11);
    CGContextStrokeEllipseInRect(context, CGRectMake(-94, -94, 188, 188));

    NSString *number = self.progress < 0 ? @"—" : @(self.progress).stringValue;
    UIFont *digits = [UIFont monospacedDigitSystemFontOfSize:65 weight:UIFontWeightSemibold];
    NSMutableAttributedString *label = [[NSMutableAttributedString alloc] initWithString:number attributes:@{
        NSFontAttributeName: digits, NSForegroundColorAttributeName: TSOTAInkColor(), NSKernAttributeName: @(-3.5)
    }];
    if (self.progress >= 0) {
        [label appendAttributedString:[[NSAttributedString alloc] initWithString:@" %" attributes:@{
            NSFontAttributeName: [UIFont systemFontOfSize:31 weight:UIFontWeightMedium],
            NSForegroundColorAttributeName: TSOTAInkColor()
        }]];
    }
    [label drawAtPoint:CGPointMake(-label.size.width / 2, -digits.ascender + digits.capHeight / 2)];
}

@end

// 对任意封闭路径按设计稿的渐变停靠点着色。
static void TSOTAFillGradient(UIBezierPath *path, CGPoint start, CGPoint end,
                              NSArray<UIColor *> *colors, const CGFloat *locations) {
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    [path addClip];
    NSMutableArray *stops = [NSMutableArray arrayWithCapacity:colors.count];
    for (UIColor *color in colors) {
        [stops addObject:(__bridge id)color.CGColor];
    }
    CGGradientRef gradient = CGGradientCreateWithColors(NULL, (__bridge CFArrayRef)stops, locations);
    CGContextDrawLinearGradient(context, gradient, start, end,
                                kCGGradientDrawsBeforeStartLocation | kCGGradientDrawsAfterEndLocation);
    CGGradientRelease(gradient);
    CGContextRestoreGState(context);
}

// 表带形状同时用作纹路裁剪和投影轮廓。
static UIBezierPath *TSOTAWatchBand(void) {
    UIBezierPath *band = [UIBezierPath bezierPath];
    [band moveToPoint:CGPointMake(30, 59)];
    [band addCurveToPoint:CGPointMake(49, 5) controlPoint1:CGPointMake(45, 51) controlPoint2:CGPointMake(38, 7)];
    [band addQuadCurveToPoint:CGPointMake(131, 5) controlPoint:CGPointMake(90, 1)];
    [band addCurveToPoint:CGPointMake(150, 59) controlPoint1:CGPointMake(142, 7) controlPoint2:CGPointMake(135, 51)];
    [band addLineToPoint:CGPointMake(150, 173)];
    [band addCurveToPoint:CGPointMake(131, 227)
            controlPoint1:CGPointMake(135, 181) controlPoint2:CGPointMake(142, 225)];
    [band addQuadCurveToPoint:CGPointMake(49, 227) controlPoint:CGPointMake(90, 231)];
    [band addCurveToPoint:CGPointMake(30, 173) controlPoint1:CGPointMake(38, 225) controlPoint2:CGPointMake(45, 181)];
    [band closePath];
    return band;
}

@interface TSFileOTAArtworkView ()

// 传输时单独更新进度环，不重绘手表。
@property (nonatomic, strong) TSFileOTAGaugeView *gauge;
// 表盘检查、等待和取消阶段的旋转弧。
@property (nonatomic, strong) CAShapeLayer *spinner;

@end

@implementation TSFileOTAArtworkView

#pragma mark - 生命周期

// 按纯代码布局创建画布，装饰图形由相邻标题说明。
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        _progress = -1;
        self.opaque = NO;
        self.contentMode = UIViewContentModeRedraw;
        self.isAccessibilityElement = NO;
        self.userInteractionEnabled = NO;
        self.layer.shadowColor = TSOTAColor(0x002D33).CGColor;
        [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(motionDidChange:)
                                                     name:UIAccessibilityReduceMotionStatusDidChangeNotification
                                                   object:nil];
    }
    return self;
}

// 离开窗口时及时停止旋转。
- (void)didMoveToWindow {
    [super didMoveToWindow];
    [self updateRotation];
}

// 移除减少动态效果的监听。
- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

// 表盘和外壳使用同一缩放比例，避免横屏或缩略图变形。
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat side = MIN(CGRectGetWidth(self.bounds), CGRectGetHeight(self.bounds));
    CGPoint center = CGPointMake(CGRectGetMidX(self.bounds), CGRectGetMidY(self.bounds));
    CGFloat scale = [self watchScale];
    BOOL transfer = self.phase == TSFileOTAPhaseTransferring;
    BOOL watch = !transfer && ![self resultColor];
    _gauge.hidden = !transfer;
    if (transfer) {
        self.gauge.bounds = CGRectMake(0, 0, side, side);
        self.gauge.center = center;
        self.gauge.hidden = NO;
    }
    self.layer.shadowOpacity = watch ? (scale < 0.3 ? 0.14 : 0.23) : 0;
    if (watch) {
        UIBezierPath *outline = TSOTAWatchBand();
        [outline appendPath:[UIBezierPath bezierPathWithRoundedRect:CGRectMake(21.5, 38, 137, 156) cornerRadius:40]];
        [outline applyTransform:CGAffineTransformMake(scale, 0, 0, scale,
                                                     center.x - 90 * scale, center.y - 116 * scale)];
        self.layer.shadowPath = outline.CGPath;
        self.layer.shadowOffset = CGSizeMake(0, 10 * scale);
        self.layer.shadowRadius = 10 * scale;
    }
    if ([self showsSpinner]) {
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        self.spinner.bounds = CGRectMake(0, 0, 96 * scale, 96 * scale);
        self.spinner.position = center;
        self.spinner.lineWidth = 6 * scale;
        self.spinner.path = [UIBezierPath bezierPathWithArcCenter:CGPointMake(48 * scale, 48 * scale)
                                                           radius:45 * scale
                                                       startAngle:0 endAngle:86.0 / 45 clockwise:YES].CGPath;
        [CATransaction commit];
    }
    [self updateRotation];
}

// 切换外观时重画结果底色和图标。
- (void)traitCollectionDidChange:(UITraitCollection *)previousTraitCollection {
    [super traitCollectionDidChange:previousTraitCollection];
    [self setNeedsDisplay];
}

#pragma mark - 公开方法

// 切换阶段时同步切换信息层，清除上一轮的弧长动画。
- (void)setPhase:(TSFileOTAPhase)phase {
    if (_phase == phase) {
        return;
    }
    _phase = phase;
    if (phase == TSFileOTAPhaseTransferring) {
        self.gauge.progress = self.progress;
    } else {
        _gauge.progress = -1;
    }
    [self setNeedsLayout];
    [self setNeedsDisplay];
}

// 将非法进度作为未知值处理，传输外不更新隐藏的进度环。
- (void)setProgress:(NSInteger)progress {
    _progress = progress < 0 || progress > 100 ? -1 : progress;
    if (self.phase == TSFileOTAPhaseTransferring) {
        self.gauge.progress = _progress;
    }
}

#pragma mark - 私有方法

// 主图上下各留七点，缩略图充分利用可用高度。
- (CGFloat)watchScale {
    CGFloat height = CGRectGetHeight(self.bounds);
    CGFloat inset = height > 64 ? 14 : 0;
    return MIN(CGRectGetWidth(self.bounds) / 180, (height - inset) / 232);
}

// 只有异步等待阶段需要转动表盘。
- (BOOL)showsSpinner {
    return self.phase == TSFileOTAPhaseChecking || self.phase == TSFileOTAPhaseWaiting ||
        self.phase == TSFileOTAPhaseCancelling;
}

// 关闭动态效果时仍保留静态弧和居中图标。
- (void)updateRotation {
    _spinner.hidden = ![self showsSpinner];
    if (!self.window || ![self showsSpinner] || UIAccessibilityIsReduceMotionEnabled()) {
        [_spinner removeAnimationForKey:@"spin"];
        return;
    }
    if (![self.spinner animationForKey:@"spin"]) {
        CABasicAnimation *rotation = [CABasicAnimation animationWithKeyPath:@"transform.rotation.z"];
        rotation.fromValue = @0;
        rotation.toValue = @(2 * M_PI);
        rotation.duration = 1.35;
        rotation.repeatCount = HUGE_VALF;
        [self.spinner addAnimation:rotation forKey:@"spin"];
    }
}

// 根据任务结果选择语义色，非结果画面返回空。
- (UIColor *)resultColor {
    switch (self.phase) {
        case TSFileOTAPhaseFailed:
        case TSFileOTAPhaseInvalidFile:
            return TSOTADangerColor();
        case TSFileOTAPhaseBusy:
        case TSFileOTAPhaseLowBattery:
            return TSOTAWarningColor();
        case TSFileOTAPhaseCancelled:
            return TSOTASecondaryColor();
        default:
            return nil;
    }
}

// 将独立的图标或手表画布置于可用区域中心。
- (void)drawRect:(CGRect)rect {
    if (self.phase == TSFileOTAPhaseTransferring) {
        return;
    }
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextTranslateCTM(context, CGRectGetMidX(self.bounds), CGRectGetMidY(self.bounds));
    UIColor *tone = [self resultColor];
    if (tone) {
        CGFloat size = MIN(108, MIN(CGRectGetWidth(self.bounds), CGRectGetHeight(self.bounds) * 0.76));
        CGRect circle = CGRectMake(-size / 2, -size / 2, size, size);
        [TSOTACardColor() setFill];
        CGContextFillEllipseInRect(context, circle);
        [[tone colorWithAlphaComponent:0.1] setFill];
        CGContextFillEllipseInRect(context, circle);
        [self drawSymbolWithColor:tone size:size * 0.44 lineWidth:1.7];
        return;
    }
    CGFloat scale = [self watchScale];
    CGContextScaleCTM(context, scale, scale);
    CGContextTranslateCTM(context, -90, -116);
    [self drawBand];
    [self drawCase];
    [self drawDisplay];
    CGContextTranslateCTM(context, 90, 116);
    [self drawFace];
}

// 在渐变带面叠加明暗纱线、表壳遮光和边缘缝线。
- (void)drawBand {
    UIBezierPath *band = TSOTAWatchBand();
    TSOTAFillGradient(band, CGPointMake(30, 0), CGPointMake(150, 0),
                      @[TSOTAColor(0x07282F), TSOTAColor(0x356A6F), TSOTAColor(0x164C52),
                        TSOTAColor(0x357678), TSOTAColor(0x1C515A), TSOTAColor(0x104048),
                        TSOTAColor(0x061D28)], (CGFloat[]){0, 0.05, 0.1, 0.4, 0.8, 0.95, 1});
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    [band addClip];
    // 仅绘制露出表壳的两端，缩略图忽略亚像素纱线。
    if ([self watchScale] > 0.3) {
        for (NSInteger index = 0; index < 2; index++) {
            CGFloat origin = index == 0 ? 0 : 180;
            CGContextSetLineDash(context, 0, NULL, 0);
            for (NSInteger row = 0; row < 2; row++) {
                UIColor *thread = row == 0 ? TSOTAColor(0xD2E4FF) : TSOTAColor(0x071935);
                [[thread colorWithAlphaComponent:row == 0 ? 0.36 : 0.45] setStroke];
                CGContextSetLineWidth(context, row == 0 ? 0.55 : 0.85);
                for (CGFloat offset = origin + row; offset < origin + 52; offset += 2) {
                    CGContextMoveToPoint(context, 30, offset);
                    CGContextAddLineToPoint(context, 150, offset);
                }
                CGContextStrokePath(context);
            }
            [[TSOTAColor(0x091A31) colorWithAlphaComponent:0.32] setStroke];
            CGContextSetLineWidth(context, 0.9);
            for (NSInteger column = 0; column < 66; column++) {
                CGFloat position = 33.4 + column * 1.8;
                CGFloat dash[] = {2, 2};
                CGContextSetLineDash(context, column % 2 * 2, dash, 2);
                CGContextMoveToPoint(context, position, origin);
                CGContextAddLineToPoint(context, position, origin + 52);
                CGContextStrokePath(context);
            }
        }
    }
    CGContextRestoreGState(context);
    TSOTAFillGradient(band, CGPointMake(0, 3), CGPointMake(0, 229),
                      @[[TSOTAColor(0xC9E4FF) colorWithAlphaComponent:0.5],
                        [TSOTAColor(0x152B43) colorWithAlphaComponent:0.03],
                        [TSOTAColor(0x051024) colorWithAlphaComponent:0.67],
                        [TSOTAColor(0x051024) colorWithAlphaComponent:0.78],
                        [TSOTAColor(0x041231) colorWithAlphaComponent:0.13],
                        [TSOTAColor(0x193558) colorWithAlphaComponent:0.53]],
                      (CGFloat[]){0, 0.07, 0.24, 0.76, 0.94, 1});
    UIBezierPath *seams = [UIBezierPath bezierPath];
    for (NSInteger index = 0; index < 4; index++) {
        CGFloat start = index % 2 == 0 ? 50 : 130;
        CGFloat end = index % 2 == 0 ? 46 : 134;
        [seams moveToPoint:CGPointMake(start, index < 2 ? 5 : 227)];
        [seams addQuadCurveToPoint:CGPointMake(end, index < 2 ? 48 : 184)
                     controlPoint:CGPointMake(end, index < 2 ? 12 : 220)];
    }
    [seams setLineDash:(CGFloat[]){2, 2} count:2 phase:0];
    seams.lineWidth = 0.9;
    [[TSOTAColor(0x99ECE2) colorWithAlphaComponent:0.5] setStroke];
    [seams stroke];
}

// 用纵向高光和横向凹槽描出表冠和侧键。
- (void)drawCrown {
    NSArray *metal = @[TSOTAColor(0x747981), UIColor.whiteColor, TSOTAColor(0xADB1B8), TSOTAColor(0x333847)];
    CGFloat stops[] = {0, 0.28, 0.52, 1};
    UIBezierPath *button = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(154, 122, 6, 39) cornerRadius:3];
    TSOTAFillGradient(button, CGPointMake(0, 122), CGPointMake(0, 161), metal, stops);
    [TSOTAColor(0x666E7C) setStroke];
    [button stroke];
    UIBezierPath *crown = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(153, 73, 12, 30) cornerRadius:4];
    TSOTAFillGradient(crown, CGPointMake(0, 73), CGPointMake(0, 103), metal, stops);
    [TSOTAColor(0x575F6E) setStroke];
    [crown stroke];
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    [crown addClip];
    [TSOTAColor(0x141929) setStroke];
    for (CGFloat offset = 74; offset < 103; offset += 1.7) {
        CGContextMoveToPoint(context, 155, offset);
        CGContextAddLineToPoint(context, 165, offset);
    }
    CGContextSetLineWidth(context, 1);
    CGContextStrokePath(context);
    CGContextRestoreGState(context);
    UIBezierPath *rim = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(163, 75, 1.4, 26) cornerRadius:0.5];
    TSOTAFillGradient(rim, CGPointMake(0, 75), CGPointMake(0, 101), metal, stops);
}

// 用多层圆角切面形成金属表壳。
- (void)drawCase {
    [self drawCrown];
    NSArray *side = @[TSOTAColor(0x565C66), TSOTAColor(0xE1E6ED), TSOTAColor(0x8D96A3),
                      UIColor.whiteColor, TSOTAColor(0x5E636D), TSOTAColor(0xD6DAE1),
                      TSOTAColor(0x7F8998), TSOTAColor(0x525869)];
    CGFloat stops[] = {0, 0.04, 0.11, 0.3, 0.65, 0.92, 0.98, 1};
    UIBezierPath *back = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(21.5, 38, 137, 156) cornerRadius:40];
    TSOTAFillGradient(back, CGPointMake(21.5, 0), CGPointMake(158.5, 0), side, stops);
    [TSOTAColor(0x586170) setStroke];
    back.lineWidth = 0.8;
    [back stroke];
    UIBezierPath *front = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(22, 38, 136, 154) cornerRadius:39];
    TSOTAFillGradient(front, CGPointMake(35.6, 38), CGPointMake(141.68, 192),
                      @[TSOTAColor(0x818895), TSOTAColor(0xF9FBFF), TSOTAColor(0xB7BECA),
                        TSOTAColor(0xEBEDF1), TSOTAColor(0x7A828E), TSOTAColor(0xEFF2F5),
                        TSOTAColor(0x767F8D)], (CGFloat[]){0, 0.095, 0.25, 0.48, 0.68, 0.84, 1});
    UIBezierPath *edge = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(25.5, 41.5, 129, 148) cornerRadius:36];
    TSOTAFillGradient(edge, CGPointMake(25.5, 0), CGPointMake(154.5, 0), side, stops);
    [[TSOTAColor(0xFBFFFF) colorWithAlphaComponent:0.73] setStroke];
    [edge stroke];
}

// 屏幕反光保持在图标下层。
- (void)drawDisplay {
    [TSOTAColor(0x06080D) setFill];
    [[UIBezierPath bezierPathWithRoundedRect:CGRectMake(26.5, 42.5, 127, 146) cornerRadius:35] fill];
    NSArray *glint = @[[UIColor.whiteColor colorWithAlphaComponent:0.62],
                       [TSOTAColor(0xE6F5FF) colorWithAlphaComponent:0.12],
                       [TSOTAColor(0x9ABCFF) colorWithAlphaComponent:0]];
    CGFloat stops[] = {0, 0.16, 0.55};
    UIBezierPath *screen = [UIBezierPath bezierPathWithRoundedRect:CGRectMake(29, 45, 122, 141) cornerRadius:33];
    TSOTAFillGradient(screen, CGPointMake(29, 45), CGPointMake(77.8, 186),
                      @[TSOTAColor(0x304B51), TSOTAColor(0x0A1D23), TSOTAColor(0x03070D)],
                      (CGFloat[]){0, 0.38, 1});
    CGPathRef border = CGPathCreateCopyByStrokingPath(screen.CGPath, NULL, 1, kCGLineCapButt, kCGLineJoinRound, 1);
    TSOTAFillGradient([UIBezierPath bezierPathWithCGPath:border], CGPointMake(59.5, 45), CGPointMake(114.4, 186),
                      glint, stops);
    CGPathRelease(border);
    UIBezierPath *glare = [UIBezierPath bezierPath];
    [glare moveToPoint:CGPointMake(33, 113)];
    [glare addLineToPoint:CGPointMake(33, 78)];
    [glare addQuadCurveToPoint:CGPointMake(63, 48) controlPoint:CGPointMake(33, 48)];
    [glare addLineToPoint:CGPointMake(119, 48)];
    [glare addQuadCurveToPoint:CGPointMake(147, 70) controlPoint:CGPointMake(140, 48)];
    [glare addQuadCurveToPoint:CGPointMake(33, 113) controlPoint:CGPointMake(75, 69)];
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    CGContextSetAlpha(context, 0.67);
    TSOTAFillGradient(glare, CGPointMake(61.5, 48), CGPointMake(112.8, 113), glint, stops);
    CGContextRestoreGState(context);
}

// 表盘亮色独立于应用明暗模式。
- (void)drawFace {
    UIColor *color = TSOTAColor(0x47EDD5);
    if (self.phase == TSFileOTAPhaseReconnecting) {
        color = TSOTAColor(0xFFC169);
    } else if (self.phase == TSFileOTAPhaseSuccess) {
        color = TSOTAColor(0x65E697);
    }
    BOOL spin = [self showsSpinner];
    CGFloat radius = spin ? 45 : 42;
    CGRect circle = CGRectMake(-radius, -radius, radius * 2, radius * 2);
    CGContextRef context = UIGraphicsGetCurrentContext();
    if (!spin) {
        [[color colorWithAlphaComponent:0.09] setFill];
        CGContextFillEllipseInRect(context, circle);
    }
    [(spin ? TSOTAColor(0x214046) : color) setStroke];
    CGContextSetLineWidth(context, spin ? 6 : 3);
    CGContextStrokeEllipseInRect(context, circle);
    [self drawSymbolWithColor:color size:50 lineWidth:2];
}

// 在统一的 24 点图标网格上勾勒升级状态。
- (void)drawSymbolWithColor:(UIColor *)color size:(CGFloat)size lineWidth:(CGFloat)lineWidth {
    CGContextRef context = UIGraphicsGetCurrentContext();
    CGContextSaveGState(context);
    CGContextScaleCTM(context, size / 24, size / 24);
    CGContextTranslateCTM(context, -12, -12);
    CGContextSetLineWidth(context, lineWidth);
    CGContextSetLineCap(context, kCGLineCapRound);
    CGContextSetLineJoin(context, kCGLineJoinRound);
    [color setStroke];
    switch (self.phase) {
        case TSFileOTAPhaseIdle:
            CGContextAddLines(context, (CGPoint[]){{12,16}, {12,3}}, 2);
            CGContextAddLines(context, (CGPoint[]){{7,8}, {12,3}, {17,8}}, 3);
            CGContextMoveToPoint(context, 3, 14);
            CGContextAddArcToPoint(context, 3, 21, 6, 21, 3);
            CGContextAddArcToPoint(context, 21, 21, 21, 18, 3);
            CGContextAddLineToPoint(context, 21, 14);
            break;
        case TSFileOTAPhaseReady:
        case TSFileOTAPhaseInvalidFile:
            CGContextMoveToPoint(context, 14, 2);
            CGContextAddArcToPoint(context, 4, 2, 4, 4, 2);
            CGContextAddArcToPoint(context, 4, 22, 6, 22, 2);
            CGContextAddArcToPoint(context, 20, 22, 20, 20, 2);
            CGContextAddLineToPoint(context, 20, 8);
            CGContextClosePath(context);
            CGContextAddLines(context, (CGPoint[]){{14,2}, {14,8}, {20,8}}, 3);
            if (self.phase == TSFileOTAPhaseReady) {
                CGContextAddLines(context, (CGPoint[]){{8.5,14}, {11,16.5}, {15.5,11.5}}, 3);
            } else {
                CGContextAddLines(context, (CGPoint[]){{8,12}, {16,12}}, 2);
                CGContextAddLines(context, (CGPoint[]){{8,16}, {13,16}}, 2);
            }
            break;
        case TSFileOTAPhaseChecking:
            CGContextAddLines(context, (CGPoint[]){{12,2}, {20,5}, {20,11}}, 3);
            CGContextAddCurveToPoint(context, 20, 16, 16.5, 20, 12, 22);
            CGContextAddCurveToPoint(context, 7.5, 20, 4, 16, 4, 11);
            CGContextAddLineToPoint(context, 4, 5);
            CGContextClosePath(context);
            CGContextAddLines(context, (CGPoint[]){{8.5,11.5}, {10.8,13.8}, {15.5,8.8}}, 3);
            break;
        case TSFileOTAPhaseWaiting:
            CGContextAddEllipseInRect(context, CGRectMake(2.5, 2.5, 19, 19));
            CGContextAddLines(context, (CGPoint[]){{12,6.5}, {12,12}, {16,14.5}}, 3);
            break;
        case TSFileOTAPhaseReconnecting:
            CGContextAddLines(context, (CGPoint[]){{4,4}, {20,20}}, 2);
            CGContextAddLines(context, (CGPoint[]){{7,17}, {12,12}, {12,21}, {17,16}}, 4);
            CGContextAddLines(context, (CGPoint[]){{12,7}, {12,2}, {17,7}, {15,9}}, 4);
            break;
        case TSFileOTAPhaseSuccess:
            CGContextAddLines(context, (CGPoint[]){{5,12}, {9.5,16.5}, {19,7}}, 3);
            break;
        case TSFileOTAPhaseCancelled:
        case TSFileOTAPhaseCancelling:
            CGContextAddEllipseInRect(context, CGRectMake(2.5, 2.5, 19, 19));
            CGContextAddLines(context, (CGPoint[]){{5.4,5.4}, {18.6,18.6}}, 2);
            break;
        case TSFileOTAPhaseFailed:
            CGContextMoveToPoint(context, 10, 4);
            CGContextAddLineToPoint(context, 2, 18);
            CGContextAddQuadCurveToPoint(context, 0.5, 21, 3.8, 21);
            CGContextAddLineToPoint(context, 20.2, 21);
            CGContextAddQuadCurveToPoint(context, 23.5, 21, 22, 18);
            CGContextAddLineToPoint(context, 14, 4);
            CGContextAddQuadCurveToPoint(context, 12, 0.5, 10, 4);
            CGContextAddLines(context, (CGPoint[]){{12,9}, {12,14}}, 2);
            CGContextAddLines(context, (CGPoint[]){{12,17}, {12,17.1}}, 2);
            break;
        case TSFileOTAPhaseLowBattery:
            CGContextAddPath(context, [UIBezierPath bezierPathWithRoundedRect:CGRectMake(2, 7, 17, 10)
                                                                  cornerRadius:2].CGPath);
            CGContextAddLines(context, (CGPoint[]){{22,10}, {22,14}}, 2);
            CGContextAddLines(context, (CGPoint[]){{5,10}, {5,14}}, 2);
            break;
        case TSFileOTAPhaseBusy:
            CGContextAddLines(context, (CGPoint[]){{6,2}, {18,2}}, 2);
            CGContextAddLines(context, (CGPoint[]){{6,22}, {18,22}}, 2);
            CGContextAddLines(context, (CGPoint[]){{7,2}, {7,6}}, 2);
            CGContextAddCurveToPoint(context, 7, 9, 10, 10, 12, 12);
            CGContextAddCurveToPoint(context, 10, 14, 7, 15, 7, 18);
            CGContextAddLineToPoint(context, 7, 22);
            CGContextAddLines(context, (CGPoint[]){{17,2}, {17,6}}, 2);
            CGContextAddCurveToPoint(context, 17, 9, 14, 10, 12, 12);
            CGContextAddCurveToPoint(context, 14, 14, 17, 15, 17, 18);
            CGContextAddLineToPoint(context, 17, 22);
            break;
        case TSFileOTAPhaseTransferring:
            break;
    }
    CGContextStrokePath(context);
    CGContextRestoreGState(context);
}

#pragma mark - 通知回调

// 即时响应系统的减少动态效果设置。
- (void)motionDidChange:(NSNotification *)notification {
    [self updateRotation];
    if (UIAccessibilityIsReduceMotionEnabled()) {
        [_gauge.arc removeAllAnimations];
        [_gauge.pointer removeAllAnimations];
    }
}

#pragma mark - 属性懒加载

// 只在传输时创建进度环。
- (TSFileOTAGaugeView *)gauge {
    if (!_gauge) {
        _gauge = [[TSFileOTAGaugeView alloc] initWithFrame:CGRectZero];
        [self addSubview:_gauge];
    }
    return _gauge;
}

// 只转动状态弧，手表和图标保持静止。
- (CAShapeLayer *)spinner {
    if (!_spinner) {
        _spinner = [CAShapeLayer layer];
        _spinner.fillColor = nil;
        _spinner.strokeColor = TSOTAColor(0x47EDD5).CGColor;
        _spinner.lineCap = kCALineCapRound;
        [self.layer addSublayer:_spinner];
    }
    return _spinner;
}

@end
