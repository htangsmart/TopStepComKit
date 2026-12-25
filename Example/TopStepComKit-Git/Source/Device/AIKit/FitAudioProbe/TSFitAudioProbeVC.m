//
//  TSFitAudioProbeVC.m
//  TopStepComKit-Git
//

#import "TSFitAudioProbeVC.h"

#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#import "TSDeviceCoordinator.h"
#import "TSFitAudioProbe.h"
#import "TSFitAudioSample.h"

@interface TSFitAudioProbeVC () <UIDocumentPickerDelegate>
// 活动会话和独立播放样本互相隔离。
@property (nonatomic, strong) TSFitAudioProbe *probe;
@property (nonatomic, copy) NSData *sample;
@property (nonatomic, assign) BOOL loading;
@property (nonatomic, assign) BOOL holding;
// 页面与实时计数。
@property (nonatomic, strong) UIScrollView *scroll;
@property (nonatomic, strong) UILabel *linkLabel;
@property (nonatomic, strong) UILabel *statusLabel;
@property (nonatomic, strong) UILabel *sampleLabel;
@property (nonatomic, strong) UILabel *countLabel;
// 操作区域。
@property (nonatomic, strong) UIButton *importButton;
@property (nonatomic, strong) UIButton *playButton;
@property (nonatomic, strong) UIButton *holdButton;
@property (nonatomic, strong) UIButton *replayButton;
@property (nonatomic, strong) UIButton *stopButton;
@property (nonatomic, strong) UISwitch *automatic;
// 人工观察与带时间的回执记录。
@property (nonatomic, strong) NSArray<UISegmentedControl *> *observations;
@property (nonatomic, strong) UITextView *logView;
@property (nonatomic, strong) NSDateFormatter *clock;
@end

@implementation TSFitAudioProbeVC

#pragma mark - 生命周期

// 进入页面不发送任何命令。
- (void)initData {
    [super initData];
    self.title = @"BLE 音频验证";
    self.probe = TSFitAudioProbe.sharedProbe;
    self.clock = [[NSDateFormatter alloc] init];
    self.clock.locale = [NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];
    self.clock.dateFormat = @"HH:mm:ss.SSS";
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(linkChanged:) name:TSDeviceConnectionSnapshotDidChangeNotification object:nil];
    [center addObserver:self selector:@selector(linkChanged:) name:TSDeviceBindingDidClearNotification object:nil];
    [center addObserver:self selector:@selector(didEnterBackground:) name:UIApplicationDidEnterBackgroundNotification object:nil];
}

