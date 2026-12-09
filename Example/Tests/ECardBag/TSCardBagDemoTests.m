#import <XCTest/XCTest.h>
#import <CoreImage/CoreImage.h>
#import <PhotosUI/PhotosUI.h>
#import <WebKit/WebKit.h>
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSCardPreviewVC.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSECardBagVC.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSCardEditorVC.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSCardDetailVC.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSCardListViews.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSCardTypePickerVC.h"
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"

typedef void (^TSFixtureRead)(NSArray<TSECardModel *> *, NSError *);

@interface TSCardEditorVC (PhotoFixture)
- (void)importPhoto:(NSItemProvider *)provider;
@end

@interface TSCardDetailVC (PhotoFixture)
- (UIImage *)imageForContent:(NSString *)content;
@end

@interface TSFixtureCardBag : NSObject <TSECardBagInterface>
@property (nonatomic, copy) NSArray *wallet;
@property (nonatomic, copy) NSArray *contacts;
@property (nonatomic, strong) NSError *contactError;
@property (nonatomic, strong) NSError *writeError;
@property (nonatomic, assign) BOOL holdRead;
@property (nonatomic, assign) BOOL walletUnavailable;
@property (nonatomic, assign) BOOL businessUnavailable;
@property (nonatomic, assign) BOOL titanUnavailable;
@property (nonatomic, copy) TSFixtureRead pendingRead;
@property (nonatomic, strong) TSECardModel *writtenCard;
@end

@implementation TSFixtureCardBag
- (BOOL)isSupport {
    return YES;
}
- (BOOL)isSupportPaymentCard {
    return !self.walletUnavailable;
}
- (BOOL)isSupportBusinessCard {
    return !self.businessUnavailable;
}
- (NSInteger)supportMaxCardURLByteCount {
    return 511;
}
- (void)getAllPaymentCardsCompletion:(TSFixtureRead)completion {
    if (self.holdRead) {
        self.pendingRead = completion;
        return;
    }
    completion(self.wallet ?: @[], nil);
}
- (void)getAllBusinessCardsCompletion:(TSFixtureRead)completion {
    completion(self.contacts ?: @[], self.contactError);
}
- (void)setPaymentCard:(TSECardModel *)card completion:(TSCompletionBlock)completion {
    self.writtenCard = card;
    completion(!self.writeError, self.writeError);
}
- (void)setBusinessCard:(TSECardModel *)card completion:(TSCompletionBlock)completion {
    [self setPaymentCard:card completion:completion];
}
#ifdef TS_ECARD_HAS_TITAN_QR_API
- (BOOL)isSupportTitanQRCode {
    return !self.titanUnavailable;
}
- (void)getAllTitanQRCodesCompletion:(TSFixtureRead)completion {
    completion(@[], nil);
}
- (void)setTitanQRCode:(TSECardModel *)card completion:(TSCompletionBlock)completion {
    [self setPaymentCard:card completion:completion];
}
#endif
@end

@interface TSECardBagVC (FixtureSession)
- (TSCardSession *)sessionForCurrentDevice;
- (void)renderList;
- (void)refresh;
- (void)chooseType;
@end

@interface TSFixtureWalletVC : TSECardBagVC
@property (nonatomic, strong) TSCardSession *fixture;
@property (nonatomic, copy) void (^onReady)(void);
@end
@implementation TSFixtureWalletVC
- (TSCardSession *)sessionForCurrentDevice {
    return self.fixture;
}
- (void)renderList {
    [super renderList];
    if (!self.fixture.isReading && self.primaryButton.enabled && self.onReady) {
        self.onReady();
        self.onReady = nil;
    }
}
@end

// 记录原生弹窗，检查编辑页实际产生的反馈及草稿内容。
@interface TSFixtureEditorVC : TSCardEditorVC
@property (nonatomic, strong) UIAlertController *feedbackAlert;
@property (nonatomic, strong) PHPickerViewController *photoPicker;
@end
@implementation TSFixtureEditorVC
- (void)presentViewController:(UIViewController *)controller
                     animated:(BOOL)animated
                   completion:(void (^)(void))completion {
    if ([controller isKindOfClass:UIAlertController.class]) {
        self.feedbackAlert = (UIAlertController *)controller;
    } else if ([controller isKindOfClass:PHPickerViewController.class]) {
        self.photoPicker = (PHPickerViewController *)controller;
    } else {
        [super presentViewController:controller animated:animated completion:completion];
        return;
    }
    if (completion) {
        completion();
    }
}
@end

@interface TSCardBagDemoTests : XCTestCase
@property (nonatomic, strong) TSFixtureCardBag *bag;
@property (nonatomic, strong) TSDeviceConnectionSnapshot *latest;
@end

@implementation TSCardBagDemoTests

- (void)setUp {
    [super setUp];
    self.bag = [TSFixtureCardBag new];
}

- (TSDeviceConnectionSnapshot *)snapshotForProvider:(TSSDKType)provider generation:(NSUInteger)generation {
    TSPeripheral *peripheral = [TSPeripheral new];
    peripheral.systemInfo = [TSPeripheralSystem new];
    peripheral.systemInfo.bleName = @"Titan Watch";
    return [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                              activeSDKType:provider
                                            connectionState:eTSBleStateConnected
                                                 peripheral:peripheral
                                                      error:nil
                                                 hasBinding:YES
                                               sessionReady:YES
                                       connectionGeneration:generation];
}

- (TSCardSession *)sessionForProvider:(TSSDKType)provider {
    self.latest = [self snapshotForProvider:provider generation:1];
    return [[TSCardSession alloc] initWithBag:self.bag
                                     snapshot:self.latest
                              currentSnapshot:^TSDeviceConnectionSnapshot * {
                                  return self.latest;
                              }];
}

