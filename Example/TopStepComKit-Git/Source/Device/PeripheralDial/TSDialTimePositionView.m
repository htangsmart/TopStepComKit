//
//  TSDialTimePositionView.m
//  TopStepComKit_Example
//

#import "TSDialTimePositionView.h"
#import "TSDialEditorAppearance.h"
#import "TSDialEditorState.h"

// 管理时间位置选项、屏幕形状和选择区控件。
@interface TSDialTimePositionView ()
// 按显示顺序排列的实际接口选项。
@property (nonatomic, copy) NSArray<TSCustomDialPositionOption *> *options;
// 当前设备形状。
@property (nonatomic, assign) BOOL roundScreen;
// 屏幕宽高比，用于横向和纵向方屏的小表预览。
@property (nonatomic, assign) CGFloat screenRatio;
// 选项按钮。
@property (nonatomic, strong) NSMutableArray<UIButton *> *buttons;
// 标题。
@property (nonatomic, strong) UIView *heading;
// 提示。
@property (nonatomic, strong) UILabel *hint;
// AI 编辑区内两段内容的分隔线。
@property (nonatomic, strong) UIView *separator;
@end

@implementation TSDialTimePositionView

#pragma mark - 生命周期

// 根据设备形状绘制小表，选项保持四列宽度。
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat width = CGRectGetWidth(self.bounds);
    self.separator.frame = CGRectMake(0, 0, width, 1);
    self.heading.frame = CGRectMake(0, 17, width, 20);
    self.hint.frame = CGRectMake(width - 80, 17, 80, 20);
    CGFloat spacing = self.aiWatchFaceMode ? 9 : 8;
    CGFloat cardWidth = MAX(0, (width - spacing * 3) / 4);
    for (NSUInteger index = 0; index < self.buttons.count; index++) {
        UIButton *button = self.buttons[index];
        CGFloat rowOrigin = self.aiWatchFaceMode ? 52 : 50;
        button.frame = CGRectMake(index % 4 * (cardWidth + spacing), rowOrigin + index / 4 * 76,
                                  cardWidth, self.aiWatchFaceMode ? 69 : 68);
        UIView *face = [button viewWithTag:100];
        CGSize faceSize = [self faceSize];
        face.frame = CGRectMake((cardWidth - faceSize.width) / 2, 9, faceSize.width, faceSize.height);
        face.layer.cornerRadius = self.roundScreen ? faceSize.width / 2 : MIN(6, MIN(faceSize.width, faceSize.height) * 0.2);
        UIView *marker = [face viewWithTag:101];
        UILabel *caption = (UILabel *)[button viewWithTag:102];
        if (self.aiWatchFaceMode) {
            face.frame = CGRectMake((cardWidth - faceSize.width) / 2, 11, faceSize.width, faceSize.height);
            face.layer.cornerRadius = self.roundScreen ? faceSize.width / 2 : 6;
            CGPoint center = CGPointMake(0.5, 0.5);
            switch (self.options[index].position) {
                case eTSDialTimePositionLeft: center.x = 0.31; break;
                case eTSDialTimePositionRight: center.x = 0.69; break;
                case eTSDialTimePositionBottom: center.y = 0.72; break;
                default: center.y = 0.28; break;
            }
            marker.bounds = CGRectMake(0, 0, 13, 6);
            marker.center = CGPointMake(center.x * faceSize.width, center.y * faceSize.height);
            caption.frame = CGRectMake(0, CGRectGetMaxY(face.frame) + 5, cardWidth, 17);
            continue;
        }
        CGPoint origin = CGPointMake((faceSize.width - 11) / 2, 5);
        switch (self.options[index].position) {
            case eTSDialTimePositionLeft: origin = CGPointMake(3, 12); break;
            case eTSDialTimePositionRight: origin = CGPointMake(faceSize.width - 14, 12); break;
            case eTSDialTimePositionBottom: origin.y = faceSize.height - 10; break;
            case eTSDialTimePositionTopLeft: origin.x = 3; break;
            case eTSDialTimePositionTopRight: origin.x = faceSize.width - 14; break;
            case eTSDialTimePositionBottomLeft: origin = CGPointMake(3, faceSize.height - 10); break;
            case eTSDialTimePositionBottomRight: origin = CGPointMake(faceSize.width - 14, faceSize.height - 10); break;
            case eTSDialTimePositionCenter: origin.y = (faceSize.height - 5) / 2; break;
            default: break;
        }
        marker.frame = (CGRect){origin, CGSizeMake(11, 5)};
        caption.frame = CGRectMake(0, 43, cardWidth, 17);
    }
}

