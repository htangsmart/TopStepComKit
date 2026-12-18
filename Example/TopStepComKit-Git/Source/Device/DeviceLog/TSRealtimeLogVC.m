//
//  TSRealtimeLogVC.m
//  TopStepComKit-Git_Example
//

#import "TSRealtimeLogVC.h"

// 仅预览最近 4 KiB，避免高频通知持续占用内存和主线程。
static const NSUInteger kPreviewByteLimit = 4096;
static const NSTimeInterval kPreviewInterval = 0.2;

@interface TSRealtimeLogVC ()

// 能力查询、开启和停止必须复用同一个 SDK 实例。
@property (nonatomic, strong) id<TSPeripheralLogInterface> peripheralLog;
// 仅可控制的连接允许选择日志来源。
@property (nonatomic, assign) BOOL canControl;
// 下一次抓取请求的来源。
@property (nonatomic, assign) TSPeripheralRealtimeLogTypes source;
// 本页面发起的抓取状态。
@property (nonatomic, assign) TSPeripheralRealtimeLogState captureState;
// 每次抓取单独持有一个缓冲区，与 SDK 串行回调同步访问。
@property (nonatomic, strong) NSMutableData *previewData;
// 定时合并预览更新。
@property (nonatomic, strong) NSTimer *previewTimer;
// 上次已显示的字节总数。
@property (nonatomic, assign) NSUInteger displayedBytes;
// 容纳来源、状态、预览和抓取按钮。
@property (nonatomic, strong) UIStackView *contentStack;
// 选择日志来源或提示只能被动接收。
@property (nonatomic, strong) UIButton *sourceButton;
// 当前抓取状态或失败原因。
@property (nonatomic, strong) UILabel *statusLabel;
// 已接收的数据量。
@property (nonatomic, strong) UILabel *sizeLabel;
// 显示设备实时上报的内容。
@property (nonatomic, strong) UITextView *previewView;
// 启动或停止当前抓取。
@property (nonatomic, strong) UIButton *captureButton;

@end

@implementation TSRealtimeLogVC

#pragma mark - 生命周期

// 仅接收模式不发送任何来源控制命令。
- (instancetype)initWithPeripheralLog:(id<TSPeripheralLogInterface>)peripheralLog
                           capability:(TSPeripheralRealtimeLogCapability)capability {
    self = [super init];
    if (self) {
        _peripheralLog = peripheralLog;
        _canControl = capability == TSPeripheralRealtimeLogCapabilityReceiveAndControl;
        _source = _canControl ? TSPeripheralRealtimeLogTypeFullLog : TSPeripheralRealtimeLogTypeNone;
    }
    return self;
}

