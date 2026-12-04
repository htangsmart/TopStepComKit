@import UIKit;
@import TopStepBudsKit;

@interface TSBudsBinaryDemo : UIViewController <TSAIBridgeDelegate>
@property (nonatomic, strong) TSBudsComKit *buds;
@property (nonatomic, strong) id<TSBleConnectInterface> connector;
@property (nonatomic, strong) id<TSAIBridgeInterface> activeBridge;
@property (nonatomic, strong) UILabel *statusLabel;
@property (nonatomic, strong) UITextField *addressField;
@property (nonatomic, strong) UITextField *userField;
@property (nonatomic, strong) UIButton *connectButton;
@property (nonatomic, assign) NSUInteger connectionAttempt;
@end

@implementation TSBudsBinaryDemo

#pragma mark - 生命周期

// 先显示真实的未连接状态，由用户发起蓝牙连接。
- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"Buds Device AI";
    self.view.backgroundColor = UIColor.systemBackgroundColor;
    self.buds = [TSBudsComKit new];
    self.statusLabel = [UILabel new];
    self.statusLabel.numberOfLines = 0;
    self.statusLabel.text = self.buds.aiBridge ? @"Bridge ready" : @"Disconnected · aiBridge = nil";
    self.addressField = [UITextField new];
    self.addressField.placeholder = @"耳机蓝牙 MAC 地址";
    self.addressField.borderStyle = UITextBorderStyleRoundedRect;
    self.addressField.autocorrectionType = UITextAutocorrectionTypeNo;
    self.addressField.autocapitalizationType = UITextAutocapitalizationTypeAllCharacters;
    self.userField = [UITextField new];
    self.userField.placeholder = @"连接设备使用的用户 ID";
    self.userField.borderStyle = UITextBorderStyleRoundedRect;
    self.userField.autocorrectionType = UITextAutocorrectionTypeNo;
    self.userField.autocapitalizationType = UITextAutocapitalizationTypeNone;
    self.connectButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [self.connectButton setTitle:@"连接耳机" forState:UIControlStateNormal];
    [self.connectButton addTarget:self action:@selector(handleConnect) forControlEvents:UIControlEventTouchUpInside];
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[self.statusLabel, self.addressField, self.userField, self.connectButton]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 16;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    UILayoutGuide *guide = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.topAnchor constraintEqualToAnchor:guide.topAnchor constant:24],
        [stack.leadingAnchor constraintEqualToAnchor:guide.leadingAnchor constant:20],
        [stack.trailingAnchor constraintEqualToAnchor:guide.trailingAnchor constant:-20]
    ]];
}

#pragma mark - 私有方法