- (void)refreshSession:(TSCardSession *)session {
    XCTestExpectation *finished = [self expectationWithDescription:@"Read current session"];
    [session reloadWithCompletion:^{
        [finished fulfill];
    }];
    [self waitForExpectations:@[ finished ] timeout:2];
}

- (void)testNewPlatformEnumeratesMappedTypesEvenWhenWalletIsEmpty {
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    [self refreshSession:session];
    XCTAssertEqual([session recordsForGroup:TSCardGroupWallet].count, 0u);
    XCTAssertEqual([session typesForGroup:TSCardGroupWallet].count, 11u);
    NSArray *business = [session typesForGroup:TSCardGroupBusiness];
    XCTAssertEqual(business.count, 15u);
    XCTAssertFalse([business containsObject:@(TSECardTypeNucleicAcid)]);
    XCTAssertFalse([business containsObject:@(TSECardTypeZaloBusiness)]);
    XCTAssertTrue([business containsObject:@(TSECardTypeLinkedIn)]);
#ifdef TS_ECARD_HAS_TITAN_QR_API
    XCTAssertEqualObjects(
        [session typesForGroup:TSCardGroupTitan],
        (@[ @(TSECardTypeTitanUPI), @(TSECardTypeTitanWiFi), @(TSECardTypeTitanMovie), @(TSECardTypeTitanCustom) ]));
#endif
}

#ifdef TS_ECARD_HAS_TITAN_QR_API
- (void)testEmptyBagOffersTypesForEachIndependentDeviceCapability {
    for (NSNumber *wallet in @[@NO, @YES]) {
        for (NSNumber *business in @[@NO, @YES]) {
            for (NSNumber *titan in @[@NO, @YES]) {
                self.bag.walletUnavailable = !wallet.boolValue;
                self.bag.businessUnavailable = !business.boolValue;
                self.bag.titanUnavailable = !titan.boolValue;
                TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
                [self refreshSession:session];
                NSArray *choices = [session typesForGroup:TSCardGroupAll];
                XCTAssertEqual(choices.count, wallet.unsignedIntegerValue * 11 + business.unsignedIntegerValue * 15 +
                               titan.unsignedIntegerValue * 4);
                XCTAssertEqual([choices containsObject:@(TSECardTypePayPal)], wallet.boolValue);
                XCTAssertEqual([choices containsObject:@(TSECardTypeEmail)], business.boolValue);
                XCTAssertEqual([choices containsObject:@(TSECardTypeTitanCustom)], titan.boolValue);
                XCTAssertEqual([session recordsForGroup:TSCardGroupAll].count, 0u);
                if (choices.count > 0) {
                    TSCardTypePickerVC *picker = [[TSCardTypePickerVC alloc] initWithSession:session];
                    [picker loadViewIfNeeded];
                    UISegmentedControl *tabs = (id)[self firstViewOfClass:UISegmentedControl.class inView:picker.view];
                    NSMutableArray *titles = [NSMutableArray array];
                    for (NSUInteger index = 0; index < tabs.numberOfSegments; index++) {
                        [titles addObject:[tabs titleForSegmentAtIndex:index]];
                    }
                    XCTAssertEqual([titles containsObject:NSLocalizedString(@"ecard.wallet", nil)], wallet.boolValue);
                    XCTAssertEqual([titles containsObject:NSLocalizedString(@"ecard.business", nil)], business.boolValue);
                    XCTAssertEqual([titles containsObject:@"Titan"], titan.boolValue);
                    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], (NSInteger)choices.count);
                }
            }
        }
    }
}
#endif

- (void)testFitOffersOnlyReturnedSlotsIncludingUncachedRecords {
    self.bag.contacts = @[
        [TSECardModel cardWithType:TSECardTypeZaloBusiness url:nil], [TSECardModel cardWithType:TSECardTypeNucleicAcid
                                                                                            url:nil]
    ];
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeFIT];
    [self refreshSession:session];
    XCTAssertEqualObjects([session typesForGroup:TSCardGroupBusiness],
                          (@[ @(TSECardTypeZaloBusiness), @(TSECardTypeNucleicAcid) ]));
    XCTAssertEqual([session typesForGroup:TSCardGroupWallet].count, 0u);
    XCTAssertEqualObjects([session typesForGroup:TSCardGroupAll],
                          (@[ @(TSECardTypeZaloBusiness), @(TSECardTypeNucleicAcid) ]));
    XCTAssertEqualObjects([session recordsForGroup:TSCardGroupBusiness], self.bag.contacts);
}

- (void)testPartialReadFailurePreservesWalletAndCanRetryContacts {
    TSECardModel *wallet = [TSECardModel cardWithType:TSECardTypeAlipay url:@"sample"];
    self.bag.wallet = @[ wallet ];
    self.bag.contactError = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut userInfo:nil];
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    [self refreshSession:session];
    XCTAssertEqualObjects([session recordsForGroup:TSCardGroupAll], @[ wallet ]);
    XCTAssertTrue([session failedToReadGroup:TSCardGroupBusiness]);
    XCTAssertEqual([session typesForGroup:TSCardGroupBusiness].count, 15u);
    TSECardModel *card = [TSECardModel cardWithType:TSECardTypeEmail url:@"demo:email"];
    XCTAssertEqual([self write:card session:session], TSCardWriteResultRejected);
    XCTAssertNil(self.bag.writtenCard);
    self.bag.contactError = nil;
    [self refreshSession:session];
    XCTAssertFalse([session failedToReadGroup:TSCardGroupBusiness]);
    XCTAssertEqual([session typesForGroup:TSCardGroupBusiness].count, 15u);
}

