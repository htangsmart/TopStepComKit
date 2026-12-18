//
//  TSRealtimeDanMuEditorView.m
//  TopStepComKit_Example
//

#import "TSRealtimeDanMuEditorView.h"

#import "TSDialEditorAppearance.h"
#import "TSRealtimeDanMuDraft.h"
#import "TSRootVC.h"

NSString *const kTSRealtimeDanMuFieldText = @"text";
NSString *const kTSRealtimeDanMuFieldType = @"type";
NSString *const kTSRealtimeDanMuFieldFontSize = @"fontSize";
NSString *const kTSRealtimeDanMuFieldSpeed = @"speed";
NSString *const kTSRealtimeDanMuFieldAnimation = @"animation";
NSString *const kTSRealtimeDanMuFieldYCoordinate = @"yCoordinate";
NSString *const kTSRealtimeDanMuFieldPositionRandom = @"positionRandom";

/** 管理本地草稿的编辑控件和布局缓存。 */
@interface TSRealtimeDanMuEditorView () <UITextFieldDelegate>

/** 由控制器传入的本地草稿，顺序与选择按钮一致。 */
@property (nonatomic, copy) NSArray<TSRealtimeDanMuDraft *> *drafts;
/** 当前编辑的本地草稿下标。 */
@property (nonatomic, assign) NSUInteger selectedIndex;
/** 用于估算固定位置滑块量程的设备屏幕信息。 */
@property (nonatomic, strong, nullable) TSPeripheralScreen *screen;
/** 当前草稿的文本输入框。 */
@property (nonatomic, strong, nullable) UITextField *textField;
/** 当前文本的 UTF-8 字节计数。 */
@property (nonatomic, strong, nullable) UILabel *countLabel;
/** 当前编辑区所需高度。 */
@property (nonatomic, assign) CGFloat preferredHeight;
/** 上次完成布局时的可用宽度。 */
@property (nonatomic, assign) CGFloat renderedWidth;

@end

@implementation TSRealtimeDanMuEditorView

#pragma mark - 生命周期

/** 初始化尚未绑定草稿的编辑器。 */
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        _drafts = @[];
        _selectedIndex = 0;
    }
    return self;
}

/** 只有宽度变化才重建，输入过程中保留键盘 */
- (void)layoutSubviews {
    [super layoutSubviews];
    if (self.renderedWidth != CGRectGetWidth(self.bounds)) {
        [self renderControls];
    }
}

#pragma mark - 公开方法

/** 绑定本地草稿与屏幕信息，展示选中的草稿。 */
- (void)configureWithDrafts:(NSArray<TSRealtimeDanMuDraft *> *)drafts
              selectedIndex:(NSUInteger)index
                     screen:(nullable TSPeripheralScreen *)screen {
    self.drafts = drafts ?: @[];
    self.selectedIndex = index;
    self.screen = screen;
    [self renderControls];
}

/** 结束当前输入并收起键盘。 */
- (void)endTextEditing {
    [self.textField resignFirstResponder];
}

#pragma mark - 私有方法：布局工具

/** 缺少屏幕高度时按 448 计算滑块量程。 */
- (CGFloat)screenHeight {
    CGFloat height = self.screen.screenSize.height;
    return height > 0 ? height : 448;
}

/** 分节标题，第一节之前不画分割线 */
- (CGFloat)addHeading:(NSInteger)number title:(NSString *)title atY:(CGFloat)offsetY {
    CGFloat width = CGRectGetWidth(self.bounds);
    if (offsetY > 0) {
        UIView *separator = [[UIView alloc] initWithFrame:CGRectMake(0, offsetY, width, 1)];
        separator.backgroundColor = [TSDialEditorAppearance color:0xE9EAE4];
        [self addSubview:separator];
        offsetY += 17;
    }
    UIView *heading = [TSDialEditorAppearance heading:number title:title];
    heading.frame = CGRectMake(0, offsetY, width, 20);
    [self addSubview:heading];
    return offsetY;
}

/** 轻量文字按钮，与弹幕表盘编辑页保持一致 */
- (UIButton *)actionButton:(NSString *)title frame:(CGRect)frame action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    button.frame = frame;
    [button setTitle:title forState:UIControlStateNormal];
    button.titleLabel.font = [UIFont systemFontOfSize:11];
    button.titleLabel.adjustsFontSizeToFitWidth = YES;
    button.titleLabel.minimumScaleFactor = 0.8;
    button.tintColor = [TSDialEditorAppearance color:0xA96D4C];
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:button];
    return button;
}

