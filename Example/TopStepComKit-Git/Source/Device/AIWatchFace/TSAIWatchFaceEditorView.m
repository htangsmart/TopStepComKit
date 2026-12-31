#import "TSAIWatchFaceEditorView.h"

#import "TSDialEditorAppearance.h"
#import "TSDialPreviewView.h"
#import "TSDialTimePositionView.h"

// 异步错误可能发生在布局完成后，文本变化时重新计算创作面板的高度。
@interface TSAIWatchFaceStatusLabel : UILabel
@end

@implementation TSAIWatchFaceStatusLabel
// 状态文本变化时通知创作面板重新布局。
- (void)setText:(NSString *)text {
    if (self.text == text || [self.text isEqualToString:text]) return;
    [super setText:text];
    [self.superview.superview setNeedsLayout];
}
@end

// 管理 AI 表盘编辑面板的控件及当前选择。
@interface TSAIWatchFaceEditorView ()
// 预览和创作面板共用一个滚动区域，底部安装操作由宿主固定。
@property (nonatomic, strong) UIView *sheet;
// 初始表盘示例下方的说明文字。
@property (nonatomic, strong) UILabel *exampleTitle;
// 首次创作时的引导标题。
@property (nonatomic, strong) UILabel *intro;
// 首次创作时的文字和语音输入提示。
@property (nonatomic, strong) UILabel *introDetail;
// 随编辑状态切换的灵感或背景标题。
@property (nonatomic, strong) UILabel *heading;
// 容纳描述输入框、语音和生成按钮的输入栏。
@property (nonatomic, strong) UIView *entry;
// 麦克风按钮与文字输入框之间的分隔线。
@property (nonatomic, strong) UIView *divider;
// 当前选中背景右下角的勾选标记。
@property (nonatomic, strong) UIImageView *selectionMark;
// 按展示顺序排列的四个素材按钮。
@property (nonatomic, copy) NSArray<UIButton *> *tiles;
// 是否已选中草稿并进入编辑状态。
@property (nonatomic, assign) BOOL hasDraft;
@end

@implementation TSAIWatchFaceEditorView

#pragma mark - 生命周期

// 首次创作和编辑态共用输入控件与四个素材槽。
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (!self) return nil;
    self.keyboardDismissMode = UIScrollViewKeyboardDismissModeInteractive;
    self.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    self.showsVerticalScrollIndicator = NO;
    _preview = [[TSDialPreviewView alloc] initWithFrame:CGRectZero];
    _example = [[TSDialPreviewView alloc] initWithFrame:CGRectZero];
    _preview.aiWatchFaceMode = YES;
    _example.aiWatchFaceMode = YES;
    [self addSubview:_example];
    [self addSubview:_preview];
    _exampleTitle = [TSDialEditorAppearance label:@"表盘效果示例" size:11 color:0x707869];
    _exampleTitle.textAlignment = NSTextAlignmentCenter;
    [self addSubview:_exampleTitle];

    _sheet = UIView.new;
    _sheet.backgroundColor = UIColor.whiteColor;
    _sheet.layer.cornerRadius = 26;
    _sheet.layer.maskedCorners = kCALayerMinXMinYCorner | kCALayerMaxXMinYCorner;
    [self addSubview:_sheet];
    _intro = [TSDialEditorAppearance label:@"想要怎样的表盘？" size:21 color:0x252823];
    _intro.font = [UIFont systemFontOfSize:21 weight:UIFontWeightSemibold];
    _introDetail = [TSDialEditorAppearance label:@"写一句描述，或点麦克风说出你的想法。" size:14 color:0x707869];
    _introDetail.adjustsFontSizeToFitWidth = YES;
    _heading = [TSDialEditorAppearance label:@"" size:15 color:0x252823];
    _heading.font = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
    _positions = [[TSDialTimePositionView alloc] initWithFrame:CGRectZero];
    _positions.aiWatchFaceMode = YES;
    _positions.hidden = YES;
    _status = TSAIWatchFaceStatusLabel.new;
    _status.font = [UIFont systemFontOfSize:13];
    _status.textColor = [TSDialEditorAppearance color:0x994425];
    _status.numberOfLines = 0;
    _status.accessibilityIdentifier = @"AIWatchFace.creationStatus";
    _cropButton = [self tool:@"调整图片" symbol:@"crop"];
    _cropButton.accessibilityIdentifier = @"AIWatchFace.crop";
    _photoButton = [self tool:@"从相册选图" symbol:@"photo"];
    _photoButton.accessibilityIdentifier = @"AIWatchFace.album";
    _retryButton = [self tool:@"暂按顶部时间安装，点此重试加载样式" symbol:@"arrow.clockwise"];
    _retryButton.hidden = YES;
    for (UIView *child in @[_intro, _introDetail, _heading, _positions, _status, _cropButton, _photoButton, _retryButton]) {
        [_sheet addSubview:child];
    }
    [self buildBackgrounds];
    [self buildPrompt];
    return self;
}