- (void)testPreviousConnectionReadCannotPopulateNewSession {
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    self.bag.holdRead = YES;
    XCTestExpectation *stale = [self expectationWithDescription:@"No old completion"];
    stale.inverted = YES;
    [session reloadWithCompletion:^{
        [stale fulfill];
    }];
    self.latest = [self snapshotForProvider:eTSSDKTypeTPB generation:2];
    self.bag.pendingRead(@[ [TSECardModel cardWithType:TSECardTypeWechatPay url:@"old"] ], nil);
    [self waitForExpectations:@[ stale ] timeout:.1];
    XCTAssertFalse(session.isCurrent);
    XCTAssertEqual([session recordsForGroup:TSCardGroupAll].count, 0u);
}

- (TSCardWriteResult)write:(TSECardModel *)card session:(TSCardSession *)session {
    XCTestExpectation *finished = [self expectationWithDescription:@"Write result"];
    __block TSCardWriteResult received = TSCardWriteResultRejected;
    [session saveCard:card
           completion:^(TSCardWriteResult result, NSError *error) {
               received = result;
               [finished fulfill];
           }];
    [self waitForExpectations:@[ finished ] timeout:2];
    return received;
}

#ifdef TS_ECARD_HAS_TITAN_QR_API
- (void)testCustomIdentityUsesExactReturnedNameIncludingAnonymous {
    TSECardModel *work = [TSECardModel cardWithType:TSECardTypeTitanCustom url:@"same"];
    TSECardModel *home = [TSECardModel cardWithType:TSECardTypeTitanCustom url:@"same"];
    TSECardModel *anonymous = [TSECardModel cardWithType:TSECardTypeTitanCustom url:nil];
    work.cardName = @"公司";
    home.cardName = @"个人";
    NSArray *records = @[ home, anonymous, work ];
    XCTAssertEqual([TSCardCatalog recordMatching:work inRecords:records], work);
    NSArray *namedOnly = @[ work, home ];
    XCTAssertNil([TSCardCatalog recordMatching:anonymous inRecords:namedOnly]);
    TSECardModel *empty = [TSECardModel cardWithType:TSECardTypeTitanCustom url:@"same"];
    empty.cardName = @"";
    XCTAssertEqual([TSCardCatalog recordMatching:empty inRecords:records], anonymous);
}

- (void)testConfirmedAcknowledgedRejectedAndUnconfirmedWrites {
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    TSECardModel *card = [TSECardModel cardWithType:TSECardTypeCustomPay url:@"demo"];
    XCTAssertEqual([self write:card session:session], TSCardWriteResultAcknowledged);
    card.cardName = @"公司";
    XCTAssertEqual([self write:card session:session], TSCardWriteResultVerified);
    NSError *timeout = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut userInfo:nil];
    self.bag.writeError = [NSError errorWithDomain:kTSErrorDomainECardBagName code:eTSErrorDataSetFailed userInfo:nil];
    XCTAssertEqual([self write:card session:session], TSCardWriteResultRejected);
    self.bag.writeError = [NSError errorWithDomain:kTSErrorDomainECardBagName
                                              code:eTSErrorDataSetFailed
                                          userInfo:@{NSUnderlyingErrorKey : timeout}];
    XCTAssertEqual([self write:card session:session], TSCardWriteResultUnconfirmed);
    XCTAssertEqualObjects(self.bag.writtenCard.cardName, @"公司");
}
#endif
- (UIView *)firstViewOfClass:(Class)kind inView:(UIView *)view {
    if ([view isKindOfClass:kind]) {
        return view;
    }
    for (UIView *child in view.subviews) {
        UIView *match = [self firstViewOfClass:kind inView:child];
        if (match) {
            return match;
        }
    }
    return nil;
}