// 设备屏幕与实际出声都需要人工确认，独立于命令回执。
- (void)setupViews {
    self.scroll = [[UIScrollView alloc] init];
    self.scroll.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    self.scroll.delaysContentTouches = NO;
    [self.view addSubview:self.scroll];
    self.linkLabel = [self label:@"" heading:YES];
    self.statusLabel = [self label:@"" heading:NO];
    self.statusLabel.textColor = UIColor.systemBlueColor;
    UIStackView *status = [self card:@[self.linkLabel, self.statusLabel,
        [self label:@"请从设备表盘开始，观察有没有跳转。此页不发起云端对话。FitKit 会在本机保存问答录音，请勿说敏感内容。" heading:NO]]];

    self.sampleLabel = [self label:@"选择不超过 15 秒的 WAV、M4A 或原始 PCM（16 kHz 单声道 Int16 小端）。" heading:NO];
    self.importButton = [self button:@"选择音频" action:@selector(chooseFile)];
    self.playButton = [self button:@"设备播放" action:@selector(playFile)];
    UIStackView *playback = [self card:@[[self label:@"1   独立播放" heading:YES], self.sampleLabel,
        [self row:@[self.importButton, self.playButton]]]];

    self.automatic = [[UISwitch alloc] init];
    self.automatic.on = self.probe.autoReplay;
    [self.automatic addTarget:self action:@selector(toggleAutoReplay) forControlEvents:UIControlEventValueChanged];
    UIStackView *option = [self row:@[[self label:@"松手后自动回放" heading:NO], self.automatic]];
    option.distribution = UIStackViewDistributionFill;
    option.alignment = UIStackViewAlignmentCenter;
    self.countLabel = [self label:@"" heading:NO];
    self.countLabel.font = [UIFont monospacedDigitSystemFontOfSize:14 weight:UIFontWeightMedium];
    self.holdButton = [self button:@"按住说话" action:@selector(releaseInput)];
    self.holdButton.configuration = UIButtonConfiguration.filledButtonConfiguration;
    [self.holdButton addTarget:self action:@selector(beginInput) forControlEvents:UIControlEventTouchDown];
    [self.holdButton addTarget:self action:@selector(releaseInput) forControlEvents:UIControlEventTouchUpOutside];
    [self.holdButton addTarget:self action:@selector(stopTest) forControlEvents:UIControlEventTouchCancel];
    self.replayButton = [self button:@"重播本轮" action:@selector(replay)];
    self.stopButton = [self button:@"停止测试" action:@selector(stopTest)];
    self.stopButton.tintColor = UIColor.systemRedColor;
    UIStackView *capture = [self card:@[[self label:@"2   AIAsking 拾音" heading:YES], option,
        [self label:@"按住后等首包到达，再说一句短话。关闭自动回放可单独验证拾音。最长 15 秒。" heading:NO],
        self.countLabel, self.holdButton, [self row:@[self.replayButton, self.stopButton]]]];

    NSArray *screens = @[@"未记", @"未跳转", @"AI 对话", @"AI 问答", @"其他"];
    NSArray *sounds = @[@"未记", @"完整", @"无声", @"不完整"];
    self.observations = @[[self choice:@"独立播放 · 屏幕" items:screens], [self choice:@"独立播放 · 声音" items:sounds],
                          [self choice:@"按住拾音 · 屏幕" items:screens], [self choice:@"松手回放 · 屏幕" items:screens],
                          [self choice:@"松手回放 · 声音" items:sounds]];
    NSMutableArray *fields = [NSMutableArray arrayWithObjects:[self label:@"3   记录实测结果" heading:YES],
        [self label:@"按设备实际表现选择。命令成功不能证明屏幕未跳转或已出声。" heading:NO], nil];
    for (UISegmentedControl *control in self.observations) {
        [fields addObject:[self label:control.accessibilityLabel heading:NO]];
        [fields addObject:control];
    }
    self.logView = [[UITextView alloc] init];
    self.logView.editable = NO;
    self.logView.font = [UIFont monospacedSystemFontOfSize:12 weight:UIFontWeightRegular];
    self.logView.backgroundColor = UIColor.secondarySystemBackgroundColor;
    self.logView.layer.cornerRadius = 8;
    [self.logView.heightAnchor constraintEqualToConstant:190].active = YES;
    UIStackView *events = [self card:@[[self label:@"设备回执与人工记录" heading:YES], self.logView,
        [self row:@[[self button:@"复制记录" action:@selector(copyLog)], [self button:@"清空记录" action:@selector(clearLog)]]]]];
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[status, playback, capture, [self card:fields], events]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 14;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.scroll addSubview:stack];
    UILayoutGuide *guide = self.scroll.contentLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.leadingAnchor constraintEqualToAnchor:guide.leadingAnchor constant:16],
        [stack.trailingAnchor constraintEqualToAnchor:guide.trailingAnchor constant:-16],
        [stack.topAnchor constraintEqualToAnchor:guide.topAnchor constant:12],
        [stack.bottomAnchor constraintEqualToAnchor:guide.bottomAnchor constant:-20],
        [stack.widthAnchor constraintEqualToAnchor:self.scroll.frameLayoutGuide.widthAnchor constant:-32]
    ]];
}

// 适配设备旋转和底部安全区。
- (void)layoutViews {
    CGFloat top = MAX(self.ts_navigationBarTotalHeight, self.view.safeAreaInsets.top);
    self.scroll.frame = UIEdgeInsetsInsetRect(self.view.bounds, UIEdgeInsetsMake(top, 0, self.view.safeAreaInsets.bottom, 0));
}

// 文件选择器关闭后也要刷新就绪状态。
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    __weak typeof(self) weakSelf = self;
    self.probe.onUpdate = ^(NSString *event) {
        if (event.length) [weakSelf appendLog:event];
        [weakSelf refresh];
    };
    [self.probe connectionChanged];
    [self refresh];
}

// 返回上级时停止未完成操作，保留原生回执互斥。
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    if ([self.presentedViewController isKindOfClass:UIDocumentPickerViewController.class]) return;
    self.holding = NO;
    [self.probe discardAudio];
    self.probe.onUpdate = nil;
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutViews];
}

#pragma mark - 私有方法