// 用可用高度适配小屏、键盘和横屏。内容超过窗口时滚动，不压缩操作区。
- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat width = CGRectGetWidth(self.bounds);
    if (width < 1) return;
    CGFloat visible = CGRectGetHeight(self.bounds);
    CGFloat inset = width < 370 ? 16 : 21;
    CGFloat inner = width - 2 * inset;
    CGFloat statusHeight = self.status.text.length ? ceil([self.status sizeThatFits:CGSizeMake(inner, CGFLOAT_MAX)].height) + 9 : 0;
    CGFloat timeHeight = self.positions.hidden ? (self.retryButton.hidden ? 0 : 44) : self.positions.preferredHeight;
    CGFloat minimum = (self.hasDraft ? 205 + timeHeight : 400) + statusHeight;
    CGFloat hero = MAX(188, MIN(self.hasDraft ? 320 : 315, visible - minimum));
    CGFloat card = MAX(minimum, visible - hero);
    self.example.frame = CGRectMake(0, 0, width, hero - 23);
    self.exampleTitle.frame = CGRectMake(0, hero - 24, width, 19);
    self.preview.frame = CGRectMake(0, 0, width, hero);
    self.sheet.frame = CGRectMake(0, hero, width, card);
    self.contentSize = CGSizeMake(width, hero + card);
    CGFloat top = self.hasDraft ? MIN(38, 10 + (card - minimum) / 2) : 17;
    self.intro.frame = CGRectMake(inset, top, inner, 30);
    self.introDetail.frame = CGRectMake(inset, top + 34, inner, 23);
    CGFloat entryTop = top + (self.hasDraft ? 118 : 71);
    self.entry.frame = CGRectMake(inset, entryTop, inner, 51);
    self.recordButton.frame = CGRectMake(0, 2, 43, 47);
    self.divider.frame = CGRectMake(43, 15, 1, 21);
    self.generateButton.frame = CGRectMake(inner - 80, 6, 74, 39);
    self.prompt.frame = CGRectMake(53, 1, inner - 139, 49);
    self.cancelButton.frame = self.generateButton.frame;
    CGFloat statusTop = self.cancelButton.hidden ? entryTop + 56 : entryTop + 5;
    self.status.frame = CGRectMake(inset + (self.cancelButton.hidden ? 0 : 14), statusTop,
        self.cancelButton.hidden ? inner : inner - 105, self.cancelButton.hidden ? statusHeight : 41);
    CGFloat headingTop = self.hasDraft ? top : entryTop + 60 + statusHeight;
    self.heading.frame = CGRectMake(inset, headingTop, inner - 110, 43);
    self.cropButton.frame = CGRectMake(width - inset - 94, headingTop, 94, 44);
    CGFloat gap = width < 370 ? 7 : 9;
    CGFloat itemWidth = self.hasDraft ? (inner - gap * 4) / 5 : (inner - gap) / 2;
    CGFloat itemHeight = self.hasDraft ? 57 : 82;
    CGFloat tilesTop = headingTop + 46;
    for (NSUInteger index = 0; index < self.tiles.count; index++) {
        UIButton *tile = self.tiles[index];
        CGFloat column = self.hasDraft ? index : index % 2;
        CGFloat row = self.hasDraft ? 0 : index / 2;
        tile.frame = CGRectMake(inset + column * (itemWidth + gap), tilesTop + row * (itemHeight + gap), itemWidth, itemHeight);
        [tile viewWithTag:100].frame = tile.bounds;
        [tile viewWithTag:101].frame = CGRectMake(0, itemHeight - 28, itemWidth, 28);
    }
    self.photoButton.frame = self.hasDraft ? CGRectMake(width - inset - itemWidth, tilesTop, itemWidth, itemHeight)
        : CGRectMake(width - inset - 116, headingTop, 116, 44);
    if (self.selectionMark.superview) {
        self.selectionMark.frame = CGRectMake(itemWidth - 21, itemHeight - 21, 18, 18);
    }
    self.positions.frame = CGRectMake(inset, entryTop + 65 + statusHeight, inner, timeHeight);
    self.retryButton.frame = self.positions.frame;
}

#pragma mark - 公开方法