// 初始化单平台 SDK，再使用公开连接接口连接指定设备。
- (void)handleConnect {
    if (self.activeBridge) {
        id<TSAIBridgeInterface> originalBridge = self.activeBridge;
        self.connectButton.enabled = NO;
        [self.connector disconnectCompletion:^(BOOL success, NSError *error) {
            if (self.activeBridge != originalBridge) { return; }
            if (success) { [self connectionFailed:nil]; }
            else {
                self.statusLabel.text = error.localizedDescription;
                self.connectButton.enabled = YES;
            }
        }];
        return;
    }
    NSString *address = [self.addressField.text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    NSString *user = [self.userField.text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if (!address.length || !user.length) {
        self.statusLabel.text = @"请输入耳机蓝牙 MAC 地址和用户 ID。";
        return;
    }
    [self.view endEditing:YES];
    self.connectButton.enabled = NO;
    self.statusLabel.text = @"正在连接耳机…";
    NSUInteger attempt = ++self.connectionAttempt;
    TSKitConfigOptions *options = [TSKitConfigOptions defaultOption];
    options.sdkType = eTSSDKTypeBuds;
    [self.buds initSDKWithConfigOptions:options completion:^(BOOL success, NSError *error) {
        if (attempt != self.connectionAttempt) { return; }
        if (!success) { [self connectionFailed:error]; return; }
        self.connector = (id)[self.buds instanceWithProtocol:@protocol(TSBleConnectInterface)];
        if (!self.connector) { [self connectionFailed:nil]; return; }
        __weak typeof(self) weakSelf = self;
        [self.connector registerConnectionStateDidChanged:^(TSBleConnectionState state, NSError *stateError) {
            if (attempt != weakSelf.connectionAttempt) { return; }
            if (state == eTSBleStateConnected) {
                [weakSelf claimConnectedBridge];
            } else if (state == eTSBleStateDisconnected && weakSelf.activeBridge && !weakSelf.connector.isConnected) {
                [weakSelf connectionFailed:stateError];
            }
        }];
        TSPeripheralConnectParam *parameters = [TSPeripheralConnectParam paramWithUserId:user];
        [self.connector connectWithMacAddress:address param:parameters completion:^(BOOL connected, NSError *connectionError) {
            if (attempt != self.connectionAttempt) { return; }
            if (!connected) { [self connectionFailed:connectionError]; return; }
            [self claimConnectedBridge];
        }];
    }];
}

// 关闭当前桥的接收方，并恢复可重试的连接入口。
- (void)connectionFailed:(NSError *)error {
    id<TSAIBridgeInterface> bridge = self.activeBridge;
    self.activeBridge = nil;
    if (bridge.delegate == self) { [bridge releaseDelegate:self completion:^(NSError *releaseError) {}]; }
    self.statusLabel.text = error.localizedDescription ?: @"未取得就绪设备桥，可重新连接。";
    [self.connectButton setTitle:@"连接耳机" forState:UIControlStateNormal];
    self.connectButton.enabled = YES;
}

// 同一连接上的桥只认领一次。需要设备握手的型号按能力返回结果执行。
- (void)claimConnectedBridge {
    id<TSAIBridgeInterface> bridge = self.buds.aiBridge;
    if (!bridge) { [self connectionFailed:nil]; return; }
    if (bridge == self.activeBridge) { return; }
    self.activeBridge = bridge;
    [bridge claimDelegate:self completion:^(NSError *claimError) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.activeBridge != bridge) { return; }
            if (claimError) { [self connectionFailed:claimError]; return; }
            [self.connectButton setTitle:@"断开" forState:UIControlStateNormal];
            self.connectButton.enabled = YES;
            if ([bridge supportForOperation:TSDeviceAIOperationServiceReady coordination:nil] == TSDeviceAISupportSupported) {
                [bridge reportServiceReadyWithCompletion:^(NSError *readyError) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        if (self.activeBridge != bridge) { return; }
                        if (readyError) { [self connectionFailed:readyError]; return; }
                        self.statusLabel.text = @"耳机握手成功，请在设备上发起对话。";
                    });
                }];
            } else {
                self.statusLabel.text = @"已取得设备桥，请在耳机上发起对话。";
            }
        });
    }];
}

// 桥的回调来自串行队列，只更新仍属于当前连接的界面。
- (void)showStatus:(NSString *)status forBridge:(id<TSAIBridgeInterface>)bridge {
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self.activeBridge == bridge) { self.statusLabel.text = status; }
    });
}

#pragma mark - TSAIBridgeDelegate

// 演示只验证请求往返，接受后用原桥和原会话 ID 主动结束。
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge didReceiveStartRequestWithCoordination:(TSAIDeviceCoordination *)coordination
       sessionID:(NSString *)sessionID {
    [bridge acceptStartRequestForSessionID:sessionID completion:^(NSError *error) {
        if (error) { [self showStatus:error.localizedDescription forBridge:bridge]; return; }
        [bridge endSessionWithID:sessionID reason:TSDeviceAIEndReasonCompleted completion:^(NSError *endError) {
            if (endError) { [self showStatus:endError.localizedDescription forBridge:bridge]; }
        }];
    }];
}

// 客户可在此消费本次交互的 PCM。本示例不录音。
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge didReceiveInputPCMData:(NSData *)pcmData sessionID:(NSString *)sessionID {}

// 接入语音服务时，可在此结束本轮音频输入。
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge didFinishAudioInputTurnForSessionID:(NSString *)sessionID {}

// 只在当前连接展示结束回调。
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge didEndSessionWithID:(NSString *)sessionID
          reason:(TSDeviceAIEndReason)reason error:(NSError *)error {
    NSString *status = error.localizedDescription ?: [NSString stringWithFormat:@"已收到设备交互结束回调（%ld）", (long)reason];
    [self showStatus:status forBridge:bridge];
}

@end

@interface TSBudsBinaryScene : UIResponder <UIWindowSceneDelegate>
@property (nonatomic, strong) UIWindow *window;
@end

@implementation TSBudsBinaryScene
// 在当前窗口中展示耳机桥示例。
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [[UINavigationController alloc] initWithRootViewController:[TSBudsBinaryDemo new]];
    [self.window makeKeyAndVisible];
}
@end

@interface TSBudsBinaryApp : UIResponder <UIApplicationDelegate>
@end
@implementation TSBudsBinaryApp
- (UISceneConfiguration *)application:(UIApplication *)app configurationForConnectingSceneSession:(UISceneSession *)session
                              options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *configuration = [[UISceneConfiguration alloc] initWithName:@"Buds" sessionRole:session.role];
    configuration.delegateClass = TSBudsBinaryScene.class;
    return configuration;
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(TSBudsBinaryApp.class)); }
}