/** 标签 + 滑块 + 数值的通用一行 */
- (UISlider *)addSliderRowAtY:(CGFloat)offsetY
                        title:(NSString *)title
                      minimum:(CGFloat)minimum
                      maximum:(CGFloat)maximum
                        value:(CGFloat)value
                          tag:(NSInteger)tag
                       action:(SEL)action
                    valueText:(NSString *)valueText {
    CGFloat width = CGRectGetWidth(self.bounds);
    UILabel *label = [TSDialEditorAppearance label:title size:11 color:0x8A9381];
    label.frame = CGRectMake(0, offsetY, 44, 30);
    [self addSubview:label];

    UISlider *slider = [[UISlider alloc] initWithFrame:CGRectMake(50, offsetY, width - 50 - 66, 30)];
    slider.minimumValue = minimum;
    slider.maximumValue = maximum;
    slider.value = value;
    slider.tintColor = [TSDialEditorAppearance color:0xF16D43];
    slider.tag = tag;
    [slider addTarget:self action:action forControlEvents:UIControlEventValueChanged];
    [self addSubview:slider];

    UILabel *output = [TSDialEditorAppearance label:valueText size:11 color:0x8A9381];
    output.font = [UIFont monospacedDigitSystemFontOfSize:11 weight:UIFontWeightRegular];
    output.textAlignment = NSTextAlignmentRight;
    output.tag = 900 + tag;
    output.frame = CGRectMake(width - 62, offsetY, 62, 30);
    [self addSubview:output];
    return slider;
}

/** 添加归属或位置模式的分段选择控件。 */
- (UISegmentedControl *)addSegmentAtY:(CGFloat)offsetY items:(NSArray<NSString *> *)items
                             selected:(NSInteger)selected action:(SEL)action {
    UISegmentedControl *segment = [[UISegmentedControl alloc] initWithItems:items];
    segment.frame = CGRectMake(0, offsetY, CGRectGetWidth(self.bounds), 32);
    segment.selectedSegmentIndex = selected;
    segment.tintColor = [TSDialEditorAppearance color:0x849475];
    [segment addTarget:self action:action forControlEvents:UIControlEventValueChanged];
    [self addSubview:segment];
    return segment;
}

#pragma mark - 私有方法：渲染

/** 按顺序生成各编辑分区并汇总所需高度。 */
- (void)renderControls {
    CGFloat width = CGRectGetWidth(self.bounds);
    self.renderedWidth = width;
    for (UIView *view in [self.subviews copy]) {
        [view removeFromSuperview];
    }
    if (width <= 0 || self.selectedIndex >= self.drafts.count) {
        self.textField = nil;
        self.countLabel = nil;
        self.preferredHeight = 0;
        return;
    }
    TSRealtimeDanMuDraft *draft = self.drafts[self.selectedIndex];
    CGFloat offsetY = 0;

    offsetY = [self renderQueueSectionAtY:offsetY];
    offsetY = [self renderTextSectionAtY:offsetY draft:draft];
    offsetY = [self renderOwnerSectionAtY:offsetY draft:draft];
    offsetY = [self renderAppearanceSectionAtY:offsetY draft:draft];
    offsetY = [self renderPositionSectionAtY:offsetY draft:draft];
    offsetY = [self renderAnimationSectionAtY:offsetY draft:draft];

    self.preferredHeight = offsetY + 8;
}