// 搭建嵌入式预览面板。
- (void)setupViews {
    self.sourceButton = [UIButton buttonWithType:UIButtonTypeSystem];
    self.sourceButton.backgroundColor = TSColor_Card;
    self.sourceButton.layer.cornerRadius = TSRadius_MD;
    self.sourceButton.titleLabel.font = TSFont_Body;
    self.sourceButton.titleLabel.adjustsFontSizeToFitWidth = YES;
    [self.sourceButton setTitleColor:TSColor_TextSecondary forState:UIControlStateDisabled];
    [self.sourceButton addTarget:self action:@selector(chooseSource) forControlEvents:UIControlEventTouchUpInside];
    [self updateSourceTitle];

    self.statusLabel = [[UILabel alloc] init];
    self.statusLabel.font = TSFont_Body;
    self.statusLabel.numberOfLines = 2;
    self.sizeLabel = [[UILabel alloc] init];
    self.sizeLabel.font = TSFont_Caption;
    self.sizeLabel.textColor = TSColor_TextSecondary;
    [self.sizeLabel setContentCompressionResistancePriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    UIButton *clearButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [clearButton setTitle:TSLocalizedString(@"general.clear") forState:UIControlStateNormal];
    [clearButton addTarget:self action:@selector(clearPreview) forControlEvents:UIControlEventTouchUpInside];
    UIStackView *statusRow = [[UIStackView alloc] initWithArrangedSubviews:@[self.statusLabel, self.sizeLabel, clearButton]];
    statusRow.spacing = TSSpacing_SM;
    statusRow.alignment = UIStackViewAlignmentCenter;
    [self.statusLabel setContentHuggingPriority:UILayoutPriorityDefaultLow - 1 forAxis:UILayoutConstraintAxisHorizontal];

    self.previewView = [[UITextView alloc] init];
    self.previewView.editable = NO;
    self.previewView.backgroundColor = TSColor_Card;
    self.previewView.font = [UIFont fontWithName:@"Menlo" size:13];
    self.previewView.layer.cornerRadius = TSRadius_MD;
    self.previewView.textContainerInset = UIEdgeInsetsMake(12, 8, 12, 8);
    [self clearPreview];

    self.captureButton = [UIButton buttonWithType:UIButtonTypeSystem];
    self.captureButton.layer.cornerRadius = TSRadius_MD;
    self.captureButton.titleLabel.font = TSFont_H2;
    [self.captureButton setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
    [self.captureButton addTarget:self action:@selector(toggleCapture) forControlEvents:UIControlEventTouchUpInside];
    [self updateState:TSPeripheralRealtimeLogStateIdle message:TSLocalizedString(@"device_log.idle")];

    self.contentStack = [[UIStackView alloc] initWithArrangedSubviews:@[self.sourceButton, statusRow,
                                                                       self.previewView, self.captureButton]];
    self.contentStack.axis = UILayoutConstraintAxisVertical;
    self.contentStack.spacing = TSSpacing_SM;
    [self.view addSubview:self.contentStack];
    [self.sourceButton.heightAnchor constraintEqualToConstant:44].active = YES;
    [clearButton.widthAnchor constraintGreaterThanOrEqualToConstant:44].active = YES;
    [statusRow.heightAnchor constraintGreaterThanOrEqualToConstant:40].active = YES;
    [self.captureButton.heightAnchor constraintEqualToConstant:48].active = YES;
}

// 父页面已为分段控件预留顶部空间。
- (void)layoutViews {
    self.contentStack.frame = UIEdgeInsetsInsetRect(self.view.safeAreaLayoutGuide.layoutFrame,
        UIEdgeInsetsMake(TSSpacing_SM, TSSpacing_MD, TSSpacing_MD, TSSpacing_MD));
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutViews];
}

- (void)dealloc {
    [_previewTimer invalidate];
    if (_captureState == TSPeripheralRealtimeLogStateStarting || _captureState == TSPeripheralRealtimeLogStateRunning) {
        [_peripheralLog stopRealtimeLogWithCompletion:nil];
    }
}

#pragma mark - 公开方法

// 主动停止时等 SDK 确认释放抓取资源后再允许下一次启动。
- (void)stopCapture {
    if (self.captureState != TSPeripheralRealtimeLogStateStarting &&
        self.captureState != TSPeripheralRealtimeLogStateRunning) {
        return;
    }
    [self updateState:TSPeripheralRealtimeLogStateStopping message:TSLocalizedString(@"device_log.stopping")];
    __weak typeof(self) weakSelf = self;
    [self.peripheralLog stopRealtimeLogWithCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [weakSelf finishCapture:success ? TSLocalizedString(@"device_log.stopped") :
                                    (error.localizedDescription ?: TSLocalizedString(@"device_log.failed"))];
        });
    }];
}

#pragma mark - 私有方法