#ifdef TS_ECARD_HAS_TITAN_QR_API
- (void)testEditorUsesUTF8LimitsAndPreservesPastedWhitespace {
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    TSCardEditorVC *editor = [[TSCardEditorVC alloc] initWithSession:session
                                                                type:TSECardTypeTitanCustom
                                                        existingCard:nil];
    [editor loadViewIfNeeded];
    UITextField *name = (id)[self firstViewOfClass:UITextField.class inView:editor.contentStack];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    XCTAssertNotNil(name);
    XCTAssertNotNil(content);
    content.text = [@"A" stringByPaddingToLength:511 withString:@"A" startingAtIndex:0];
    name.text = @"中中中中中中中中中中A";
    [name sendActionsForControlEvents:UIControlEventEditingChanged];
    XCTAssertTrue(editor.primaryButton.enabled);
    name.text = [name.text stringByAppendingString:@"B"];
    [name sendActionsForControlEvents:UIControlEventEditingChanged];
    XCTAssertFalse(editor.primaryButton.enabled);
    name.text = @"";
    content.text = [content.text stringByAppendingString:@"A"];
    [content.delegate textViewDidChange:content];
    XCTAssertFalse(editor.primaryButton.enabled);
    content.text = @" \n ";
    [content.delegate textViewDidChange:content];
    XCTAssertFalse(editor.primaryButton.enabled);
    content.text = @" 访客\n";
    [content.delegate textViewDidChange:content];
    [editor.primaryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqualObjects(self.bag.writtenCard.cardURL, @" 访客\n");
}
#endif

- (void)testDetailOffersRefillOrSelectableExactContent {
    TSECardModel *card = [TSECardModel cardWithType:TSECardTypeWechatPay url:nil];
    TSCardDetailVC *missing = [[TSCardDetailVC alloc] initWithCard:card writable:YES feedback:nil];
    [missing loadViewIfNeeded];
    XCTAssertNil([self firstViewOfClass:UITextView.class inView:missing.contentStack]);
    XCTAssertEqualObjects(missing.primaryButton.currentTitle, NSLocalizedString(@"ecard.refill", nil));
    card.cardURL = @"示例🌿\n ";
    TSCardDetailVC *detail = [[TSCardDetailVC alloc] initWithCard:card writable:YES feedback:nil];
    [detail loadViewIfNeeded];
    UITextView *raw = (id)[self firstViewOfClass:UITextView.class inView:detail.contentStack];
    XCTAssertTrue(raw.selectable);
    XCTAssertFalse(raw.editable);
    XCTAssertEqualObjects(raw.text, card.cardURL);
}

#ifdef TS_ECARD_HAS_TITAN_QR_API
- (void)testEditorRequestsConfirmationForDuplicateAndKeepsDraftAfterUnconfirmedWrite {
    TSECardModel *existing = [TSECardModel cardWithType:TSECardTypeCustomPay url:@"old"];
    existing.cardName = @"团队";
    self.bag.wallet = @[ existing ];
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    [self refreshSession:session];
    TSFixtureEditorVC *editor = [[TSFixtureEditorVC alloc] initWithSession:session
                                                                      type:TSECardTypeCustomPay
                                                              existingCard:nil];
    [editor loadViewIfNeeded];
    UITextField *name = (id)[self firstViewOfClass:UITextField.class inView:editor.contentStack];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    name.text = existing.cardName;
    content.text = @"new draft";
    [content.delegate textViewDidChange:content];
    [editor.primaryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    XCTAssertEqualObjects(editor.feedbackAlert.title, NSLocalizedString(@"ecard.overwrite", nil));
    XCTAssertNil(self.bag.writtenCard);
    name.text = @"另一张";
    [name sendActionsForControlEvents:UIControlEventEditingChanged];
    NSError *timeout = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorTimedOut userInfo:nil];
    self.bag.writeError = [NSError errorWithDomain:kTSErrorDomainECardBagName
                                              code:eTSErrorDataSetFailed
                                          userInfo:@{NSUnderlyingErrorKey : timeout}];
    [editor.primaryButton sendActionsForControlEvents:UIControlEventTouchUpInside];
    NSPredicate *uncertain =
        [NSPredicate predicateWithFormat:@"feedbackAlert.title == %@", NSLocalizedString(@"ecard.uncertain", nil)];
    XCTestExpectation *finished = [self expectationForPredicate:uncertain evaluatedWithObject:editor handler:nil];
    [self waitForExpectations:@[ finished ] timeout:2];
    XCTAssertEqualObjects(content.text, @"new draft");
    XCTAssertEqualObjects(name.text, @"另一张");
    XCTAssertTrue(editor.primaryButton.enabled);
    XCTAssertEqualObjects(
        [editor.feedbackAlert.actions valueForKey:@"title"],
        (@[ NSLocalizedString(@"ecard.keepEditing", nil), NSLocalizedString(@"ecard.inspect", nil) ]));
}
#endif

- (WKWebView *)loadedWebViewForPreview:(TSCardPreviewVC *)preview {
    [preview loadViewIfNeeded];
    WKWebView *web = (id)[self firstViewOfClass:WKWebView.class inView:preview.view];
    NSPredicate *ready = [NSPredicate predicateWithFormat:@"title == %@", @"电子卡包 · TopStep iPhone Demo"];
    XCTestExpectation *loaded = [self expectationForPredicate:ready evaluatedWithObject:web handler:nil];
    [self waitForExpectations:@[ loaded ] timeout:30];
    return web;
}

// 等待实际设备读取结束产生的 DOM 更新，避免依赖模拟延迟的具体时长。
- (void)waitForPreviewRead:(WKWebView *)web {
    NSString *script =
        @"const screen = document.querySelector('#screen');"
         "const finished = () => !!screen.querySelector('[data-act=refresh]:enabled');"
         "if (!finished()) await new Promise(resolve => {"
         "  const observer = new MutationObserver(() => {"
         "    if (finished()) { observer.disconnect(); resolve(); }"
         "  });"
         "  observer.observe(screen, {childList:true, subtree:true});"
         "});";
    XCTestExpectation *finished = [self expectationWithDescription:@"Preview device replied"];
    [web callAsyncJavaScript:script arguments:@{} inFrame:nil inContentWorld:WKContentWorld.pageWorld
           completionHandler:^(id result, NSError *error) {
        XCTAssertNil(error);
        [finished fulfill];
    }];
    [self waitForExpectations:@[finished] timeout:10];
}

// 读取用户实际看到的数量、列表行和添加按钮。
- (NSArray *)previewListState:(WKWebView *)web afterAction:(NSString *)action {
    NSString *state = @"[document.querySelector('#screen .count b').textContent,"
                       " document.querySelectorAll('#screen [data-act=detail]').length,"
                       " document.querySelector('[data-act=add]').disabled]";
    XCTestExpectation *rendered = [self expectationWithDescription:@"Rendered card list"];
    __block NSArray *result;
    [web evaluateJavaScript:[action stringByAppendingString:state] completionHandler:^(id value, NSError *error) {
        XCTAssertNil(error);
        result = value;
        [rendered fulfill];
    }];
    [self waitForExpectations:@[rendered] timeout:10];
    return result;
}

- (void)testPreviewReadsAnEmptyBagAndLoadsExamplesOnlyOnSelection {
    TSCardPreviewVC *preview = [TSCardPreviewVC new];
    WKWebView *web = [self loadedWebViewForPreview:preview];
    NSArray *empty = @[ @"0", @0, @NO ];
    NSArray *loading = @[ @"—", @0, @YES ];
    [self waitForPreviewRead:web];
    XCTAssertEqualObjects([self previewListState:web afterAction:@""], empty);
    NSString *select = @"{ const select = document.querySelector('#controls [data-control=profile]');"
                        "select.value = '%@'; select.dispatchEvent(new Event('change',{bubbles:true})); }";
    NSString *showSamples = [NSString stringWithFormat:select, @"sample"];
    XCTAssertEqualObjects([self previewListState:web afterAction:showSamples], loading);
    [self waitForPreviewRead:web];
    // 六条设备记录里有一条邮箱名片无法恢复二维码原文。
    XCTAssertEqualObjects([self previewListState:web afterAction:@""], (@[ @"5", @5, @NO ]));
    NSString *chooseContacts = @"document.querySelector('[data-act=tab][data-id=business]').click();";
    XCTAssertEqualObjects([self previewListState:web afterAction:chooseContacts], (@[ @"5", @1, @NO ]));
    NSString *showDefault = [NSString stringWithFormat:select, @"daily"];
    XCTAssertEqualObjects([self previewListState:web afterAction:showDefault], loading);
    [self waitForPreviewRead:web];
    XCTAssertEqualObjects([self previewListState:web afterAction:@""], empty);
}

- (void)testPreviewDeviceMenuKeepsUnavailableEntryAndOpensSupportedBag {
    TSCardPreviewVC *preview = [TSCardPreviewVC new];
    WKWebView *web = [self loadedWebViewForPreview:preview];
    // 通过预览设置和设备页按钮操作；返回实际可见性、按钮状态和点击后的页面标题。
    NSString *script =
        @"['offline','none','fit','empty'].map(profile => {"
         "  const select = document.querySelector('#controls [data-control=profile]');"
         "  select.value = profile;"
         "  select.dispatchEvent(new Event('change', {bubbles:true}));"
         "  const back = document.querySelector('#back');"
         "  if (!back.hidden) back.click();"
         "  const row = document.querySelector('#screen .device-screen button[data-act=home]');"
         "  if (!row) return [profile, 'missing'];"
         "  const visible = row.getBoundingClientRect().height > 0;"
         "  const disabled = row.disabled;"
         "  row.click();"
         "  return [profile, visible, disabled, document.querySelector('#screen h1').textContent];"
         "})";
    NSArray *expected = @[ @[ @"offline", @YES, @YES, @"设备" ], @[ @"none", @YES, @YES, @"设备" ],
                           @[ @"fit", @YES, @NO, @"电子卡包" ], @[ @"empty", @YES, @NO, @"电子卡包" ] ];
    XCTestExpectation *checked = [self expectationWithDescription:@"Device menu click results"];
    [web evaluateJavaScript:script completionHandler:^(id result, NSError *error) {
        XCTAssertNil(error);
        XCTAssertEqualObjects(result, expected);
        [checked fulfill];
    }];
    [self waitForExpectations:@[ checked ] timeout:10];
}

- (void)testOfflineAddOpensAllCandidatesFromTitanAndFiltersContacts {
    TSCardPreviewVC *preview = [TSCardPreviewVC new];
    WKWebView *web = [self loadedWebViewForPreview:preview];
    [self waitForPreviewRead:web];
    XCTestExpectation *choices = [self expectationWithDescription:@"Offline type picker"];
    NSString *script = @"document.querySelector('[data-act=tab][data-id=titan]').click();"
                       @"document.querySelector('[data-act=add]').click();"
                       @"const choices = () => Array.from(document.querySelectorAll('[data-act=choose]'), row => row.dataset.id);"
                       @"const all = choices();"
                       @"document.querySelector('[data-act=choose-group][data-id=business]').click();"
                       @"[all.length, all.includes('paypal'), all.includes('email'), all.includes('movie'), choices().length]";
    [web evaluateJavaScript:script
          completionHandler:^(id value, NSError *error) {
              XCTAssertNil(error);
              XCTAssertEqualObjects(value, (@[ @30, @YES, @YES, @YES, @15 ]));
              [choices fulfill];
          }];
    [self waitForExpectations:@[ choices ] timeout:10];
}

// 使用详情页实际生成的码拼成相册图片，覆盖单码、空白和多码截图。
- (NSData *)photoWithMessages:(NSArray<NSString *> *)messages {
    TSCardDetailVC *detail = [TSCardDetailVC new];
    NSMutableArray<UIImage *> *codes = [NSMutableArray array];
    CGFloat width = 32, height = 220;
    for (NSString *message in messages) {
        UIImage *image = [detail imageForContent:message];
        [codes addObject:image];
        width += image.size.width + 32;
        height = MAX(height, image.size.height + 64);
    }
    CGSize size = CGSizeMake(MAX(width, 220), height);
    UIGraphicsImageRendererFormat *format = [UIGraphicsImageRendererFormat defaultFormat];
    format.scale = 1;
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:size format:format];
    return [renderer PNGDataWithActions:^(UIGraphicsImageRendererContext *context) {
        [UIColor.whiteColor setFill];
        [context fillRect:(CGRect){CGPointZero,size}];
        CGFloat left = 32;
        for (UIImage *image in codes) {
            [image drawAtPoint:CGPointMake(left, 32)];
            left += image.size.width + 32;
        }
    }];
}