// 更新过程中保持按住按钮可触摸，以便收到松手或系统取消。
- (void)refresh {
    BOOL ready = self.probe.ready;
    BOOL idle = !self.probe.busy && !self.loading && !self.holding;
    BOOL playback = self.probe.playbackSupported;
    self.linkLabel.text = !ready ? @"请先连接就绪的 FIT 设备" : (playback ? @"FIT 已就绪 · 支持 BLE 播放" : @"FIT 已就绪 · 未声明 BLE 播放能力");
    if (!self.probe) self.linkLabel.text = @"当前 Demo 未集成 FIT 音频模块";
    self.statusLabel.text = self.loading ? @"正在读取文件…" : self.probe.statusText;
    self.countLabel.text = [NSString stringWithFormat:@"本轮 PCM   %lu B  ·  %.2f 秒",
                            (unsigned long)self.probe.capturedBytes, self.probe.capturedBytes / 32000.0];
    self.importButton.enabled = idle;
    self.playButton.enabled = idle && playback && self.sample.length;
    self.automatic.enabled = idle && playback;
    self.automatic.on = playback && self.probe.autoReplay;
    self.holdButton.enabled = self.holding || (idle && ready);
    [self.holdButton setTitle:self.holding ? @"松手结束" : @"按住说话" forState:UIControlStateNormal];
    self.replayButton.enabled = idle && playback && self.probe.capturedPCM.length;
    self.stopButton.enabled = self.probe.busy || self.holding;
}

// 只选择文件，不在解码完成时自动发往设备。
- (void)chooseFile {
    if (self.probe.busy || self.loading) return;
    UTType *raw = [UTType typeWithFilenameExtension:@"pcm"];
    UIDocumentPickerViewController *picker = [[UIDocumentPickerViewController alloc]
        initForOpeningContentTypes:raw ? @[UTTypeAudio, raw] : @[UTTypeData] asCopy:NO];
    picker.delegate = self;
    [self presentViewController:picker animated:YES completion:nil];
}

// 分阶段清除上次选择，历史结论仍保留在日志。
- (void)playFile {
    self.observations[0].selectedSegmentIndex = 0;
    self.observations[1].selectedSegmentIndex = 0;
    [self.probe playSample:self.sample];
}

// 独立拾音与自动回放都不调用 AI 对话。
- (void)beginInput {
    if (self.probe.busy || self.loading || self.holding) return;
    for (NSUInteger index = 2; index < self.observations.count; index++) {
        self.observations[index].selectedSegmentIndex = 0;
    }
    self.holding = YES;
    [self appendLog:self.automatic.on ? @"按下 · 松手自动回放" : @"按下 · 仅拾音"];
    [self.probe beginCapture];
    [self refresh];
}

// 抬手只提交当前手势。
- (void)releaseInput {
    if (!self.holding) return;
    self.holding = NO;
    [self.probe releaseCapture];
    [self refresh];
}

// 退到后台时不提交，也不自动重播。
- (void)didEnterBackground:(NSNotification *)notification {
    [self stopTest];
}

// 系统取消触摸时不能当作松手提交。
- (void)stopTest {
    self.holding = NO;
    [self.probe stop];
    [self refresh];
}

// 可核对松手时保留的内容。
- (void)replay {
    [self.probe replay];
}

// 设定下一轮的行为。
- (void)toggleAutoReplay {
    self.probe.autoReplay = self.automatic.on;
}

// 连接通知可能由后台队列发出。
- (void)linkChanged:(NSNotification *)notification {
    dispatch_async(dispatch_get_main_queue(), ^{
        [self.probe connectionChanged];
        if (!self.probe.busy) self.holding = NO;
        [self refresh];
    });
}

// 仅由人工选择记录屏幕、声音，避免把无回调误判为通过。
- (void)observed:(UISegmentedControl *)control {
    [self appendLog:[NSString stringWithFormat:@"实测 %@  %@", control.accessibilityLabel,
                     [control titleForSegmentAtIndex:control.selectedSegmentIndex]]];
}