// 可控模式每次选择一种来源，也可只监听主动上报。
- (NSDictionary<NSNumber *, NSString *> *)sourceTitles {
    return @{
        @(TSPeripheralRealtimeLogTypeNone): TSLocalizedString(@"device_log.passive"),
        @(TSPeripheralRealtimeLogTypeFullLog): TSLocalizedString(@"device_log.full"),
        @(TSPeripheralRealtimeLogTypeSleepRaw): TSLocalizedString(@"device_log.sleep"),
        @(TSPeripheralRealtimeLogTypeStepRaw): TSLocalizedString(@"device_log.steps"),
        @(TSPeripheralRealtimeLogTypeHeartRateRaw): TSLocalizedString(@"device_log.heart_rate"),
        @(TSPeripheralRealtimeLogTypePowerStatistics): TSLocalizedString(@"device_log.power"),
        @(TSPeripheralRealtimeLogTypeAudioPCM): TSLocalizedString(@"device_log.pcm"),
        @(TSPeripheralRealtimeLogTypeDumpInfo): TSLocalizedString(@"device_log.dump")
    };
}

// 展示已选择的来源或只读模式。
- (void)updateSourceTitle {
    NSString *title = self.canControl ? [NSString stringWithFormat:@"%@  ·  %@  ▾",
        TSLocalizedString(@"device_log.source"), [self sourceTitles][@(self.source)]] :
        TSLocalizedString(@"device_log.receive_only");
    [self.sourceButton setTitle:title forState:UIControlStateNormal];
}

// 仅在空闲时允许切换来源。
- (void)chooseSource {
    if (!self.canControl || self.captureState != TSPeripheralRealtimeLogStateIdle) {
        return;
    }
    UIAlertController *sheet = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"device_log.source")
                                                                   message:nil preferredStyle:UIAlertControllerStyleActionSheet];
    NSDictionary<NSNumber *, NSString *> *titles = [self sourceTitles];
    __weak typeof(self) weakSelf = self;
    for (NSNumber *source in [titles.allKeys sortedArrayUsingSelector:@selector(compare:)]) {
        [sheet addAction:[UIAlertAction actionWithTitle:titles[source] style:UIAlertActionStyleDefault
                                               handler:^(UIAlertAction *action) {
            weakSelf.source = source.unsignedIntegerValue;
            [weakSelf updateSourceTitle];
        }]];
    }
    [sheet addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.cancel")
                                              style:UIAlertActionStyleCancel handler:nil]];
    sheet.popoverPresentationController.sourceView = self.sourceButton;
    sheet.popoverPresentationController.sourceRect = self.sourceButton.bounds;
    [self presentViewController:sheet animated:YES completion:nil];
}

// 启动中也允许停止，停止期间不可重入。
- (void)updateState:(TSPeripheralRealtimeLogState)state message:(NSString *)message {
    self.captureState = state;
    self.statusLabel.text = message;
    self.statusLabel.textColor = state == TSPeripheralRealtimeLogStateRunning ? TSColor_Success : TSColor_TextPrimary;
    BOOL idle = state == TSPeripheralRealtimeLogStateIdle;
    self.sourceButton.enabled = self.canControl && idle;
    self.captureButton.enabled = state != TSPeripheralRealtimeLogStateStopping;
    self.captureButton.backgroundColor = idle ? TSColor_Primary : TSColor_Danger;
    NSString *title = idle ? TSLocalizedString(@"device_log.start") : TSLocalizedString(@"device_log.stop");
    [self.captureButton setTitle:title forState:UIControlStateNormal];
}

