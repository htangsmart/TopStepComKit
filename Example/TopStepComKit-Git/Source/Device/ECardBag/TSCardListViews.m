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
    [row addArrangedSubview:chevron];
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
@end
