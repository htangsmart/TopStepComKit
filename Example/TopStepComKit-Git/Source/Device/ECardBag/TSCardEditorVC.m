#import "TSCardEditorVC.h"
#import <PhotosUI/PhotosUI.h>
#import "TSCardQRImageReader.h"

@interface TSCardEditorVC () <UITextViewDelegate, PHPickerViewControllerDelegate>
@property (nonatomic, strong) TSCardSession *session;
@property (nonatomic, strong) TSECardModel *existing;
@property (nonatomic, assign) TSECardType type;
@property (nonatomic, strong) UITextField *nameField;
@property (nonatomic, strong) UITextView *contentField;
@property (nonatomic, strong) UILabel *nameCounter;
@property (nonatomic, strong) UILabel *contentCounter;
@property (nonatomic, strong) UILabel *inputHint;
@property (nonatomic, strong) UILabel *formNote;
@property (nonatomic, strong) UIButton *photoButton;
@property (nonatomic, strong) UILabel *photoStatus;
@property (nonatomic, assign) BOOL readingPhoto;
@property (nonatomic, assign) BOOL saving;
@property (nonatomic, assign) BOOL previousSwipeEnabled;
@end

@implementation TSCardEditorVC

#pragma mark - 生命周期

- (instancetype)initWithSession:(TSCardSession *)session type:(TSECardType)type existingCard:(TSECardModel *)existing {
    self = [super init];
    if (self) {
        _session = session;
        _type = type;
        _existing = existing;
    }
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = NSLocalizedString(self.existing ? @"ecard.edit" : @"ecard.create", nil);
    self.navigationItem.leftBarButtonItem =
        [[UIBarButtonItem alloc] initWithTitle:NSLocalizedString(@"general.cancel", nil)
                                         style:UIBarButtonItemStylePlain
                                        target:self
                                        action:@selector(cancelEditing)];
    [self addTypeSummary];
    if (self.session.supportsNames && [TSCardCatalog isCustomType:self.type]) {
        [self addNameField];
    }
    [self addContentField];
    self.formNote = [TSCardPageVC labelWithText:nil style:UIFontTextStyleFootnote];
    self.formNote.textColor = TSColor_Danger;
    [self.contentStack addArrangedSubview:self.formNote];
    [self setPrimaryTitle:NSLocalizedString(@"ecard.save", nil) action:@selector(saveTapped)];
    [self updateValidation];
}

- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    self.previousSwipeEnabled = self.navigationController.interactivePopGestureRecognizer.enabled;
    self.navigationController.interactivePopGestureRecognizer.enabled = NO;
}

- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    self.navigationController.interactivePopGestureRecognizer.enabled = self.previousSwipeEnabled;
}

#pragma mark - 私有方法

- (void)addTypeSummary {
    UILabel *title = [TSCardPageVC labelWithText:[TSCardCatalog titleForType:self.type] style:UIFontTextStyleHeadline];
    NSString *category = [TSCardCatalog titleForGroup:[TSCardCatalog groupForType:self.type]];
    NSString *kind = NSLocalizedString([TSCardCatalog isCustomType:self.type] ? @"ecard.customType" : @"ecard.fixed", nil);
    UILabel *subtitle = [TSCardPageVC labelWithText:[NSString stringWithFormat:@"%@ · %@", category, kind]
                                             style:UIFontTextStyleCaption1];
    subtitle.textColor = TSColor_Gray;
    UIStackView *labels = [[UIStackView alloc] initWithArrangedSubviews:@[title, subtitle]];
    labels.axis = UILayoutConstraintAxisVertical;
    labels.spacing = 3;
    UIStackView *row = [[UIStackView alloc] initWithArrangedSubviews:@[[TSCardPageVC tileForType:self.type], labels]];
    row.alignment = UIStackViewAlignmentCenter;
    row.spacing = 12;
    row.layoutMarginsRelativeArrangement = YES;
    row.layoutMargins = UIEdgeInsetsMake(12, 12, 12, 12);
    row.backgroundColor = [TSCardPageVC.accentColor colorWithAlphaComponent:.08];
    row.layer.cornerRadius = 15;
    [self.contentStack addArrangedSubview:row];
}