// 保留控件实例，避免进度变化干扰输入光标和读屏焦点。
- (void)updateDrafts:(NSArray<NSDictionary *> *)drafts selected:(NSDictionary *)selected
            editable:(BOOL)editable busy:(BOOL)busy {
    BOOL editing = selected != nil;
    BOOL changed = self.hasDraft != editing;
    self.hasDraft = editing;
    self.intro.hidden = self.introDetail.hidden = editing;
    self.example.hidden = self.exampleTitle.hidden = editing;
    self.preview.hidden = !editing;
    self.cropButton.hidden = !editing;
    self.heading.attributedText = editing ? [self numberedHeading] : [[NSAttributedString alloc] initWithString:@"试试这些灵感"];
    self.cancelButton.hidden = !busy;
    self.generateButton.hidden = self.prompt.hidden = self.recordButton.hidden = self.divider.hidden = busy;
    self.positions.userInteractionEnabled = editable;
    self.positions.alpha = editable ? 1 : 0.5;
    self.status.textColor = [TSDialEditorAppearance color:busy ? 0x647757 : 0x994425];
    if (changed || !self.photoButton.configuration) [self updateAlbumAppearance];
    [self.selectionMark removeFromSuperview];
    for (NSUInteger index = 0; index < self.tiles.count; index++) {
        UIButton *tile = self.tiles[index];
        NSDictionary *record = drafts[index];
        BOOL active = selected == record;
        UIImageView *imageView = [tile viewWithTag:100];
        imageView.image = record[@"image"];
        UILabel *title = [tile viewWithTag:101];
        title.text = [@"   " stringByAppendingString:record[@"name"]];
        title.hidden = editing;
        tile.enabled = editable;
        tile.alpha = editable ? 1 : .65;
        tile.accessibilityLabel = record[@"name"];
        tile.accessibilityTraits = UIAccessibilityTraitButton | (active ? UIAccessibilityTraitSelected : 0);
        tile.layer.borderWidth = active ? 2 : 0;
        if (active) [tile addSubview:self.selectionMark];
    }
    [self setNeedsLayout];
}

#pragma mark - 私有方法

// 统一入口的辅助按钮。
- (UIButton *)tool:(NSString *)title symbol:(NSString *)symbol {
    UIButtonConfiguration *config = UIButtonConfiguration.plainButtonConfiguration;
    config.contentInsets = NSDirectionalEdgeInsetsZero;
    config.baseForegroundColor = [TSDialEditorAppearance color:0x607253];
    config.attributedTitle = [[NSAttributedString alloc] initWithString:title
        attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:13 weight:UIFontWeightMedium]}];
    config.image = [UIImage systemImageNamed:symbol withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:14]];
    config.imagePadding = 5;
    UIButton *button = [UIButton buttonWithConfiguration:config primaryAction:nil];
    button.contentHorizontalAlignment = UIControlContentHorizontalAlignmentTrailing;
    return button;
}

// 背景标题沿用普通编辑器的序号、颜色。
- (NSAttributedString *)numberedHeading {
    NSMutableAttributedString *title = [[NSMutableAttributedString alloc] initWithString:@"01   " attributes:@{
        NSFontAttributeName:[UIFont systemFontOfSize:11 weight:UIFontWeightSemibold],
        NSForegroundColorAttributeName:[TSDialEditorAppearance color:0x8D9585]}];
    [title appendAttributedString:[[NSAttributedString alloc] initWithString:@"表盘背景"]];
    return title;
}

// 从原型导出的四张纯背景，首次点击使用对应提示词发起真实生成。
- (void)buildBackgrounds {
    NSArray *names = @[@"落日松林", @"海岸公路", @"蓝色海豚", @"星夜山谷"];
    NSArray *prompts = @[@"落日下的松林与湖面，一叶小舟", @"红色跑车驶过海岸公路", @"跃出海面的蓝色海豚", @"星空下的蓝色山谷与湖泊"];
    NSArray *keys = @[@"lake", @"drive", @"dolphin", @"night"];
    NSMutableArray *items = NSMutableArray.array;
    NSMutableArray *buttons = NSMutableArray.array;
    for (NSUInteger index = 0; index < keys.count; index++) {
        UIImage *image = [UIImage imageNamed:[@"ts_ai_dial_" stringByAppendingString:keys[index]]];
        if (!image) image = [UIImage systemImageNamed:@"photo"];
        [items addObject:@{@"name":names[index], @"image":image, @"source":image, @"prompt":prompts[index]}];
        UIButton *tile = [UIButton buttonWithType:UIButtonTypeCustom];
        tile.clipsToBounds = YES;
        tile.layer.cornerRadius = 12;
        tile.layer.borderColor = [TSDialEditorAppearance color:0xF16D43].CGColor;
        tile.accessibilityIdentifier = [@"AIWatchFace.background." stringByAppendingString:keys[index]];
        [tile addTarget:self action:@selector(selectBackground:) forControlEvents:UIControlEventTouchUpInside];
        UIImageView *art = UIImageView.new;
        art.tag = 100;
        art.contentMode = UIViewContentModeScaleAspectFill;
        art.clipsToBounds = YES;
        [tile addSubview:art];
        UILabel *label = [TSDialEditorAppearance label:@"" size:12 color:0xFFFFFF];
        label.backgroundColor = [UIColor colorWithWhite:0 alpha:.26];
        label.tag = 101;
        [tile addSubview:label];
        [self.sheet addSubview:tile];
        [buttons addObject:tile];
    }
    _tiles = buttons.copy;
    _inspirations = items.copy;
    _selectionMark = [[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"checkmark.circle.fill"]];
    _selectionMark.tintColor = [TSDialEditorAppearance color:0xF16D43];
    _selectionMark.backgroundColor = UIColor.whiteColor;
    _selectionMark.layer.cornerRadius = 9;
}

