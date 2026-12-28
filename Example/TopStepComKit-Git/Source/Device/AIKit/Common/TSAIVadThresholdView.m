//
//  TSAIVadThresholdView.m
//  TopStepComKit_Example
//
//  Created by Codex on 2026/12/28.
//

#import "TSAIVadThresholdView.h"

#import <TopStepAIKit/TopStepAIKit.h>

#import "TSRootVC.h"

// 兼容尚未声明会话阈值的二进制 SDK。
@protocol TSAIVadSessionConfig <NSObject>
// 本次会话的覆盖值，nil 表示跟随全局。
@property (nonatomic, copy, nullable) NSNumber *vadThreshold;
@end

// Context 的阈值是浮点数，仅读取用于展示。
@protocol TSAIVadContext <NSObject>
// 当前全局默认值。
@property (atomic, assign, readonly) float vadThreshold;
@end

@interface TSAIVadThresholdView ()
// 独立保存本页覆盖值，避免应用时把全局默认值固化到会话。
@property (nonatomic, copy, nullable) NSNumber *overrideValue;
// 人声概率滑杆。
@property (nonatomic, strong) UISlider *slider;
// 当前数值。
@property (nonatomic, strong) UILabel *valueLabel;
// 恢复跟随全局。
@property (nonatomic, strong) UIButton *resetButton;
@end

@implementation TSAIVadThresholdView

#pragma mark - 生命周期

// 旧版 SDK 不显示无法写入的设置项。
- (nullable instancetype)initWithConfigClass:(Class)configClass {
    if (![configClass instancesRespondToSelector:@selector(vadThreshold)] ||
        ![configClass instancesRespondToSelector:@selector(setVadThreshold:)]) {
        return nil;
    }
    self = [super initWithFrame:CGRectZero];
    if (self) {
        self.axis = UILayoutConstraintAxisHorizontal;
        self.alignment = UIStackViewAlignmentCenter;
        self.spacing = TSSpacing_SM;
        [self addArrangedSubview:self.slider];
        [self addArrangedSubview:self.valueLabel];
        [self addArrangedSubview:self.resetButton];
        [self refreshDisplay];
    }
    return self;
}

#pragma mark - 公开方法

// 编辑时保留原始精度，非法值与 SDK 一样按继承处理。
- (void)loadFromConfig:(NSObject *)config {
    NSNumber *value = [(id<TSAIVadSessionConfig>)config vadThreshold];
    self.overrideValue = value.doubleValue >= 0 && value.doubleValue <= 1 ? value : nil;
    [self refreshDisplay];
}

// 每次只回写目标配置，零也是有效的自定义值。
- (void)applyToConfig:(NSObject *)config {
    [(id<TSAIVadSessionConfig>)config setVadThreshold:self.overrideValue];
}

#pragma mark - 私有方法

// 拖动即覆盖，按百分之一取整，保证相同显示值可以复用连接。
- (void)sliderChanged {
    self.overrideValue = @(roundf(self.slider.value * 100.f) / 100.f);
    [self refreshDisplay];
}

// 清除本页覆盖值，下一次启动时由 SDK 读取全局值。
- (void)resetToContext {
    self.overrideValue = nil;
    [self refreshDisplay];
}

// 显示全局值时仍保留 nil，避免切换页面时相互覆盖。
- (void)refreshDisplay {
    NSNumber *value = self.overrideValue;
    if (!value) {
        TSAIContext *context = [TSAIKit sharedInstance].activeContext;
        if ([context respondsToSelector:@selector(vadThreshold)]) {
            value = @([(id<TSAIVadContext>)context vadThreshold]);
        }
    }
    self.slider.value = value.floatValue;
    self.valueLabel.text = value ? [NSString stringWithFormat:@"%.2f", value.floatValue] : @"—";
    self.slider.accessibilityValue = self.valueLabel.text;
    self.resetButton.enabled = self.overrideValue != nil;
}

#pragma mark - 属性懒加载

// 滑杆使用完整的 0 到 1 闭区间。
- (UISlider *)slider {
    if (!_slider) {
        _slider = [[UISlider alloc] init];
        _slider.minimumValue = 0;
        _slider.maximumValue = 1;
        _slider.minimumTrackTintColor = TSColor_Primary;
        _slider.accessibilityLabel = @"vadThreshold";
        [_slider addTarget:self action:@selector(sliderChanged) forControlEvents:UIControlEventValueChanged];
        [_slider setContentHuggingPriority:UILayoutPriorityDefaultLow - 1 forAxis:UILayoutConstraintAxisHorizontal];
    }
    return _slider;
}

// 等宽数字避免拖动时滑杆宽度跳动。
- (UILabel *)valueLabel {
    if (!_valueLabel) {
        _valueLabel = [[UILabel alloc] init];
        _valueLabel.font = [UIFont monospacedDigitSystemFontOfSize:14 weight:UIFontWeightMedium];
        _valueLabel.textColor = TSColor_Primary;
        _valueLabel.textAlignment = NSTextAlignmentRight;
        [_valueLabel.widthAnchor constraintGreaterThanOrEqualToConstant:38].active = YES;
    }
    return _valueLabel;
}

// 按钮同时提示当前是否继承全局设置。
- (UIButton *)resetButton {
    if (!_resetButton) {
        _resetButton = [UIButton buttonWithType:UIButtonTypeSystem];
        _resetButton.titleLabel.font = TSFont_Caption;
        [_resetButton setTitle:TSLocalizedString(@"ai.vad.reset") forState:UIControlStateNormal];
        [_resetButton setTitle:TSLocalizedString(@"ai.vad.inherited") forState:UIControlStateDisabled];
        [_resetButton setTitleColor:TSColor_TextSecondary forState:UIControlStateDisabled];
        [_resetButton addTarget:self action:@selector(resetToContext) forControlEvents:UIControlEventTouchUpInside];
        [_resetButton.heightAnchor constraintEqualToConstant:44].active = YES;
    }
    return _resetButton;
}

@end