- (void)addNameField {
    NSString *label = NSLocalizedString(@"ecard.name", nil);
    [self.contentStack addArrangedSubview:[TSCardPageVC labelWithText:label style:UIFontTextStyleHeadline]];
    self.nameField = [UITextField new];
    self.nameField.accessibilityLabel = label;
    self.nameField.borderStyle = UITextBorderStyleRoundedRect;
    self.nameField.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    self.nameField.adjustsFontForContentSizeCategory = YES;
    self.nameField.enabled = !self.existing;
    self.nameField.text = [TSCardCatalog nameOfCard:self.existing];
    self.nameField.placeholder = NSLocalizedString(self.existing ? @"ecard.unnamed" : @"ecard.optionalName", nil);
    [self.nameField.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [self.nameField addTarget:self action:@selector(updateValidation) forControlEvents:UIControlEventEditingChanged];
    [self.contentStack addArrangedSubview:self.nameField];
    self.nameCounter = [TSCardPageVC labelWithText:nil style:UIFontTextStyleCaption1];
    [self.contentStack addArrangedSubview:self.nameCounter];
}

- (void)addContentField {
    NSString *label = NSLocalizedString(@"ecard.content", nil);
    self.photoButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [self.photoButton setTitle:NSLocalizedString(@"ecard.pickPhoto", nil) forState:UIControlStateNormal];
    self.photoButton.titleLabel.font = [UIFont preferredFontForTextStyle:UIFontTextStyleSubheadline];
    self.photoButton.titleLabel.adjustsFontForContentSizeCategory = YES;
    [self.photoButton addTarget:self action:@selector(choosePhoto) forControlEvents:UIControlEventTouchUpInside];
    [self.photoButton.heightAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    UILabel *heading = [TSCardPageVC labelWithText:label style:UIFontTextStyleHeadline];
    UIStackView *header = [[UIStackView alloc] initWithArrangedSubviews:@[heading, self.photoButton]];
    header.spacing = 8;
    header.alignment = UIStackViewAlignmentCenter;
    [self.photoButton setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    [self.contentStack addArrangedSubview:header];
    self.contentField = [UITextView new];
    self.contentField.accessibilityLabel = label;
    self.contentField.accessibilityHint = NSLocalizedString(@"ecard.inputHint", nil);
    self.contentField.text = self.existing.cardURL;
    self.contentField.font = [UIFont preferredFontForTextStyle:UIFontTextStyleBody];
    self.contentField.adjustsFontForContentSizeCategory = YES;
    self.contentField.autocorrectionType = UITextAutocorrectionTypeNo;
    self.contentField.autocapitalizationType = UITextAutocapitalizationTypeNone;
    self.contentField.smartDashesType = UITextSmartDashesTypeNo;
    self.contentField.smartQuotesType = UITextSmartQuotesTypeNo;
    self.contentField.layer.borderWidth = 1;
    self.contentField.layer.borderColor = TSColor_Separator.CGColor;
    self.contentField.layer.cornerRadius = 10;
    self.contentField.textContainerInset = UIEdgeInsetsMake(12, 10, 12, 10);
    self.contentField.delegate = self;
    [self.contentField.heightAnchor constraintGreaterThanOrEqualToConstant:128].active = YES;
    self.inputHint = [TSCardPageVC labelWithText:NSLocalizedString(@"ecard.inputHint", nil) style:UIFontTextStyleBody];
    self.inputHint.textColor = TSColor_Gray;
    self.inputHint.isAccessibilityElement = NO;
    self.inputHint.translatesAutoresizingMaskIntoConstraints = NO;
    [self.contentField addSubview:self.inputHint];
    [NSLayoutConstraint activateConstraints:@[
        [self.inputHint.topAnchor constraintEqualToAnchor:self.contentField.topAnchor constant:12],
        [self.inputHint.leadingAnchor constraintEqualToAnchor:self.contentField.leadingAnchor constant:15],
        [self.inputHint.widthAnchor constraintLessThanOrEqualToAnchor:self.contentField.widthAnchor constant:-30]
    ]];
    [self.contentStack addArrangedSubview:self.contentField];
    self.contentCounter = [TSCardPageVC labelWithText:nil style:UIFontTextStyleCaption1];
    [self.contentStack addArrangedSubview:self.contentCounter];
    self.photoStatus = [TSCardPageVC labelWithText:nil style:UIFontTextStyleFootnote];
    self.photoStatus.hidden = YES;
    [self.contentStack addArrangedSubview:self.photoStatus];
}

// 仅请求用户选中的一张图片。
- (void)choosePhoto {
    [self.view endEditing:YES];
    PHPickerConfiguration *configuration = [PHPickerConfiguration new];
    configuration.filter = PHPickerFilter.imagesFilter;
    configuration.selectionLimit = 1;
    PHPickerViewController *picker = [[PHPickerViewController alloc] initWithConfiguration:configuration];
    picker.delegate = self;
    [self presentViewController:picker animated:YES completion:nil];
}

// 只有当前连接返回唯一可读的码时才替换输入框。
- (void)importPhoto:(NSItemProvider *)provider {
    self.readingPhoto = YES;
    [self showPhotoStatus:@"ecard.readingPhoto"];
    [self updateValidation];
    __weak typeof(self) weakSelf = self;
    [TSCardQRImageReader readFromProvider:provider completion:^(NSArray<NSString *> *messages) {
        typeof(self) editor = weakSelf;
        if (!editor) {
            return;
        }
        editor.readingPhoto = NO;
        if (editor.session.isCurrent) {
            NSString *status = @"ecard.unreadablePhoto";
            if (messages.count == 1) {
                editor.contentField.text = messages.firstObject;
                status = @"ecard.photoFilled";
            } else if (messages) {
                status = messages.count ? @"ecard.multipleQR" : @"ecard.noQR";
            }
            [editor showPhotoStatus:status];
            TSLog(@"[ECardBag] photo import result=%@", status);
        } else {
            editor.photoStatus.hidden = YES;
        }
        [editor updateValidation];
    }];
}

// 用同一条状态文字向屏幕和旁白报告识别结果。
- (void)showPhotoStatus:(NSString *)key {
    self.photoStatus.text = NSLocalizedString(key, nil);
    self.photoStatus.hidden = NO;
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, self.photoStatus.text);
}

// 校验使用 UTF-8 字节数，保留用户输入的原始内容和首尾空白。
- (void)updateValidation {
    NSUInteger nameBytes = [self.nameField.text lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
    NSUInteger contentBytes = [self.contentField.text lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
    NSInteger limit = self.session.contentLimit;
    self.nameCounter.text =
        [NSString stringWithFormat:@"%@ · %lu / 31 B",
                                   NSLocalizedString(self.existing ? @"ecard.lockedName" : @"ecard.anonymousHint", nil),
                                   (unsigned long)nameBytes];
    self.contentCounter.text =
        [NSString stringWithFormat:@"UTF-8 · %lu / %ld B", (unsigned long)contentBytes, (long)limit];
    self.nameCounter.textColor = nameBytes > 31 ? TSColor_Danger : TSColor_Gray;
    self.contentCounter.textColor = (NSInteger)contentBytes > limit ? TSColor_Danger : TSColor_Gray;
    self.inputHint.hidden = self.contentField.text.length > 0;
    self.formNote.text = [self warningForNameBytes:nameBytes contentBytes:contentBytes];
    self.formNote.hidden = !self.formNote.text.length;
    NSString *trimmed =
        [self.contentField.text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    BOOL canEditContent = self.session.isCurrent && !self.saving && !self.readingPhoto;
    self.photoButton.enabled = canEditContent;
    self.contentField.editable = canEditContent;
    self.primaryButton.enabled = canEditContent && trimmed.length && nameBytes <= 31 && (NSInteger)contentBytes <= limit;
    self.primaryButton.alpha = self.primaryButton.enabled ? 1 : .55;
}

// 超限时保留原文；新建同名卡先提示，再在保存时要求显式确认。
- (NSString *)warningForNameBytes:(NSUInteger)nameBytes contentBytes:(NSUInteger)contentBytes {
    if (nameBytes > 31) {
        return NSLocalizedString(@"ecard.nameTooLong", nil);
    }
    if ((NSInteger)contentBytes > self.session.contentLimit) {
        return NSLocalizedString(@"ecard.contentTooLong", nil);
    }
    if (self.existing || ![TSCardCatalog isCustomType:self.type]) {
        return nil;
    }
    NSArray *records = [self.session recordsForGroup:[TSCardCatalog groupForType:self.type]];
    BOOL duplicate = [TSCardCatalog recordWithType:self.type name:self.nameField.text inRecords:records] != nil;
    return duplicate ? NSLocalizedString(@"ecard.duplicateHint", nil) : nil;
}

- (void)cancelEditing {
    if (self.saving) {
        return;
    }
    BOOL changed = ![self.contentField.text isEqualToString:self.existing.cardURL ?: @""] ||
                   ![(self.nameField.text ?: @"") isEqualToString:[TSCardCatalog nameOfCard:self.existing] ?: @""];
    if (!changed) {
        [self.navigationController popViewControllerAnimated:YES];
        return;
    }
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:NSLocalizedString(@"ecard.discard", nil)
                                                                   message:nil
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.keepEditing", nil)
                                              style:UIAlertActionStyleCancel
                                            handler:nil]];
    [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.leave", nil)
                                              style:UIAlertActionStyleDestructive
                                            handler:^(UIAlertAction *action) {
                                                [self.navigationController popViewControllerAnimated:YES];
                                            }]];
    [self presentViewController:alert animated:YES completion:nil];
}

- (void)saveTapped {
    if (!self.primaryButton.enabled) {
        return;
    }
    [self.view endEditing:YES];
    TSECardModel *card = [TSECardModel cardWithType:self.type url:self.contentField.text];
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if (self.session.supportsNames) {
        NSString *name = self.existing ? [TSCardCatalog nameOfCard:self.existing] : self.nameField.text;
        if (name.length) {
            card.cardName = name;
        }
    }
#endif
    NSArray *records = [self.session recordsForGroup:[TSCardCatalog groupForType:self.type]];
    if (!self.existing && [TSCardCatalog recordMatching:card inRecords:records]) {
        UIAlertController *alert =
            [UIAlertController alertControllerWithTitle:NSLocalizedString(@"ecard.overwrite", nil)
                                                message:[TSCardCatalog titleForCard:card]
                                         preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.keepEditing", nil)
                                                  style:UIAlertActionStyleCancel
                                                handler:nil]];
        [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.replace", nil)
                                                  style:UIAlertActionStyleDestructive
                                                handler:^(UIAlertAction *action) {
                                                    [self writeCard:card];
                                                }]];
        [self presentViewController:alert animated:YES completion:nil];
        return;
    }
    [self writeCard:card];
}