// 按相册的临时文件协议传入真实像素，等待编辑器结束识别。
- (void)importImageData:(NSData *)data intoEditor:(TSCardEditorVC *)editor {
    NSURL *url = [[NSURL fileURLWithPath:NSTemporaryDirectory()]
                  URLByAppendingPathComponent:[NSUUID.UUID.UUIDString stringByAppendingPathExtension:@"png"]];
    XCTAssertTrue([data writeToURL:url atomically:YES]);
    NSItemProvider *provider = [NSItemProvider new];
    [provider registerFileRepresentationForTypeIdentifier:@"public.png" fileOptions:0 visibility:NSItemProviderRepresentationVisibilityAll
        loadHandler:^NSProgress *(void (^deliver)(NSURL *, BOOL, NSError *)) {
            deliver(url, NO, nil);
            return nil;
        }];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    [editor importPhoto:provider];
    XCTAssertFalse(content.editable);
    XCTAssertFalse(editor.primaryButton.enabled);
    NSPredicate *editable = [NSPredicate predicateWithFormat:@"editable == YES"];
    XCTestExpectation *finished = [self expectationForPredicate:editable evaluatedWithObject:content handler:nil];
    [self waitForExpectations:@[finished] timeout:15];
    [[NSFileManager defaultManager] removeItemAtURL:url error:nil];
}