// 不记录设备标识、文件路径或音频原始内容。
- (void)appendLog:(NSString *)line {
    NSString *previous = self.logView.text ?: @"";
    if (previous.length > 16000) {
        NSRange tail = NSMakeRange(previous.length - 15000, 15000);
        NSRange separator = [previous rangeOfString:@"\n" options:0 range:tail];
        previous = separator.location == NSNotFound ? @"" : [previous substringFromIndex:NSMaxRange(separator)];
    }
    self.logView.text = [previous stringByAppendingFormat:@"%@  %@\n", [self.clock stringFromDate:NSDate.date], line];
    [self.logView scrollRangeToVisible:NSMakeRange(self.logView.text.length, 0)];
}

// 只在用户主动操作时复制诊断文字。
- (void)copyLog {
    UIPasteboard.generalPasteboard.string = [NSString stringWithFormat:@"FitCloudKit BLE 音频验证\n%@\n%@",
                                             self.linkLabel.text, self.logView.text];
    [self appendLog:@"已复制文字记录"];
}

// 清空页面上的人工结论和日志，不向设备发送命令。
- (void)clearLog {
    self.logView.text = @"";
    for (UISegmentedControl *control in self.observations) control.selectedSegmentIndex = 0;
}

// 组装垂直区域。
- (UIStackView *)card:(NSArray<UIView *> *)views {
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:views];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 12;
    stack.layoutMarginsRelativeArrangement = YES;
    stack.layoutMargins = UIEdgeInsetsMake(16, 14, 16, 14);
    stack.backgroundColor = UIColor.systemBackgroundColor;
    stack.layer.cornerRadius = 16;
    return stack;
}

// 并排操作。
- (UIStackView *)row:(NSArray<UIView *> *)views {
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:views];
    stack.spacing = 10;
    stack.distribution = UIStackViewDistributionFillEqually;
    return stack;
}

// 标签支持换行和辅助字体大小。
- (UILabel *)label:(NSString *)text heading:(BOOL)heading {
    UILabel *label = [[UILabel alloc] init];
    label.text = text;
    label.numberOfLines = 0;
    label.font = [UIFont preferredFontForTextStyle:heading ? UIFontTextStyleHeadline : UIFontTextStyleSubheadline];
    label.adjustsFontForContentSizeCategory = YES;
    label.textColor = heading ? UIColor.labelColor : UIColor.secondaryLabelColor;
    return label;
}

// 操作按钮保留足够的触摸高度。
- (UIButton *)button:(NSString *)title action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    button.configuration = UIButtonConfiguration.tintedButtonConfiguration;
    [button setTitle:title forState:UIControlStateNormal];
    [button.heightAnchor constraintGreaterThanOrEqualToConstant:46].active = YES;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    return button;
}

// 默认未记录，避免暗示测试已经通过。
- (UISegmentedControl *)choice:(NSString *)name items:(NSArray<NSString *> *)items {
    UISegmentedControl *choice = [[UISegmentedControl alloc] initWithItems:items];
    choice.accessibilityLabel = name;
    choice.selectedSegmentIndex = 0;
    [choice addTarget:self action:@selector(observed:) forControlEvents:UIControlEventValueChanged];
    return choice;
}

#pragma mark - UIDocumentPickerDelegate

// 在文件授权区间内完成协调读取和转换，失败不能误播之前的文件。
- (void)documentPicker:(UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls {
    NSURL *url = urls.firstObject;
    if (!url || self.loading) return;
    self.loading = YES;
    self.sample = nil;
    self.sampleLabel.text = @"正在导入…";
    [self refresh];
    __weak typeof(self) weakSelf = self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        BOOL scoped = [url startAccessingSecurityScopedResource];
        __block NSData *pcm;
        __block NSError *decodeError;
        NSError *accessError;
        NSFileCoordinator *coordinator = [[NSFileCoordinator alloc] initWithFilePresenter:nil];
        [coordinator coordinateReadingItemAtURL:url options:0 error:&accessError byAccessor:^(NSURL *file) {
            pcm = [TSFitAudioSample readPCMFromURL:file error:&decodeError];
        }];
        if (scoped) [url stopAccessingSecurityScopedResource];
        dispatch_async(dispatch_get_main_queue(), ^{
            TSFitAudioProbeVC *page = weakSelf;
            page.loading = NO;
            page.sample = pcm;
            page.sampleLabel.text = pcm.length ? [NSString stringWithFormat:@"样本已就绪 · %.2f 秒 · 16 kHz 单声道", pcm.length / 32000.0]
                : (decodeError.localizedDescription ?: @"文件无法读取，请重新选择");
            [page appendLog:page.sampleLabel.text];
            [page refresh];
        });
    });
}

@end