// 原型的相册入口在首次创作时显示完整标题，编辑时成为第五个素材槽。
- (void)updateAlbumAppearance {
    UIButtonConfiguration *config = self.photoButton.configuration;
    NSString *text = self.hasDraft ? @"相册" : @"从相册选图";
    config.attributedTitle = [[NSAttributedString alloc] initWithString:text attributes:@{
        NSFontAttributeName:[UIFont systemFontOfSize:self.hasDraft ? 11 : 13 weight:UIFontWeightMedium]}];
    config.imagePlacement = self.hasDraft ? NSDirectionalRectEdgeTop : NSDirectionalRectEdgeLeading;
    config.background.backgroundColor = [TSDialEditorAppearance color:self.hasDraft ? 0xF7F8F3 : 0xFFFFFF];
    config.background.cornerRadius = 12;
    config.background.strokeWidth = self.hasDraft ? 1 : 0;
    config.background.strokeColor = [TSDialEditorAppearance color:0xDCE2D5];
    self.photoButton.contentHorizontalAlignment = self.hasDraft ? UIControlContentHorizontalAlignmentCenter : UIControlContentHorizontalAlignmentTrailing;
    self.photoButton.configuration = config;
}

// 语音、文字和生成只占一行，正在制作时显示状态和取消。
- (void)buildPrompt {
    _entry = UIView.new;
    _entry.layer.cornerRadius = 15;
    _entry.backgroundColor = [TSDialEditorAppearance color:0xF6F7F3];
    _entry.layer.borderWidth = 1;
    _entry.layer.borderColor = [TSDialEditorAppearance color:0xEBEEE6].CGColor;
    [self.sheet insertSubview:_entry belowSubview:self.status];
    _recordButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [_recordButton setImage:[UIImage systemImageNamed:@"mic"] forState:UIControlStateNormal];
    _recordButton.tintColor = [TSDialEditorAppearance color:0x43543D];
    _recordButton.accessibilityLabel = @"语音描述";
    _recordButton.accessibilityIdentifier = @"AIWatchFace.voice";
    _divider = UIView.new;
    _divider.backgroundColor = [TSDialEditorAppearance color:0xD7DCCF];
    _prompt = UITextField.new;
    _prompt.accessibilityIdentifier = @"AIWatchFace.prompt";
    _prompt.placeholder = @"描述你想要的画面";
    _prompt.font = [UIFont systemFontOfSize:14];
    _prompt.returnKeyType = UIReturnKeyDone;
    _prompt.clearButtonMode = UITextFieldViewModeWhileEditing;
    _generateButton = [self tool:@"生成" symbol:@"sparkles"];
    _generateButton.accessibilityIdentifier = @"AIWatchFace.generate";
    _generateButton.contentHorizontalAlignment = UIControlContentHorizontalAlignmentCenter;
    UIButtonConfiguration *config = _generateButton.configuration;
    config.baseForegroundColor = UIColor.whiteColor;
    config.background.backgroundColor = [TSDialEditorAppearance color:0x43543D];
    config.background.cornerRadius = 11;
    _generateButton.configuration = config;
    _cancelButton = [self tool:@"取消" symbol:@"xmark"];
    _cancelButton.contentHorizontalAlignment = UIControlContentHorizontalAlignmentCenter;
    _cancelButton.accessibilityIdentifier = @"AIWatchFace.cancelCreation";
    for (UIView *child in @[_recordButton, _divider, _prompt, _generateButton, _cancelButton]) {
        [_entry addSubview:child];
    }
}

// 事件不携带图片，读取当前受控的槽位版本。
- (void)selectBackground:(UIButton *)sender {
    NSUInteger index = [self.tiles indexOfObject:sender];
    if (self.onSelection && index != NSNotFound) self.onSelection(index);
}

@end