// 先准备预览缓冲，SDK 可能在 Started 事件前就交付数据。
- (void)toggleCapture {
    if (self.captureState != TSPeripheralRealtimeLogStateIdle) {
        [self stopCapture];
        return;
    }
    if ([self.peripheralLog respondsToSelector:@selector(realtimeLogState)] &&
        self.peripheralLog.realtimeLogState != TSPeripheralRealtimeLogStateIdle) {
        self.statusLabel.text = TSLocalizedString(@"device_log.busy");
        return;
    }
    [self updateState:TSPeripheralRealtimeLogStateStarting message:TSLocalizedString(@"device_log.starting")];
    NSMutableData *buffer = [NSMutableData data];
    self.previewData = buffer;
    [self clearPreview];
    __block NSUInteger receivedBytes = 0;
    __weak typeof(self) weakSelf = self;
    self.previewTimer = [NSTimer scheduledTimerWithTimeInterval:kPreviewInterval repeats:YES block:^(NSTimer *timer) {
        NSData *data;
        NSUInteger total;
        @synchronized (buffer) {
            total = receivedBytes;
            if (total == weakSelf.displayedBytes) {
                return;
            }
            data = [buffer copy];
        }
        [weakSelf showPreview:data totalBytes:total];
    }];
    [self.peripheralLog startRealtimeLogWithTypes:self.source dataHandler:^(NSString *deviceIdentifier, NSData *data) {
        @synchronized (buffer) {
            receivedBytes += data.length;
            [buffer appendData:data];
            if (buffer.length > kPreviewByteLimit) {
                [buffer replaceBytesInRange:NSMakeRange(0, buffer.length - kPreviewByteLimit) withBytes:NULL length:0];
            }
        }
    } eventHandler:^(NSString *deviceIdentifier, TSPeripheralRealtimeLogEvent event, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            if (strongSelf.previewData != buffer || strongSelf.captureState == TSPeripheralRealtimeLogStateStopping) {
                return;
            }
            if (event == TSPeripheralRealtimeLogEventStarted) {
                [strongSelf updateState:TSPeripheralRealtimeLogStateRunning message:TSLocalizedString(@"device_log.running")];
            } else if (event == TSPeripheralRealtimeLogEventFailed) {
                [strongSelf finishCapture:error.localizedDescription ?: TSLocalizedString(@"device_log.failed")];
            } else {
                [strongSelf finishCapture:TSLocalizedString(@"device_log.stopped")];
            }
        });
    }];
}

// 在终态展示最后一批数据，并释放定时器。
- (void)finishCapture:(NSString *)message {
    [self.previewTimer fire];
    [self.previewTimer invalidate];
    self.previewTimer = nil;
    [self updateState:TSPeripheralRealtimeLogStateIdle message:message];
}

// 清空本地预览，不改变设备上的日志。
- (void)clearPreview {
    @synchronized (self.previewData) {
        self.previewData.length = 0;
    }
    if (self.captureState != TSPeripheralRealtimeLogStateRunning) {
        self.displayedBytes = 0;
        self.sizeLabel.text = @"0 B";
    }
    self.previewView.text = TSLocalizedString(@"device_log.preview");
    self.previewView.textColor = TSColor_TextSecondary;
}

// 预览文本日志，遇到二进制数据时显示十六进制。
- (void)showPreview:(NSData *)data totalBytes:(NSUInteger)total {
    self.displayedBytes = total;
    self.sizeLabel.text = [NSByteCountFormatter stringFromByteCount:total countStyle:NSByteCountFormatterCountStyleFile];
    if (!data.length) {
        return;
    }
    self.previewView.textColor = TSColor_TextPrimary;
    self.previewView.text = [self previewTextForData:data truncated:total > data.length];
    [self.previewView scrollRangeToVisible:NSMakeRange(self.previewView.text.length, 0)];
}

// 超过窗口时跳过开头截断的 UTF-8 续字节，下一次刷新会合并跨包数据。
- (NSString *)previewTextForData:(NSData *)data truncated:(BOOL)truncated {
    const uint8_t *bytes = data.bytes;
    NSUInteger offset = 0;
    while (truncated && offset < MIN(data.length, 3) && (bytes[offset] & 0xC0) == 0x80) {
        offset++;
    }
    NSString *text = [[NSString alloc] initWithBytes:bytes + offset length:data.length - offset encoding:NSUTF8StringEncoding];
    NSMutableCharacterSet *controls = [NSCharacterSet.controlCharacterSet mutableCopy];
    [controls removeCharactersInString:@"\r\n\t"];
    if (text.length && [text rangeOfCharacterFromSet:controls].location == NSNotFound) {
        return text;
    }
    NSMutableString *hex = [NSMutableString stringWithCapacity:data.length * 3];
    for (NSUInteger index = 0; index < data.length; index++) {
        [hex appendFormat:@"%02X%@", bytes[index], (index + 1) % 16 ? @" " : @"\n"];
    }
    return hex;
}

@end