/** 01 本地草稿，支持切换、添加和移除。 */
- (CGFloat)renderQueueSectionAtY:(CGFloat)offsetY {
    CGFloat width = CGRectGetWidth(self.bounds);
    offsetY = [self addHeading:1 title:TSLocalizedString(@"realtime_danmu.section.queue") atY:offsetY];

    UIButton *add = [self actionButton:TSLocalizedString(@"realtime_danmu.queue.add")
                                 frame:CGRectMake(width - 92, offsetY - 5, 92, 30)
                                action:@selector(addDraft)];
    add.enabled = self.drafts.count < kTSRealtimeDanMuMaxDraftCount;
    add.alpha = add.enabled ? 1 : 0.35;
    offsetY += 32;

    CGFloat gap = 5;
    CGFloat availableWidth = width - (kTSRealtimeDanMuMaxDraftCount - 1) * gap;
    CGFloat chipWidth = MIN(60, MAX(1, availableWidth / kTSRealtimeDanMuMaxDraftCount));
    for (NSUInteger index = 0; index < self.drafts.count; index++) {
        NSString *title = [NSString stringWithFormat:TSLocalizedString(@"realtime_danmu.queue.item"), (long)(index + 1)];
        UIButton *chip = [self actionButton:title
                                      frame:CGRectMake(index * (chipWidth + gap), offsetY, chipWidth, 29)
                                     action:@selector(selectDraft:)];
        chip.tag = index;
        chip.backgroundColor = [TSDialEditorAppearance
            color:index == self.selectedIndex ? 0xFFF0E8 : 0xF4F5EE];
        chip.layer.cornerRadius = 7;
    }
    offsetY += 37;

    if (self.drafts.count > 1) {
        [self actionButton:TSLocalizedString(@"realtime_danmu.queue.remove")
                     frame:CGRectMake(0, offsetY, 110, 22)
                    action:@selector(removeDraft)];
    } else {
        UILabel *hint = [TSDialEditorAppearance label:TSLocalizedString(@"realtime_danmu.queue.hint")
                                                 size:10 color:0x93958E];
        hint.frame = CGRectMake(0, offsetY, width, 22);
        [self addSubview:hint];
    }
    return offsetY + 30;
}

/** 02 内容：文本与 UTF-8 字节计数 */
- (CGFloat)renderTextSectionAtY:(CGFloat)offsetY draft:(TSRealtimeDanMuDraft *)draft {
    CGFloat width = CGRectGetWidth(self.bounds);
    offsetY = [self addHeading:2 title:TSLocalizedString(@"realtime_danmu.section.content") atY:offsetY];
    offsetY += 32;

    self.textField = [[UITextField alloc] initWithFrame:CGRectMake(0, offsetY, width, 42)];
    self.textField.backgroundColor = [TSDialEditorAppearance color:0xFAFAF8];
    self.textField.layer.borderColor = [TSDialEditorAppearance color:0xE9EAE4].CGColor;
    self.textField.layer.borderWidth = 1;
    self.textField.layer.cornerRadius = 11;
    self.textField.font = [UIFont systemFontOfSize:13];
    self.textField.text = draft.text;
    self.textField.placeholder = TSLocalizedString(@"realtime_danmu.content.placeholder");
    self.textField.returnKeyType = UIReturnKeyDone;
    self.textField.delegate = self;
    self.textField.leftView = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 12, 1)];
    self.textField.leftViewMode = UITextFieldViewModeAlways;
    [self.textField addTarget:self action:@selector(changeText) forControlEvents:UIControlEventEditingChanged];
    [self addSubview:self.textField];
    offsetY += 49;

    UILabel *hint = [TSDialEditorAppearance label:TSLocalizedString(@"realtime_danmu.content.hint")
                                             size:10 color:0x93958E];
    hint.frame = CGRectMake(0, offsetY, width - 110, 16);
    [self addSubview:hint];

    self.countLabel = [TSDialEditorAppearance label:@"" size:10 color:0x93958E];
    self.countLabel.font = [UIFont monospacedDigitSystemFontOfSize:10 weight:UIFontWeightRegular];
    self.countLabel.textAlignment = NSTextAlignmentRight;
    self.countLabel.frame = CGRectMake(width - 110, offsetY, 110, 16);
    [self addSubview:self.countLabel];
    [self refreshCountLabel];

    return offsetY + 24;
}

/** 03 归属：我的 / 好友 */
- (CGFloat)renderOwnerSectionAtY:(CGFloat)offsetY draft:(TSRealtimeDanMuDraft *)draft {
    offsetY = [self addHeading:3 title:TSLocalizedString(@"realtime_danmu.section.owner") atY:offsetY];
    offsetY += 32;
    [self addSegmentAtY:offsetY
                  items:@[TSLocalizedString(@"realtime_danmu.owner.mine"),
                          TSLocalizedString(@"realtime_danmu.owner.friend")]
               selected:draft.type == TSDanMuTypeFriend ? 1 : 0
                 action:@selector(changeOwner:)];
    return offsetY + 40;
}