#pragma mark - 公开方法

// 按预设顺序展示支持的位置，AI 模式仅保留上下左右四个方向。
- (void)configureWithState:(TSDialEditorState *)state constraint:(TSCustomDialStyleConstraint *)constraint {
    for (UIView *view in self.subviews) {
        [view removeFromSuperview];
    }
    self.roundScreen = constraint.screenShape == eTSPeriphShapeCircle;
    CGSize screenSize = constraint.screenSize;
    self.screenRatio = screenSize.width > 0 && screenSize.height > 0 ?
        screenSize.width / screenSize.height : 1;
    NSInteger section = state.draftType == TSDialDraftTypeDanMu ? 4 : 3;
    self.heading = [TSDialEditorAppearance heading:self.aiWatchFaceMode ? 2 : section title:@"时间位置"];
    if (self.aiWatchFaceMode && self.watchPreviewMode) {
        UILabel *title = [TSDialEditorAppearance label:@"时间位置" size:16 color:0x252823];
        title.font = [UIFont systemFontOfSize:16 weight:UIFontWeightSemibold];
        self.heading = title;
    }
    [self addSubview:self.heading];
    self.hint = [TSDialEditorAppearance label:@"轻点切换" size:10 color:0x93958E];
    self.hint.textAlignment = NSTextAlignmentRight;
    self.hint.hidden = self.aiWatchFaceMode;
    [self addSubview:self.hint];
    if (self.aiWatchFaceMode && !self.watchPreviewMode) {
        self.separator = [UIView new];
        self.separator.backgroundColor = [TSDialEditorAppearance color:0xF0F1EC];
        [self addSubview:self.separator];
    }
    NSArray *order = @[@(eTSDialTimePositionTop), @(eTSDialTimePositionLeft),
                       @(eTSDialTimePositionRight), @(eTSDialTimePositionBottom),
                       @(eTSDialTimePositionTopLeft), @(eTSDialTimePositionTopRight),
                       @(eTSDialTimePositionBottomLeft), @(eTSDialTimePositionBottomRight), @(eTSDialTimePositionCenter)];
    NSMutableArray *options = [NSMutableArray array];
    for (NSNumber *position in order) {
        // AI 模板接口仅接受四个正方向，其他自定义表盘按原接口能力展示。
        if (self.aiWatchFaceMode && position.integerValue > eTSDialTimePositionRight) {
            continue;
        }
        for (TSCustomDialPositionOption *option in constraint.positions) {
            if (option.position == position.integerValue) {
                [options addObject:option];
                break;
            }
        }
    }
    self.options = options;
    self.buttons = [NSMutableArray array];
    for (TSCustomDialPositionOption *option in options) {
        BOOL selected = option.position == state.timePosition;
        UIButton *button = [TSDialEditorAppearance button:@"" primary:NO];
        button.tag = option.position;
        button.backgroundColor = selected ? [TSDialEditorAppearance color:0xFFF6F1] : UIColor.whiteColor;
        button.layer.borderWidth = selected ? 1.5 : 1;
        button.layer.borderColor = [TSDialEditorAppearance color:selected ? 0xF16D43 : 0xE7E9E2].CGColor;
        UIView *face = [[UIView alloc] init];
        face.tag = 100;
        face.userInteractionEnabled = NO;
        face.layer.borderWidth = 1;
        face.layer.borderColor = [TSDialEditorAppearance color:selected ? 0xD5A085 : 0xB7BEAC].CGColor;
        UIView *marker = [[UIView alloc] init];
        marker.tag = 101;
        marker.backgroundColor = [TSDialEditorAppearance color:selected ? 0xD78359 : 0x8A977A];
        marker.layer.cornerRadius = 2;
        [face addSubview:marker];
        NSArray *titles = @[@"上方", @"左侧", @"右侧", @"下方", @"左上", @"右上", @"左下", @"右下", @"居中"];
        NSString *title = titles[[order indexOfObject:@(option.position)]];
        UILabel *caption = [TSDialEditorAppearance label:title size:11 color:selected ? 0xB97350 : 0x9DA294];
        caption.tag = 102;
        caption.textAlignment = NSTextAlignmentCenter;
        button.accessibilityLabel = title;
        if (self.aiWatchFaceMode) {
            NSArray *keys = @[@"top", @"left", @"right", @"bottom"];
            NSString *key = keys[[order indexOfObject:@(option.position)]];
            NSString *prefix = self.watchPreviewMode ? @"AIWatchFace.watchPosition." : @"AIWatchFace.position.";
            button.accessibilityIdentifier = [prefix stringByAppendingString:key];
            button.layer.cornerRadius = 13;
            button.layer.borderColor = [TSDialEditorAppearance color:selected ? 0xF16D43 : 0xE1E5DC].CGColor;
            face.layer.borderWidth = 1.5;
            face.layer.borderColor = [TSDialEditorAppearance color:selected ? 0xE99A77 : 0xA8B39E].CGColor;
            marker.backgroundColor = [TSDialEditorAppearance color:selected ? 0xF16D43 : 0x87957A];
            caption.font = [UIFont systemFontOfSize:self.watchPreviewMode ? 13 : 12
                                             weight:selected ? UIFontWeightSemibold : UIFontWeightMedium];
            caption.textColor = [TSDialEditorAppearance color:selected ? 0xCE5129 : 0x6B7465];
        }
        button.accessibilityTraits = UIAccessibilityTraitButton | (selected ? UIAccessibilityTraitSelected : 0);
        [button addSubview:face];
        [button addSubview:caption];
        [button addTarget:self action:@selector(selectPosition:) forControlEvents:UIControlEventTouchUpInside];
        [self addSubview:button];
        [self.buttons addObject:button];
    }
    [self setNeedsLayout];
}

