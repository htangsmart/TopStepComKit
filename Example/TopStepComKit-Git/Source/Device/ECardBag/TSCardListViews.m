#import "TSCardListViews.h"

@implementation TSCardOverviewView

#pragma mark - 生命周期

- (instancetype)initWithCount:(NSString *)count caption:(NSString *)caption categories:(NSString *)categories {
    self = [super initWithFrame:CGRectZero];
    if (!self) {
        return nil;
    }
    self.backgroundColor = TSCardPageVC.accentColor;
    self.layer.cornerRadius = 20;
    self.clipsToBounds = YES;
    UIImageView *art = [[UIImageView alloc] initWithImage:[UIImage imageNamed:@"ts_card_wallet"]];
    art.contentMode = UIViewContentModeScaleAspectFill;
    art.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:art];
    UILabel *title = [TSCardPageVC labelWithText:caption style:UIFontTextStyleFootnote];
    UILabel *number = [TSCardPageVC labelWithText:count style:UIFontTextStyleLargeTitle];
    number.font =
        [[UIFontMetrics metricsForTextStyle:UIFontTextStyleLargeTitle] scaledFontForFont:[UIFont systemFontOfSize:51]];
    UILabel *unit = [TSCardPageVC labelWithText:NSLocalizedString(@"ecard.cardsUnit", nil)
                                          style:UIFontTextStyleSubheadline];
    UIStackView *countLine = [[UIStackView alloc] initWithArrangedSubviews:@[ number, unit ]];
    countLine.alignment = UIStackViewAlignmentLastBaseline;
    countLine.spacing = 6;
    UILabel *summary = [TSCardPageVC labelWithText:categories style:UIFontTextStyleCaption1];
    for (UILabel *label in @[ title, number, unit, summary ]) {
        label.textColor = UIColor.whiteColor;
    }
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[ title, countLine, summary ]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 3;
    stack.alignment = UIStackViewAlignmentLeading;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[
        [art.topAnchor constraintEqualToAnchor:self.topAnchor],
        [art.bottomAnchor constraintEqualToAnchor:self.bottomAnchor],
        [art.leadingAnchor constraintEqualToAnchor:self.leadingAnchor],
        [art.trailingAnchor constraintEqualToAnchor:self.trailingAnchor],
        [self.heightAnchor constraintGreaterThanOrEqualToConstant:144],
        [stack.centerYAnchor constraintEqualToAnchor:self.centerYAnchor],
        [stack.leadingAnchor constraintEqualToAnchor:self.leadingAnchor constant:18],
        [stack.widthAnchor constraintLessThanOrEqualToAnchor:self.widthAnchor multiplier:.63],
        [stack.topAnchor constraintGreaterThanOrEqualToAnchor:self.topAnchor constant:12]
    ]];
    self.isAccessibilityElement = YES;
    self.accessibilityLabel = [@[ caption, count, unit.text, categories ] componentsJoinedByString:@" "];
    return self;
}
@end

@interface TSCardRowControl ()
@property (nonatomic, strong) UILabel *checkmark;
@property (nonatomic, strong) UILabel *disclosure;
@end

@implementation TSCardRowControl

#pragma mark - 生命周期

- (instancetype)initWithCard:(TSECardModel *)card {
    self = [super initWithFrame:CGRectZero];
    if (!self) {
        return nil;
    }
    _card = card;
    UILabel *name = [TSCardPageVC labelWithText:[TSCardCatalog titleForCard:card] style:UIFontTextStyleHeadline];
    name.numberOfLines = 1;
    TSCardGroup category = [TSCardCatalog groupForType:card.cardType];
    NSString *kind = [TSCardCatalog isCustomType:card.cardType] ? [TSCardCatalog titleForType:card.cardType]
                                                                : NSLocalizedString(@"ecard.fixed", nil);
    NSString *subtitle = [NSString stringWithFormat:@"%@ · %@", [TSCardCatalog titleForGroup:category], kind];
    UILabel *detail = [TSCardPageVC labelWithText:subtitle style:UIFontTextStyleCaption1];
    detail.textColor = TSColor_Gray;
    UIStackView *labels = [[UIStackView alloc] initWithArrangedSubviews:@[ name, detail ]];
    labels.axis = UILayoutConstraintAxisVertical;
    labels.spacing = 3;
    UIStackView *row =
        [[UIStackView alloc] initWithArrangedSubviews:@[ [TSCardPageVC tileForType:card.cardType], labels ]];
    row.spacing = 10;
    row.alignment = UIStackViewAlignmentCenter;
    UILabel *chevron = [TSCardPageVC labelWithText:@"›" style:UIFontTextStyleHeadline];
    [chevron setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    chevron.textColor = TSColor_Gray;
    self.disclosure = chevron;
    [row addArrangedSubview:chevron];
    self.checkmark = [UILabel new];
    self.checkmark.textAlignment = NSTextAlignmentCenter;
    self.checkmark.font = [UIFont boldSystemFontOfSize:15];
    self.checkmark.textColor = UIColor.whiteColor;
    self.checkmark.layer.borderWidth = 1;
    self.checkmark.layer.cornerRadius = 11;
    self.checkmark.clipsToBounds = YES;
    self.checkmark.hidden = YES;
    NSLayoutConstraint *checkWidth = [self.checkmark.widthAnchor constraintEqualToConstant:22];
    // 普通模式下 UIStackView 将标记折叠至零宽。
    checkWidth.priority = UILayoutPriorityRequired - 1;
    checkWidth.active = YES;
    [self.checkmark.heightAnchor constraintEqualToConstant:22].active = YES;
    [row insertArrangedSubview:self.checkmark atIndex:0];
    row.userInteractionEnabled = NO;
    row.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:row];
    [NSLayoutConstraint activateConstraints:@[
        [self.heightAnchor constraintGreaterThanOrEqualToConstant:64],
        [row.leadingAnchor constraintEqualToAnchor:self.leadingAnchor constant:12],
        [row.trailingAnchor constraintEqualToAnchor:self.trailingAnchor constant:-12],
        [row.topAnchor constraintEqualToAnchor:self.topAnchor constant:10],
        [row.bottomAnchor constraintEqualToAnchor:self.bottomAnchor constant:-10]
    ]];
    self.isAccessibilityElement = YES;
    self.accessibilityTraits = UIAccessibilityTraitButton;
    self.accessibilityLabel = [NSString stringWithFormat:@"%@, %@", name.text, subtitle];
    return self;
}

#pragma mark - 公开方法

// 选择变化只更新行内标记，保留触控及辅助功能焦点。
- (void)showEditing:(BOOL)editing checked:(BOOL)checked {
    self.disclosure.hidden = editing;
    self.checkmark.hidden = !editing;
    self.checkmark.layer.borderColor = (checked ? TSCardPageVC.accentColor : TSColor_Gray).CGColor;
    self.checkmark.backgroundColor = checked ? TSCardPageVC.accentColor : UIColor.clearColor;
    self.checkmark.text = checked ? @"✓" : @"";
    self.backgroundColor = checked ? [TSCardPageVC.accentColor colorWithAlphaComponent:.09] : UIColor.clearColor;
    self.accessibilityTraits = UIAccessibilityTraitButton | (checked ? UIAccessibilityTraitSelected : 0);
}
@end
