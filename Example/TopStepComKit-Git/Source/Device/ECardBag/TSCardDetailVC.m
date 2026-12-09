#import "TSCardDetailVC.h"
#import <CoreImage/CoreImage.h>

@interface TSCardDetailVC ()
@property (nonatomic, strong) TSECardModel *card;
@property (nonatomic, copy) NSString *feedback;
@property (nonatomic, assign) BOOL writable;
@end

@implementation TSCardDetailVC

#pragma mark - 生命周期

- (instancetype)initWithCard:(TSECardModel *)card writable:(BOOL)writable feedback:(NSString *)feedback {
    self = [super init];
    if (self) {
        _card = card;
        _writable = writable;
        _feedback = [feedback copy];
    }
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = NSLocalizedString(@"ecard.detail", nil);
    UIStackView *panel = [UIStackView new];
    panel.axis = UILayoutConstraintAxisVertical;
    panel.alignment = UIStackViewAlignmentCenter;
    panel.spacing = 10;
    panel.layoutMarginsRelativeArrangement = YES;
    panel.layoutMargins = UIEdgeInsetsMake(18, 12, 18, 12);
    panel.layer.cornerRadius = 20;
    panel.layer.borderWidth = 1;
    panel.layer.borderColor = TSColor_Separator.CGColor;
    [panel addArrangedSubview:[TSCardPageVC tileForType:self.card.cardType]];
    UILabel *name = [TSCardPageVC labelWithText:[TSCardCatalog titleForCard:self.card] style:UIFontTextStyleTitle2];
    name.textAlignment = NSTextAlignmentCenter;
    [panel addArrangedSubview:name];
    NSString *category = [TSCardCatalog titleForGroup:[TSCardCatalog groupForType:self.card.cardType]];
    NSString *subtitle =
        [NSString stringWithFormat:@"%@ · %@", category, [TSCardCatalog titleForType:self.card.cardType]];
    [panel addArrangedSubview:[TSCardPageVC labelWithText:subtitle style:UIFontTextStyleFootnote]];
    [self.contentStack addArrangedSubview:panel];
    [self addQRCodeToPanel:panel];
    [self addContentSection];
    if (self.feedback.length) {
        UILabel *status = [TSCardPageVC labelWithText:self.feedback style:UIFontTextStyleFootnote];
        [self.contentStack addArrangedSubview:status];
        UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, self.feedback);
    }
    NSString *action = self.card.cardURL.length ? @"ecard.edit" : @"ecard.refill";
    [self setPrimaryTitle:NSLocalizedString(self.writable ? action : @"ecard.readOnly", nil)
                   action:@selector(editCard)];
    self.primaryButton.enabled = self.writable;
}

#pragma mark - 私有方法

- (void)addQRCodeToPanel:(UIStackView *)panel {
    UIImage *code = self.card.cardURL.length ? [self imageForContent:self.card.cardURL] : nil;
    if (!code) {
        NSString *key = self.card.cardURL.length ? @"ecard.qrUnavailable" : @"ecard.missing";
        [panel addArrangedSubview:[TSCardPageVC labelWithText:NSLocalizedString(key, nil) style:UIFontTextStyleBody]];
        return;
    }
    UIImageView *preview = [[UIImageView alloc] initWithImage:code];
    preview.contentMode = UIViewContentModeScaleAspectFit;
    preview.layer.magnificationFilter = kCAFilterNearest;
    preview.isAccessibilityElement = YES;
    preview.accessibilityLabel = NSLocalizedString(@"ecard.qr", nil);
    [panel addArrangedSubview:preview];
    NSLayoutConstraint *width = [preview.widthAnchor constraintEqualToConstant:208];
    width.priority = UILayoutPriorityDefaultHigh;
    [NSLayoutConstraint activateConstraints:@[
        width, [preview.widthAnchor constraintLessThanOrEqualToAnchor:panel.layoutMarginsGuide.widthAnchor],
        [preview.heightAnchor constraintEqualToAnchor:preview.widthAnchor]
    ]];
}

// Core Image 按原文编码，保留四模块白色静区，并按整倍数绘制避免模块模糊。
- (UIImage *)imageForContent:(NSString *)content {
    CIFilter *filter = [CIFilter filterWithName:@"CIQRCodeGenerator"];
    [filter setValue:[content dataUsingEncoding:NSUTF8StringEncoding] forKey:@"inputMessage"];
    [filter setValue:@"M" forKey:@"inputCorrectionLevel"];
    CIImage *matrix = filter.outputImage;
    if (!matrix) {
        return nil;
    }
    CGImageRef image = [[CIContext contextWithOptions:nil] createCGImage:matrix fromRect:matrix.extent];
    if (!image) {
        return nil;
    }
    CGFloat width = CGImageGetWidth(image) * 6;
    CGFloat margin = 4 * 6;
    CGSize size = CGSizeMake(width + margin * 2, width + margin * 2);
    UIGraphicsImageRendererFormat *format = [UIGraphicsImageRendererFormat defaultFormat];
    format.scale = 1;
    format.opaque = YES;
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:size format:format];
    UIImage *result = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [UIColor.whiteColor setFill];
        [context fillRect:(CGRect){CGPointZero, size}];
        CGContextSetInterpolationQuality(context.CGContext, kCGInterpolationNone);
        [[UIImage imageWithCGImage:image] drawInRect:CGRectMake(margin, margin, width, width)];
    }];
    CGImageRelease(image);
    return result;
}

- (void)addContentSection {
    [self.contentStack addArrangedSubview:[TSCardPageVC labelWithText:NSLocalizedString(@"ecard.content", nil)
                                                                style:UIFontTextStyleHeadline]];
    if (!self.card.cardURL.length) {
        [self.contentStack addArrangedSubview:[TSCardPageVC labelWithText:NSLocalizedString(@"ecard.missingHint", nil)
                                                                    style:UIFontTextStyleBody]];
        return;
    }
    // UITextView 提供系统选择和复制菜单，关闭链接检测以防误触打开内容。
    UITextView *raw = [UITextView new];
    raw.editable = NO;
    raw.selectable = YES;
    raw.scrollEnabled = NO;
    raw.dataDetectorTypes = UIDataDetectorTypeNone;
    raw.text = self.card.cardURL;
    raw.accessibilityLabel = NSLocalizedString(@"ecard.content", nil);
    raw.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    raw.adjustsFontForContentSizeCategory = YES;
    raw.layer.cornerRadius = 12;
    raw.backgroundColor = [TSCardPageVC.accentColor colorWithAlphaComponent:.07];
    raw.textContainerInset = UIEdgeInsetsMake(12, 8, 12, 8);
    [self.contentStack addArrangedSubview:raw];
}

- (void)editCard {
    if (self.onEdit) {
        self.onEdit();
    }
}
@end