- (void)testEditorPhotoButtonOpensSingleImagePickerAndCancelPreservesDraft {
    TSFixtureEditorVC *editor = [[TSFixtureEditorVC alloc] initWithSession:[self sessionForProvider:eTSSDKTypeTPB]
                                                                     type:TSECardTypeEmail existingCard:nil];
    [editor loadViewIfNeeded];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    content.text = @"草稿";
    [content.delegate textViewDidChange:content];
    UIButton *button = (id)[self firstViewOfClass:UIButton.class inView:editor.contentStack];
    XCTAssertEqualObjects(button.currentTitle, NSLocalizedString(@"ecard.pickPhoto", nil));
    [button sendActionsForControlEvents:UIControlEventTouchUpInside];
    PHPickerViewController *picker = editor.photoPicker;
    XCTAssertNotNil(picker);
    XCTAssertEqual(picker.configuration.selectionLimit, 1);
    XCTAssertEqualObjects(picker.configuration.filter, PHPickerFilter.imagesFilter);
    [picker.delegate picker:picker didFinishPicking:@[]];
    XCTAssertEqualObjects(content.text, @"草稿");
    XCTAssertTrue(editor.primaryButton.enabled);
    XCTAssertNil(self.bag.writtenCard);
}

- (void)testPhotoImportFillsEditableContentAndValidatesBeforeDeviceWrite {
    TSCardEditorVC *editor = [[TSCardEditorVC alloc] initWithSession:[self sessionForProvider:eTSSDKTypeTPB]
                                                               type:TSECardTypeEmail existingCard:nil];
    [editor loadViewIfNeeded];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    NSString *value = @"https://example.org/pay?ref=card%202&currency=EUR";
    [self importImageData:[self photoWithMessages:@[value]] intoEditor:editor];
    XCTAssertEqualObjects(content.text, value);
    XCTAssertTrue(editor.primaryButton.enabled);
    NSString *longText = [@"访客" stringByPaddingToLength:180 withString:@"码" startingAtIndex:0];
    [self importImageData:[self photoWithMessages:@[longText]] intoEditor:editor];
    XCTAssertEqualObjects(content.text, longText);
    XCTAssertFalse(editor.primaryButton.enabled);
    XCTAssertNil(self.bag.writtenCard);
}

- (void)testPhotosWithoutOneReadableCodePreserveExistingCard {
    NSString *original = @"WIFI:T:WPA;S:Office;P:example;;";
    TSECardModel *card = [TSECardModel cardWithType:TSECardTypeEmail url:original];
    TSCardEditorVC *editor = [[TSCardEditorVC alloc] initWithSession:[self sessionForProvider:eTSSDKTypeTPB]
                                                               type:card.cardType existingCard:card];
    [editor loadViewIfNeeded];
    UITextView *content = (id)[self firstViewOfClass:UITextView.class inView:editor.contentStack];
    NSArray *inputs = @[[self photoWithMessages:@[]], [self photoWithMessages:@[@"left", @"right"]],
                        [@"broken image" dataUsingEncoding:NSUTF8StringEncoding]];
    NSArray *keys = @[@"ecard.noQR", @"ecard.multipleQR", @"ecard.unreadablePhoto"];
    [inputs enumerateObjectsUsingBlock:^(NSData *data, NSUInteger index, BOOL *stop) {
        [self importImageData:data intoEditor:editor];
        XCTAssertEqualObjects(content.text, original);
        NSPredicate *status = [NSPredicate predicateWithBlock:^BOOL(UIView *view, NSDictionary *bindings) {
            return [view isKindOfClass:UILabel.class] && !view.hidden &&
                   [((UILabel *)view).text isEqualToString:NSLocalizedString(keys[index], nil)];
        }];
        XCTAssertEqual([editor.contentStack.arrangedSubviews filteredArrayUsingPredicate:status].count, 1u);
    }];
    XCTAssertNil(self.bag.writtenCard);
}