/** 04 外观，仅调整字号与滚动速度。 */
- (CGFloat)renderAppearanceSectionAtY:(CGFloat)offsetY draft:(TSRealtimeDanMuDraft *)draft {
    offsetY = [self addHeading:4 title:TSLocalizedString(@"realtime_danmu.section.appearance") atY:offsetY];
    offsetY += 32;

    [self addSliderRowAtY:offsetY
                    title:TSLocalizedString(@"realtime_danmu.appearance.font_size")
                  minimum:kTSRealtimeDanMuMinFontSize
                  maximum:kTSRealtimeDanMuMaxFontSize
                    value:draft.fontSize
                      tag:0
                   action:@selector(changeFontSize:)
                valueText:[NSString stringWithFormat:@"%ld px", (long)draft.fontSize]];
    offsetY += 38;

    [self addSliderRowAtY:offsetY
                    title:TSLocalizedString(@"realtime_danmu.appearance.speed")
                  minimum:kTSRealtimeDanMuMinSpeed
                  maximum:kTSRealtimeDanMuMaxSpeed
                    value:draft.speed
                      tag:1
                   action:@selector(changeSpeed:)
                valueText:[NSString stringWithFormat:@"%ld px/s", (long)draft.speed]];
    return offsetY + 38;
}

/** 05 位置：随机 / 指定，量程跟随真实屏幕高度 */
- (CGFloat)renderPositionSectionAtY:(CGFloat)offsetY draft:(TSRealtimeDanMuDraft *)draft {
    offsetY = [self addHeading:5 title:TSLocalizedString(@"realtime_danmu.section.position") atY:offsetY];
    offsetY += 32;

    BOOL random = [draft isRandomPosition];
    [self addSegmentAtY:offsetY
                  items:@[TSLocalizedString(@"realtime_danmu.position.random"),
                          TSLocalizedString(@"realtime_danmu.position.fixed")]
               selected:random ? 0 : 1
                 action:@selector(changePositionMode:)];
    offsetY += 40;

    if (!random) {
        [self addSliderRowAtY:offsetY
                        title:TSLocalizedString(@"realtime_danmu.position.y")
                      minimum:0
                      maximum:MAX(1.f, [self screenHeight] - 1)
                        value:draft.yCoordinate
                          tag:2
                       action:@selector(changeYCoordinate:)
                    valueText:[NSString stringWithFormat:@"y = %ld", (long)draft.yCoordinate]];
        offsetY += 38;
    }
    return offsetY;
}

/** 06 动画：四张等宽卡片 */
- (CGFloat)renderAnimationSectionAtY:(CGFloat)offsetY draft:(TSRealtimeDanMuDraft *)draft {
    CGFloat width = CGRectGetWidth(self.bounds);
    offsetY = [self addHeading:6 title:TSLocalizedString(@"realtime_danmu.section.animation") atY:offsetY];
    offsetY += 32;

    NSArray<NSString *> *symbols = @[@"—", @"♥", @"🎂", @"🎉"];
    NSArray<NSString *> *titles = @[TSLocalizedString(@"realtime_danmu.animation.none"),
                                    TSLocalizedString(@"realtime_danmu.animation.heart"),
                                    TSLocalizedString(@"realtime_danmu.animation.birthday1"),
                                    TSLocalizedString(@"realtime_danmu.animation.birthday2")];
    CGFloat cardWidth = (width - 24) / 4;

    for (NSUInteger index = 0; index < titles.count; index++) {
        BOOL selected = (TSDanMuAnimation)index == draft.animation;
        UIButton *card = [self actionButton:@""
                                      frame:CGRectMake(index * (cardWidth + 8), offsetY, cardWidth, 58)
                                     action:@selector(changeAnimation:)];
        card.tag = index;
        card.backgroundColor = [TSDialEditorAppearance color:selected ? 0xFFF0E8 : 0xFAFAF8];
        card.layer.cornerRadius = 11;
        card.layer.borderWidth = 1;
        card.layer.borderColor = selected ? [TSDialEditorAppearance color:0xF16D43].CGColor
                                          : [TSDialEditorAppearance color:0xE5E8DF].CGColor;

        UILabel *symbol = [TSDialEditorAppearance label:symbols[index] size:18 color:0x252823];
        symbol.textAlignment = NSTextAlignmentCenter;
        symbol.frame = CGRectMake(0, 10, cardWidth, 22);
        symbol.userInteractionEnabled = NO;
        [card addSubview:symbol];

        UILabel *name = [TSDialEditorAppearance label:titles[index] size:10
                                                color:selected ? 0x252823 : 0x8A9381];
        name.textAlignment = NSTextAlignmentCenter;
        name.frame = CGRectMake(0, 34, cardWidth, 16);
        name.userInteractionEnabled = NO;
        [card addSubview:name];
    }
    return offsetY + 66;
}