// 按真实屏幕比例缩放位置选项中的小表盘。
- (CGSize)faceSize {
    if (self.aiWatchFaceMode) {
        if (self.roundScreen) {
            return CGSizeMake(25, 25);
        }
        return self.screenRatio >= 1 ? CGSizeMake(33, MIN(25, MAX(22, 33 / self.screenRatio))) :
            CGSizeMake(MAX(19, 25 * self.screenRatio), 25);
    }
    if (self.roundScreen || self.screenRatio <= 0) {
        return CGSizeMake(28, 28);
    }
    if (self.screenRatio >= 1) {
        return CGSizeMake(29, MIN(29, MAX(20, 29 / self.screenRatio)));
    }
    return CGSizeMake(MIN(29, MAX(20, 28 * self.screenRatio)), 28);
}

// AI 模式固定为单行高度，普通模式按四列网格计算高度。
- (CGFloat)preferredHeight {
    if (self.aiWatchFaceMode) {
        return 121;
    }
    return 61 + MAX(1, (self.options.count + 3) / 4) * 76;
}

#pragma mark - 私有方法

// 回传真实位置枚举，不回传 UI 排序索引。
- (void)selectPosition:(UIButton *)sender {
    // 换图时旧按钮可能还在追踪触摸，不把它的抬手事件交给新图片。
    if (self.watchPreviewMode && ![self.buttons containsObject:sender]) return;
    if (self.onPositionSelected) {
        self.onPositionSelected(sender.tag);
    }
}

@end