- (void)writeCard:(TSECardModel *)card {
    if (self.saving || !self.session.isCurrent) {
        return;
    }
    self.saving = YES;
    self.nameField.enabled = NO;
    self.navigationItem.leftBarButtonItem.enabled = NO;
    [self.primaryButton setTitle:NSLocalizedString(@"ecard.saving", nil) forState:UIControlStateNormal];
    [self updateValidation];
    __weak typeof(self) weakSelf = self;
    [self.session saveCard:card
                completion:^(TSCardWriteResult result, NSError *error) {
                    [weakSelf finishWrite:result card:card error:error];
                }];
}

- (void)finishWrite:(TSCardWriteResult)result card:(TSECardModel *)card error:(NSError *)error {
    if (result == TSCardWriteResultVerified || result == TSCardWriteResultAcknowledged) {
        if (self.onFinish) {
            self.onFinish(card, result);
        }
        return;
    }
    self.saving = NO;
    self.nameField.enabled = !self.existing;
    self.navigationItem.leftBarButtonItem.enabled = YES;
    [self.primaryButton setTitle:NSLocalizedString(@"ecard.save", nil) forState:UIControlStateNormal];
    [self updateValidation];
    BOOL uncertain = result == TSCardWriteResultUnconfirmed;
    UIAlertController *alert = [UIAlertController
        alertControllerWithTitle:NSLocalizedString(uncertain ? @"ecard.uncertain" : @"ecard.rejected", nil)
                         message:uncertain ? NSLocalizedString(@"ecard.uncertainHint", nil) : error.localizedDescription
                  preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.keepEditing", nil)
                                              style:UIAlertActionStyleCancel
                                            handler:nil]];
    if (uncertain) {
        [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"ecard.inspect", nil)
                                                  style:UIAlertActionStyleDefault
                                                handler:^(UIAlertAction *action) {
                                                    if (self.onFinish) {
                                                        self.onFinish(nil, result);
                                                    }
                                                }]];
    }
    [self presentViewController:alert animated:YES completion:nil];
}

#pragma mark - PHPickerViewControllerDelegate / UITextViewDelegate

// 取消选图时保留草稿；选中后等选择器关闭再显示识别状态。
- (void)picker:(PHPickerViewController *)picker didFinishPicking:(NSArray<PHPickerResult *> *)results {
    NSItemProvider *provider = results.firstObject.itemProvider;
    [picker dismissViewControllerAnimated:YES completion:^{
        if (provider && self.session.isCurrent) {
            [self importPhoto:provider];
        }
    }];
}

- (void)textViewDidChange:(UITextView *)textView {
    self.photoStatus.hidden = YES;
    [self updateValidation];
}
@end