- (void)testOfflinePreviewImportsPhotoAndPreservesDraftWhenPictureIsAmbiguous {
    TSCardPreviewVC *preview = [TSCardPreviewVC new];
    WKWebView *web = [self loadedWebViewForPreview:preview];
    [self waitForPreviewRead:web];
    NSString *value = @"WIFI:T:WPA;S:访客;P:demo;;";
    NSArray *images = @[[[self photoWithMessages:@[value]] base64EncodedStringWithOptions:0],
                        [[self photoWithMessages:@[@"left", @"right"]] base64EncodedStringWithOptions:0],
                        [[self photoWithMessages:@[]] base64EncodedStringWithOptions:0]];
    NSString *script =
        @"document.querySelector('[data-act=add]').click(); document.querySelector('[data-act=choose]').click();"
         "const input=document.querySelector('#card-photo'), status=document.querySelector('#photo-status');"
         "const results=[]; for(const encoded of images){"
         " const file=new File([Uint8Array.from(atob(encoded),c=>c.charCodeAt(0))], 'card.png',{type:'image/png'});"
         " const transfer=new DataTransfer(); transfer.items.add(file); input.files=transfer.files;"
         " input.dispatchEvent(new Event('change',{bubbles:true}));"
         " await new Promise(done=>{ const observer=new MutationObserver(()=>{"
         "   if(!document.querySelector('#pick-photo').disabled){observer.disconnect();done();}"
         " }); observer.observe(status,{childList:true}); });"
         " results.push([document.querySelector('#card-content').value,status.textContent,document.querySelector('#save').disabled]);"
         "} return results;";
    XCTestExpectation *finished = [self expectationWithDescription:@"Offline photo import"];
    [web callAsyncJavaScript:script arguments:@{@"images":images} inFrame:nil inContentWorld:WKContentWorld.pageWorld
           completionHandler:^(id result, NSError *error) {
        XCTAssertNil(error);
        XCTAssertEqualObjects(result, (@[@[value, @"已填入二维码内容，可编辑后保存。", @NO],
                                         @[value, @"图片中有多个二维码，请裁剪至只保留需要的一个。", @NO],
                                         @[value, @"未识别到二维码，请选择更清晰的图片。", @NO]]));
        [finished fulfill];
    }];
    [self waitForExpectations:@[finished] timeout:20];
}

- (void)testRenderedQRCodeDecodesToThePastedText {
    NSString *value = @"München · 访客🌿";
    TSCardDetailVC *detail = [[TSCardDetailVC alloc] initWithCard:[TSECardModel cardWithType:TSECardTypeEmail url:value]
                                                         writable:YES
                                                         feedback:nil];
    [detail loadViewIfNeeded];
    NSPredicate *isQR =
        [NSPredicate predicateWithFormat:@"accessibilityLabel == %@", NSLocalizedString(@"ecard.qr", nil)];
    UIStackView *panel = detail.contentStack.arrangedSubviews.firstObject;
    UIImageView *preview = [panel.arrangedSubviews filteredArrayUsingPredicate:isQR].firstObject;
    XCTAssertTrue(preview.image.CGImage != NULL);
    if (!preview.image.CGImage) {
        return;
    }
    CIDetector *detector = [CIDetector detectorOfType:CIDetectorTypeQRCode context:nil options:nil];
    CIImage *image = [CIImage imageWithCGImage:preview.image.CGImage];
    CIQRCodeFeature *feature = (id)[detector featuresInImage:image].firstObject;
    XCTAssertEqualObjects(feature.messageString, value);
}

- (void)testNativeHomeWaitsForDeviceAndShowsNoRowsAfterEmptyRead {
    self.bag.holdRead = YES;
    TSFixtureWalletVC *home = [TSFixtureWalletVC new];
    home.fixture = [self sessionForProvider:eTSSDKTypeTPB];
    XCTestExpectation *ready = [self expectationWithDescription:@"Native empty response rendered"];
    home.onReady = ^{ [ready fulfill]; };
    [home loadViewIfNeeded];
    XCTAssertNotNil(self.bag.pendingRead);
    XCTAssertFalse(home.primaryButton.enabled);
    XCTAssertNil([self firstViewOfClass:TSCardRowControl.class inView:home.contentStack]);
    NSPredicate *emptyLabel = [NSPredicate predicateWithBlock:^BOOL(UIView *view, NSDictionary *bindings) {
        return [view isKindOfClass:UILabel.class] && [((UILabel *)view).text isEqualToString:NSLocalizedString(@"ecard.empty", nil)];
    }];
    XCTAssertEqual([home.contentStack.arrangedSubviews filteredArrayUsingPredicate:emptyLabel].count, 0u);
    if (!self.bag.pendingRead) {
        return;
    }
    self.bag.pendingRead(@[], nil);
    [self waitForExpectations:@[ready] timeout:5];
    XCTAssertEqual([home.contentStack.arrangedSubviews filteredArrayUsingPredicate:emptyLabel].count, 1u);
    XCTAssertNil([self firstViewOfClass:TSCardRowControl.class inView:home.contentStack]);
    XCTAssertTrue(home.primaryButton.enabled);
}