/** 超出 UTF-8 字节上限时标红，保留原文方便继续修改。 */
- (void)refreshCountLabel {
    if (self.selectedIndex >= self.drafts.count) {
        return;
    }
    NSUInteger bytes = [self.drafts[self.selectedIndex] textByteLength];
    BOOL over = bytes > kTSRealtimeDanMuMaxTextBytes;
    self.countLabel.text = [NSString stringWithFormat:TSLocalizedString(@"realtime_danmu.content.count"),
                            (long)bytes, (long)kTSRealtimeDanMuMaxTextBytes];
    self.countLabel.textColor = over ? [TSDialEditorAppearance color:0xD2553C]
                                     : [TSDialEditorAppearance color:0x93958E];
}

#pragma mark - 私有方法：事件

/** 结束输入后请求切换本地草稿。 */
- (void)selectDraft:(UIButton *)sender {
    [self endTextEditing];
    if (self.onSelectDraft) {
        self.onSelectDraft((NSUInteger)sender.tag);
    }
}

/** 请求添加空白草稿。 */
- (void)addDraft {
    [self endTextEditing];
    if (self.onAddDraft) {
        self.onAddDraft();
    }
}

/** 请求移除当前本地草稿。 */
- (void)removeDraft {
    [self endTextEditing];
    if (self.onRemoveDraft) {
        self.onRemoveDraft();
    }
}

/** 输入法组词期间不处理，避免截断组合字符 */
- (void)changeText {
    if (self.textField.markedTextRange) {
        return;
    }
    [self notifyField:kTSRealtimeDanMuFieldText value:self.textField.text ?: @""];
    [self refreshCountLabel];
}

/** 将归属选项转换为 SDK 枚举值。 */
- (void)changeOwner:(UISegmentedControl *)sender {
    [self notifyField:kTSRealtimeDanMuFieldType
                value:@(sender.selectedSegmentIndex == 1 ? TSDanMuTypeFriend : TSDanMuTypeMine)];
}

/** 字号步进 2 */
- (void)changeFontSize:(UISlider *)sender {
    NSInteger value = lround(sender.value / 2) * 2;
    sender.value = value;
    [self updateSliderOutput:sender.tag text:[NSString stringWithFormat:@"%ld px", (long)value]];
    [self notifyField:kTSRealtimeDanMuFieldFontSize value:@(value)];
}

/** 速度步进 10 */
- (void)changeSpeed:(UISlider *)sender {
    NSInteger value = lround(sender.value / 10) * 10;
    sender.value = value;
    [self updateSliderOutput:sender.tag text:[NSString stringWithFormat:@"%ld px/s", (long)value]];
    [self notifyField:kTSRealtimeDanMuFieldSpeed value:@(value)];
}

/** 回传取整后的纵坐标。 */
- (void)changeYCoordinate:(UISlider *)sender {
    NSInteger value = lround(sender.value);
    sender.value = value;
    [self updateSliderOutput:sender.tag text:[NSString stringWithFormat:@"y = %ld", (long)value]];
    [self notifyField:kTSRealtimeDanMuFieldYCoordinate value:@(value)];
}

/** 与 Y 滑块分开上报：模式切换会增删滑块，需要宿主整块重建 */
- (void)changePositionMode:(UISegmentedControl *)sender {
    [self notifyField:kTSRealtimeDanMuFieldPositionRandom value:@(sender.selectedSegmentIndex == 0)];
}

/** 按动效卡片标识回传动画枚举值。 */
- (void)changeAnimation:(UIButton *)sender {
    [self notifyField:kTSRealtimeDanMuFieldAnimation value:@(sender.tag)];
}

/** 刷新滑块右侧的当前数值。 */
- (void)updateSliderOutput:(NSInteger)tag text:(NSString *)text {
    UILabel *output = (UILabel *)[self viewWithTag:900 + tag];
    if ([output isKindOfClass:UILabel.class]) {
        output.text = text;
    }
}

/** 将字段键和输入值交给控制器更新草稿。 */
- (void)notifyField:(NSString *)field value:(id)value {
    if (self.onValueChanged) {
        self.onValueChanged(field, value);
    }
}

#pragma mark - UITextFieldDelegate

/** 按下完成键时结束输入。 */
- (BOOL)textFieldShouldReturn:(UITextField *)textField {
    [textField resignFirstResponder];
    return YES;
}

@end
