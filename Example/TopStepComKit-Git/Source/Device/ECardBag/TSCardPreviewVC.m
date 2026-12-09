#import "TSCardPreviewVC.h"
#import <WebKit/WebKit.h>

@interface TSCardPreviewVC () <WKUIDelegate, WKNavigationDelegate>
@property (nonatomic, strong) WKWebView *preview;
@property (nonatomic, strong) NSURL *pageURL;
@end

@implementation TSCardPreviewVC

#pragma mark - 生命周期

- (void)setupViews {
    self.title = NSLocalizedString(@"ecard.preview", nil);
    self.navigationItem.rightBarButtonItem =
        [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone
                                                      target:self
                                                      action:@selector(closePreview)];
    WKWebViewConfiguration *configuration = [WKWebViewConfiguration new];
    configuration.websiteDataStore = WKWebsiteDataStore.nonPersistentDataStore;
    self.preview = [[WKWebView alloc] initWithFrame:CGRectZero configuration:configuration];
    self.preview.UIDelegate = self;
    self.preview.navigationDelegate = self;
    self.preview.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:self.preview];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [self.preview.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [self.preview.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [self.preview.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [self.preview.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor]
    ]];
    self.pageURL = [NSBundle.mainBundle URLForResource:@"TSCardScenarioPreview" withExtension:@"html"];
    if (self.pageURL) {
        [self.preview loadFileURL:self.pageURL allowingReadAccessToURL:self.pageURL];
    } else {
        TSLog(@"[ECardBag] bundled scenario preview missing");
    }
}

- (void)layoutViews { /* 使用安全区约束。 */
}

#pragma mark - 私有方法

- (void)closePreview {
    [self dismissViewControllerAnimated:YES completion:nil];
}

#pragma mark - WKNavigationDelegate / WKUIDelegate

// 仅允许当前离线文档，不注册访问蓝牙或真实设备的 JS 桥接。
- (void)webView:(WKWebView *)webView
    decidePolicyForNavigationAction:(WKNavigationAction *)action
                    decisionHandler:(void (^)(WKNavigationActionPolicy))decisionHandler {
    decisionHandler([action.request.URL isEqual:self.pageURL] ? WKNavigationActionPolicyAllow
                                                              : WKNavigationActionPolicyCancel);
}

- (void)webView:(WKWebView *)webView
    runJavaScriptConfirmPanelWithMessage:(NSString *)message
                        initiatedByFrame:(WKFrameInfo *)frame
                       completionHandler:(void (^)(BOOL))completionHandler {
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:self.title
                                                                   message:message
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"general.cancel", nil)
                                              style:UIAlertActionStyleCancel
                                            handler:^(UIAlertAction *action) {
                                                completionHandler(NO);
                                            }]];
    [alert addAction:[UIAlertAction actionWithTitle:NSLocalizedString(@"general.confirm", nil)
                                              style:UIAlertActionStyleDefault
                                            handler:^(UIAlertAction *action) {
                                                completionHandler(YES);
                                            }]];
    [self presentViewController:alert animated:YES completion:nil];
}
@end