- (void)testHomeCountsOnlyCardsWithReadableContent {
    NSMutableArray *wallet = [NSMutableArray array];
    NSMutableArray *contacts = [NSMutableArray array];
    for (NSNumber *type in [TSCardCatalog candidateTypesForGroup:TSCardGroupWallet]) {
        [wallet addObject:[TSECardModel cardWithType:type.integerValue url:nil]];
    }
    for (NSNumber *type in [TSCardCatalog candidateTypesForGroup:TSCardGroupBusiness]) {
        [contacts addObject:[TSECardModel cardWithType:type.integerValue url:@""]];
    }
    self.bag.wallet = wallet;
    self.bag.contacts = contacts;
    TSFixtureWalletVC *home = [[TSFixtureWalletVC alloc] initWithGroup:TSCardGroupBusiness];
    home.fixture = [self sessionForProvider:eTSSDKTypeTPB];
    XCTestExpectation *initial = [self expectationWithDescription:@"Empty slots received"];
    home.onReady = ^{ [initial fulfill]; };
    [home loadViewIfNeeded];
    [self waitForExpectations:@[initial] timeout:5];
    XCTAssertEqual([home.fixture recordsForGroup:TSCardGroupAll].count, 26u);
    TSCardOverviewView *overview = (id)[self firstViewOfClass:TSCardOverviewView.class inView:home.contentStack];
    XCTAssertTrue([overview.accessibilityLabel containsString:@" 0 "]);
    XCTAssertNil([self firstViewOfClass:TSCardRowControl.class inView:home.contentStack]);
    XCTAssertTrue(home.primaryButton.enabled);
    XCTAssertEqual([home.fixture typesForGroup:TSCardGroupBusiness].count, 15u);

    TSECardModel *payment = [TSECardModel cardWithType:TSECardTypeAlipay url:@"demo:wallet"];
    TSECardModel *contact = [TSECardModel cardWithType:TSECardTypeEmail url:@"demo:contact"];
    self.bag.wallet = @[payment];
    self.bag.contacts = @[contacts.firstObject, contact];
    XCTestExpectation *updated = [self expectationWithDescription:@"Readable content received"];
    home.onReady = ^{ [updated fulfill]; };
    [home refresh];
    [self waitForExpectations:@[updated] timeout:5];
    overview = (id)[self firstViewOfClass:TSCardOverviewView.class inView:home.contentStack];
    XCTAssertTrue([overview.accessibilityLabel containsString:@" 2 "]);
    TSCardRowControl *row = (id)[self firstViewOfClass:TSCardRowControl.class inView:home.contentStack];
    XCTAssertEqual(row.card, contact);
    UIStackView *list = (UIStackView *)row.superview;
    XCTAssertEqual(list.arrangedSubviews.count, 1u);
}

- (void)testNativeHomeAndPickerShowAllMappedChoices {
    TSCardSession *session = [self sessionForProvider:eTSSDKTypeTPB];
    self.bag.wallet = @[
        [TSECardModel cardWithType:TSECardTypeWechatPay url:@"demo:wallet"],
        [TSECardModel cardWithType:TSECardTypeAlipay url:@"demo:alipay"]
    ];
    self.bag.contacts = @[
        [TSECardModel cardWithType:TSECardTypeWechat url:@"demo:contact"], [TSECardModel cardWithType:TSECardTypeEmail
                                                                                                  url:nil]
    ];
    TSFixtureWalletVC *home = [TSFixtureWalletVC new];
    home.fixture = session;
    XCTestExpectation *ready = [self expectationWithDescription:@"Native list rendered the device response"];
    home.onReady = ^{
        [ready fulfill];
    };
    UIViewController *devicePage = [UIViewController new];
    devicePage.title = @"设备";
    UINavigationController *nav = [[UINavigationController alloc] initWithRootViewController:devicePage];
    [nav pushViewController:home animated:NO];
    UIWindow *window = nil;
    if (@available(iOS 13.0, *)) {
        for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
            if ([scene isKindOfClass:UIWindowScene.class]) {
                window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
                break;
            }
        }
    }
    if (!window) {
        window = [[UIWindow alloc] initWithFrame:CGRectMake(0, 0, 390, 844)];
    }
    window.rootViewController = nav;
    [window makeKeyAndVisible];
    [home loadViewIfNeeded];
    [self waitForExpectations:@[ ready ] timeout:10];
    XCTAssertTrue(home.primaryButton.enabled);
    [window layoutIfNeeded];
    [self attachRenderingOfView:nav.view name:@"Native wallet"];
    [home chooseType];
    TSCardTypePickerVC *picker = (id)home.presentedViewController;
    XCTAssertTrue([picker isKindOfClass:TSCardTypePickerVC.class]);
    id<UIViewControllerTransitionCoordinator> transition = picker.transitionCoordinator;
    if (transition) {
        XCTestExpectation *shown = [self expectationWithDescription:@"Native sheet presentation completed"];
        BOOL observing =
            [transition animateAlongsideTransition:nil
                                        completion:^(id<UIViewControllerTransitionCoordinatorContext> context) {
                                            [shown fulfill];
                                        }];
        if (!observing) {
            [shown fulfill];
        }
        [self waitForExpectations:@[ shown ] timeout:10];
    }
    XCTAssertNotNil(picker.view.window);
#ifdef TS_ECARD_HAS_TITAN_QR_API
    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], 30);
#else
    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], 26);
#endif
    UISegmentedControl *tabs = (id)[self firstViewOfClass:UISegmentedControl.class inView:picker.view];
    XCTAssertEqualObjects([tabs titleForSegmentAtIndex:tabs.selectedSegmentIndex], NSLocalizedString(@"ecard.all", nil));
    tabs.selectedSegmentIndex = 1;
    [tabs sendActionsForControlEvents:UIControlEventValueChanged];
    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], 11);
    tabs.selectedSegmentIndex = 2;
    [tabs sendActionsForControlEvents:UIControlEventValueChanged];
    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], 15);
    [picker.view layoutIfNeeded];
    [self attachRenderingOfView:window name:@"Native contact type picker"];
#ifdef TS_ECARD_HAS_TITAN_QR_API
    tabs.selectedSegmentIndex = 3;
    [tabs sendActionsForControlEvents:UIControlEventValueChanged];
    XCTAssertEqual([picker.sourceTableview numberOfRowsInSection:0], 4);
#endif
    [home dismissViewControllerAnimated:NO completion:nil];
    window.hidden = YES;
}

// 附件来自实际页面渲染，可在测试结果中核对列表、固定标题和类型数量。
- (void)attachRenderingOfView:(UIView *)view name:(NSString *)name {
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithBounds:view.bounds];
    UIImage *image = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [view drawViewHierarchyInRect:view.bounds afterScreenUpdates:YES];
    }];
    XCTAttachment *attachment = [XCTAttachment attachmentWithImage:image];
    attachment.name = name;
    attachment.lifetime = XCTAttachmentLifetimeKeepAlways;
    [self addAttachment:attachment];
}
@end
