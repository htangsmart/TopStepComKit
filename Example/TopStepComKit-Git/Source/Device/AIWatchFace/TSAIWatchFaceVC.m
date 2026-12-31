#import "TSAIWatchFaceVC.h"

#import <ImageIO/ImageIO.h>
#import <PhotosUI/PhotosUI.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <TopStepAIKit/TopStepAIKit.h>

#import "TSAIWatchFaceDemoCoordinator.h"
#import "TSAIWatchFaceEditorView.h"
#import "TSAIWatchFaceTimeLayout.h"
#import "TSDialEditorAppearance.h"
#import "TSDialEditorState.h"
#import "TSDialTimePositionView.h"
#import "TSAppDelegate.h"
#import "TSDeviceCoordinator.h"
#import "TSDialImageCropVC.h"
#import "TSDialPreviewView.h"

// 协调手表预览、手机创作和表盘安装的页面状态。
@interface TSAIWatchFaceVC () <PHPickerViewControllerDelegate, UITextFieldDelegate>
// 自动收到手表来图时只加载弹窗，手动进入时保留完整创作页。
@property (nonatomic, assign) BOOL watchPreviewOnly;
// 订阅由宿主持有，页面只显示当前绑定的状态。
@property (nonatomic, strong) TSAIWatchFaceDemoCoordinator *coordinator;
// 当前页面对应的绑定版本，用于识别换绑。
@property (nonatomic, assign) NSUInteger bindingGeneration;
// 页面是否可见。
@property (nonatomic, assign) BOOL pageVisible;
// 应用是否处于前台活动状态。
@property (nonatomic, assign) BOOL appActive;
// 是否正在请求重新连接手表。
@property (nonatomic, assign) BOOL reconnecting;
// 承载预览、输入和背景选择控件的滚动编辑面板。
@property (nonatomic, strong) TSAIWatchFaceEditorView *scrollView;
// 编辑态只保留最近的本地素材，安装提交和手表预览分别管理。
@property (nonatomic, copy) NSArray<NSDictionary *> *materials;
// 手机单图草稿的时间样式、位置和背景配置。
@property (nonatomic, strong) TSDialEditorState *editorState;
// 当前连接的时间布局请求，释放后丢弃旧结果。
@property (nonatomic, strong) TSAIWatchFaceTimeLayout *layoutRequest;
// 当前模板的时间布局是否加载或校验失败。
@property (nonatomic, assign) BOOL layoutFailed;
// 通过屏幕尺寸和时间位置校验的布局约束。
@property (nonatomic, strong) TSCustomDialStyleConstraint *layoutConstraint;
// 叠加在预览背景上的透明时间图。
@property (nonatomic, strong) UIImage *timeImage;
// 已请求时间布局的连接版本，避免重复加载。
@property (nonatomic, assign) NSUInteger layoutGeneration;
// 当前时间布局对应的手表。
@property (nonatomic, weak) TSPeripheral *layoutPeripheral;
// 显示设备状态、重连入口和手表预览入口的提示栏。
@property (nonatomic, strong) UIStackView *banner;
// 重新查看手表预览或核对安装结果的按钮。
@property (nonatomic, strong) UIButton *revealButton;
// 固定在编辑面板底部的安装操作区。
@property (nonatomic, strong) UIView *footer;
// 页面浮层后方的遮罩。
@property (nonatomic, strong) UIView *backdrop;
// 当前展示的操作浮层。
@property (nonatomic, strong) UIStackView *overlay;
// 与编辑器共用草稿的放大预览。
@property (nonatomic, strong) TSDialPreviewView *expanded;
// 供用户核对和修改语音识别结果的文本框。
@property (nonatomic, strong) UITextView *transcript;
// 显示录音时长和识别状态的标签。
@property (nonatomic, strong) UILabel *recordingLabel;
// 只在麦克风就绪时提示用户开始说话。
@property (nonatomic, strong) UILabel *recordingHint;
// 定时刷新录音时长的计时器。
@property (nonatomic, strong) NSTimer *recordingTimer;
// 当前连续采音段的起始时间，以系统运行时间计。
@property (nonatomic, assign) NSTimeInterval recordingStart;
// 已结束的采音段总时长，不含连接和恢复等待。
@property (nonatomic, assign) NSTimeInterval recordedDuration;
// 结束录音并等待识别结果的按钮。
@property (nonatomic, strong) UIButton *finishButton;
// 展示安装进度和成功结果的面板。
@property (nonatomic, strong) UIStackView *installPanel;
// 当前安装会话对应的表盘预览。
@property (nonatomic, strong) TSDialPreviewView *installPreview;
// 显示制表、安装或完成状态的标题。
@property (nonatomic, strong) UILabel *installTitle;
// 显示安装进度百分比的标签。
@property (nonatomic, strong) UILabel *installPercent;
// 手表确认安装成功后显示的标记。
@property (nonatomic, strong) UIImageView *successMark;
// 安装期间的连接提示或成功后的操作说明。
@property (nonatomic, strong) UILabel *installDetail;
// 关闭安装结果并返回编辑页的按钮。
@property (nonatomic, strong) UIButton *doneButton;
// 当前安装面板展示的会话标识。
@property (nonatomic, copy) NSString *presentedSession;
// 用户已关闭成功结果页的会话标识。
@property (nonatomic, copy) NSString *completedSession;
// 安装结果未同步时用户已手动核对的会话标识。
@property (nonatomic, copy) NSString *acknowledgedSession;
// 提示栏中显示的设备连接或表盘任务状态。
@property (nonatomic, strong) UILabel *deviceStatus;
// 通过宿主重新连接手表的按钮。
@property (nonatomic, strong) UIButton *reconnectButton;
// 显示 SDK 上报进度的安装进度条。
@property (nonatomic, strong) UIProgressView *progressView;
// 展示手表预览、时间位置选择和确认操作的面板。
@property (nonatomic, strong) UIStackView *watchPanel;
// 切换图片时中断上一张图尚未结束的下滑手势。
@property (nonatomic, strong) UIPanGestureRecognizer *watchHeaderPan;
// 手表背景只读，时间图层和选择状态与手机草稿分开。
@property (nonatomic, strong) TSDialPreviewView *watchPreview;
// 手表预览弹层中的时间位置选择器。
@property (nonatomic, strong) TSDialTimePositionView *watchPositions;
// 当前展示的手表预览快照，用于校验会话和图片版本。
@property (nonatomic, strong) TSAIWatchFaceSnapshot *displayedSnapshot;
// 显示时间位置生效条件和手表安装提示的标签。
@property (nonatomic, strong) UILabel *watchHint;
// 重新加载手表预览时间样式的按钮。
@property (nonatomic, strong) UIButton *watchRetry;
// 根据设备屏幕比例调整来图高度，空间不足时允许缩小预览。
@property (nonatomic, strong) NSLayoutConstraint *watchPreviewHeight;
// 当前预览是否允许在手机端确认安装。
@property (nonatomic, assign) BOOL canConfirmWatchImage;
// 仅用于不能在手机确认的弹窗，随当前预览释放，不写入安装模板。
@property (nonatomic, assign) TSDialTimePosition previewOnlyPosition;
// 显示剩余确认时间或等待设备结果的标签。
@property (nonatomic, strong) UILabel *countdownLabel;
// 显示手表预览确认请求的错误提示。
@property (nonatomic, strong) UILabel *commandStatus;
// 确认当前手表预览并继续安装的按钮。
@property (nonatomic, strong) UIButton *nextButton;
// 仅在本机隐藏当前手表预览的按钮。
@property (nonatomic, strong) UIButton *hideButton;
// 按确认期限刷新剩余时间的计时器。
@property (nonatomic, strong) NSTimer *countdownTimer;
// 正在等待确认回调的图片标识，用于避免重复提交。
@property (nonatomic, copy) NSString *confirmingImageID;
// 手表预览面板当前显示的图片标识。
@property (nonatomic, copy) NSString *displayedImageID;
// 手机创作使用的图片描述输入框，图片和提示词均不写入本地文件。
@property (nonatomic, strong) UITextField *promptField;
// 手机创作进度和错误提示标签。
@property (nonatomic, strong) UILabel *editorStatus;
// 沿用自定义表盘的单图记录。source 用于重裁，image 是待提交的纯背景，crop 为归一化选区。
@property (nonatomic, copy) NSDictionary *localDraft;
// 预览和裁切共用设备实屏几何，表壳与圆角仅用于显示。
@property (nonatomic, strong) TSPeripheralScreen *draftScreen;
// 显示当前手机草稿和时间位置的实时预览。
@property (nonatomic, strong) TSDialPreviewView *localPreview;
// 打开当前背景裁切页的按钮。
@property (nonatomic, strong) UIButton *cropButton;
// 只管理当前草稿的裁切页，不影响系统选图或其他弹窗。
@property (nonatomic, weak) TSDialImageCropVC *cropController;
// 根据文字描述生成背景图的按钮。
@property (nonatomic, strong) UIButton *generateButton;
// 开始或结束语音输入的按钮。
@property (nonatomic, strong) UIButton *recordButton;
// 取消当前语音或生图任务的按钮。
@property (nonatomic, strong) UIButton *stopButton;
// 从系统相册选择背景图的按钮。
@property (nonatomic, strong) UIButton *photoButton;
// 将当前手机草稿提交给手表安装的按钮。
@property (nonatomic, strong) UIButton *installButton;
// 发起当前创作任务的 AI 上下文，用于取消对应服务中的任务。
@property (nonatomic, strong) TSAIContext *creationContext;
// 当前创作请求标识，用于丢弃过期的授权和任务回调。
@property (nonatomic, strong) NSUUID *creationRequest;
// 从请求授权到识别完成的语音请求，离开页面时只取消这一类创作。
@property (nonatomic, strong) NSUUID *speechRequest;
// 系统授权弹窗可能先返回结果，等应用恢复活动后再开麦。
@property (nonatomic, assign) BOOL awaitingRecordingActivation;
// 当前麦克风识别任务标识。
@property (nonatomic, copy) NSString *speechTaskID;
// 当前图片生成任务标识。
@property (nonatomic, copy) NSString *imageTaskID;
// 是否已请求结束录音且正在等待识别结果。
@property (nonatomic, assign) BOOL finishingSpeech;
// 当前展示的系统图片选择器。
@property (nonatomic, weak) PHPickerViewController *picker;
// 本次安装的提交标识，用于防止重复提交并过滤旧回调。
@property (nonatomic, strong) NSUUID *submission;
// 手机草稿被受理后返回的安装会话标识。
@property (nonatomic, copy) NSString *localSessionID;
@end

@implementation TSAIWatchFaceVC

#pragma mark - 生命周期

// 复用 App 的设备权限与订阅，不重新注册鉴权或蓝牙状态回调。
- (void)initData {
    [super initData];
    if (!self.watchPreviewOnly) self.title = @"AI 表盘";
    self.coordinator = ((TSAppDelegate *)UIApplication.sharedApplication.delegate).watchFaceCoordinator;
    self.bindingGeneration = self.coordinator.bindingGeneration;
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(snapshotChanged:) name:TSAIWatchFaceDemoDidChangeNotification
                 object:self.coordinator];
    [center addObserver:self selector:@selector(pauseDisplay:) name:UIApplicationWillResignActiveNotification object:nil];
    [center addObserver:self selector:@selector(refreshDisplay:) name:UIApplicationDidBecomeActiveNotification object:nil];
    [center addObserver:self selector:@selector(refreshDisplay:) name:UIApplicationSignificantTimeChangeNotification object:nil];
    [center addObserver:self selector:@selector(stopRecordingIfNeeded:) name:UIApplicationDidEnterBackgroundNotification object:nil];
}

// 恢复导航栏并刷新当前表盘快照。
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    if (!self.watchPreviewOnly) [self.navigationController setNavigationBarHidden:NO animated:animated];
    if (!self.watchPreviewOnly && self.navigationController.viewControllers.firstObject == self) {
        self.navigationItem.leftBarButtonItem = [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemClose
            target:self action:@selector(closePage)];
    }
    self.pageVisible = YES;
    [self refreshDisplay:nil];
}

// 页面离开时停止语音输入并更新显示状态。
- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    self.pageVisible = NO;
    [self stopRecordingIfNeeded:nil];
    [self render];
}

// 移除通知监听、停止计时器并取消未完成的识别和生图任务。
- (void)dealloc {
    [_recordingTimer invalidate];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [_countdownTimer invalidate];
    if (_speechTaskID.length) [_creationContext.speech cancelRecognitionWithTaskId:_speechTaskID];
    if (_imageTaskID.length) [_creationContext.imageGeneration cancelImageGenerationWithTaskId:_imageTaskID];
}

#pragma mark - 公开方法

// 透明呈现使当前页面留在原处，关闭后恢复其导航栈和滚动位置。
+ (instancetype)watchPreviewController {
    TSAIWatchFaceVC *preview = [self new];
    preview.watchPreviewOnly = YES;
    preview.modalPresentationStyle = UIModalPresentationOverFullScreen;
    preview.modalTransitionStyle = UIModalTransitionStyleCrossDissolve;
    return preview;
}

// 优先说明安装事实，结果不确定时不引导用户重复安装。
+ (NSString *)failureMessageForSnapshot:(TSAIWatchFaceSnapshot *)snapshot {
    if (snapshot.outcome == TSAIWatchFaceInstallOutcomeUnknown) {
        return NSLocalizedString(@"安装结果待核对，请重连后查看手表", nil);
    }
    if (snapshot.outcome == TSAIWatchFaceInstallOutcomeSucceeded) {
        return NSLocalizedString(@"表盘已安装，后续同步异常", nil);
    }
    return [self messageForError:snapshot.error fallback:[self failureAt:snapshot.failedStage]];
}

#pragma mark - 私有方法 - 界面

// 自动预览和手动创作复用同一张来图面板，自动预览无需初始化编辑器和安装页。
- (void)setupViews {
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleLight;
    if (self.watchPreviewOnly) {
        self.view.backgroundColor = UIColor.clearColor;
        self.view.opaque = NO;
        [self buildWatchPanel];
        return;
    }
    self.view.backgroundColor = [TSDialEditorAppearance color:0xF6F5F2];
    UINavigationBarAppearance *navigation = UINavigationBarAppearance.new;
    [navigation configureWithOpaqueBackground];
    navigation.backgroundColor = self.view.backgroundColor;
    navigation.shadowColor = UIColor.clearColor;
    self.navigationItem.standardAppearance = navigation;
    self.navigationItem.scrollEdgeAppearance = navigation;
    self.navigationItem.rightBarButtonItem = [[UIBarButtonItem alloc] initWithImage:[UIImage systemImageNamed:@"info.circle"]
        style:UIBarButtonItemStylePlain target:self action:@selector(showHelp)];
    self.navigationItem.rightBarButtonItem.tintColor = [TSDialEditorAppearance color:0x252823];
    self.navigationItem.rightBarButtonItem.accessibilityLabel = @"使用说明";
    self.editorState = [TSDialEditorState aiWatchFaceState];
    self.scrollView = [[TSAIWatchFaceEditorView alloc] initWithFrame:CGRectZero];
    self.materials = self.scrollView.inspirations;
    self.promptField = self.scrollView.prompt;
    self.promptField.delegate = self;
    self.photoButton = self.scrollView.photoButton;
    self.editorStatus = self.scrollView.status;
    self.recordButton = self.scrollView.recordButton;
    self.generateButton = self.scrollView.generateButton;
    self.stopButton = self.scrollView.cancelButton;
    self.cropButton = self.scrollView.cropButton;
    self.localPreview = self.scrollView.preview;
    [self.cropButton addTarget:self action:@selector(adjustLocalImage) forControlEvents:UIControlEventTouchUpInside];
    [self.generateButton addTarget:self action:@selector(generateFromText:) forControlEvents:UIControlEventTouchUpInside];
    [self.photoButton addTarget:self action:@selector(choosePhoto) forControlEvents:UIControlEventTouchUpInside];
    [self.recordButton addTarget:self action:@selector(toggleRecording) forControlEvents:UIControlEventTouchUpInside];
    [self.stopButton addTarget:self action:@selector(abandonCreation:) forControlEvents:UIControlEventTouchUpInside];
    [self.scrollView.retryButton addTarget:self action:@selector(retryLayout) forControlEvents:UIControlEventTouchUpInside];
    __weak typeof(self) weakSelf = self;
    self.scrollView.onSelection = ^(NSUInteger index) { [weakSelf selectMaterialAtIndex:index]; };
    self.scrollView.positions.onPositionSelected = ^(NSInteger position) { [weakSelf selectPosition:position]; };
    self.localPreview.onExpandRequested = ^{ [weakSelf expandPreview]; };
    self.scrollView.example.onExpandRequested = self.localPreview.onExpandRequested;
    self.deviceStatus = [self label:nil title:NO];
    self.deviceStatus.accessibilityIdentifier = @"AIWatchFace.status";
    self.deviceStatus.textAlignment = NSTextAlignmentLeft;
    self.reconnectButton = [self button:@"重新连接" primary:NO action:@selector(reconnect)];
    self.revealButton = [self button:@"查看" primary:NO action:@selector(revealImage)];
    [self.revealButton setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    [self.reconnectButton setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    self.banner = [self stack:@[self.deviceStatus, self.reconnectButton, self.revealButton] horizontal:YES];
    self.banner.distribution = UIStackViewDistributionFill;
    self.banner.layoutMarginsRelativeArrangement = YES;
    self.banner.layoutMargins = UIEdgeInsetsMake(5, 20, 5, 20);
    self.banner.backgroundColor = [TSDialEditorAppearance color:0xEDF0E7];
    [self.deviceStatus setContentCompressionResistancePriority:UILayoutPriorityDefaultLow forAxis:UILayoutConstraintAxisHorizontal];
    self.installButton = [self button:@"安装到手表" primary:YES action:@selector(installLocalImage:)];
    self.installButton.accessibilityIdentifier = @"AIWatchFace.install";
    UIButtonConfiguration *style = self.installButton.configuration;
    style.image = [UIImage systemImageNamed:@"applewatch"];
    style.imagePadding = 7;
    self.installButton.configuration = style;
    self.footer = UIView.new;
    self.footer.backgroundColor = UIColor.whiteColor;
    [self.footer addSubview:self.installButton];
    self.installButton.translatesAutoresizingMaskIntoConstraints = NO;
    UIStackView *column = [self stack:@[self.banner, self.scrollView, self.footer] horizontal:NO];
    column.spacing = 0;
    column.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:column];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    NSLayoutConstraint *height = [self.footer.heightAnchor constraintEqualToConstant:78];
    height.priority = 999;
    [NSLayoutConstraint activateConstraints:@[
        [column.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [column.bottomAnchor constraintEqualToAnchor:self.view.keyboardLayoutGuide.topAnchor],
        [column.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [column.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        height, [self.installButton.heightAnchor constraintEqualToConstant:52],
        [self.installButton.leadingAnchor constraintEqualToAnchor:self.footer.leadingAnchor constant:21],
        [self.installButton.trailingAnchor constraintEqualToAnchor:self.footer.trailingAnchor constant:-21],
        [self.installButton.centerYAnchor constraintEqualToAnchor:self.footer.centerYAnchor]
    ]];
    [self buildInstallPanel];
    [self buildWatchPanel];
    self.banner.hidden = self.footer.hidden = YES;
    self.scrollView.example.hidden = self.localPreview.hidden = YES;
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(revealInput:)
        name:UIKeyboardDidShowNotification object:nil];
}

// 键盘出现后滚动到输入行，避免小屏幕遮挡生成入口。
- (void)revealInput:(NSNotification *)notification {
    if (self.promptField.isFirstResponder) {
        CGRect rect = [self.promptField convertRect:self.promptField.bounds toView:self.scrollView];
        [self.scrollView scrollRectToVisible:CGRectInset(rect, 0, -12) animated:YES];
    }
}

// 页面布局已在创建视图时通过约束完成。
- (void)layoutViews {}

// 表盘安装使用真实快照进度，成品只在本页本轮成功时展示。
- (void)buildInstallPanel {
    self.installPreview = [[TSDialPreviewView alloc] initWithFrame:CGRectZero];
    self.installPreview.aiWatchFaceMode = YES;
    self.installTitle = [self label:nil title:YES];
    self.installPercent = [self label:nil title:NO];
    self.installPercent.font = [UIFont monospacedDigitSystemFontOfSize:38 weight:UIFontWeightSemibold];
    self.installPercent.textColor = [TSDialEditorAppearance color:0x35472E];
    self.installPercent.accessibilityIdentifier = @"AIWatchFace.progress";
    self.successMark = [[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"checkmark.circle.fill"
        withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:40]]];
    self.successMark.contentMode = UIViewContentModeCenter;
    self.successMark.tintColor = [TSDialEditorAppearance color:0x607253];
    self.installDetail = [self label:nil title:NO];
    self.progressView = UIProgressView.new;
    self.progressView.progressTintColor = [TSDialEditorAppearance color:0xF16D43];
    self.progressView.trackTintColor = [TSDialEditorAppearance color:0xE7EAE1];
    self.doneButton = [self button:@"完成" primary:YES action:@selector(finishInstall)];
    self.doneButton.accessibilityIdentifier = @"AIWatchFace.done";
    self.doneButton.hidden = YES;
    self.doneButton.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:self.doneButton];
    self.installPanel = [self stack:@[self.installPreview, self.successMark, self.installTitle,
                                     self.installPercent, self.progressView, self.installDetail] horizontal:NO];
    self.installPanel.hidden = YES;
    self.installPanel.spacing = 13;
    self.installPanel.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:self.installPanel];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    NSLayoutConstraint *height = [self.installPreview.heightAnchor constraintEqualToConstant:290];
    height.priority = UILayoutPriorityDefaultHigh;
    [NSLayoutConstraint activateConstraints:@[
        height,
        [self.doneButton.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:21],
        [self.doneButton.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-21],
        [self.doneButton.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor constant:-13],
        [self.doneButton.heightAnchor constraintEqualToConstant:52],
        [self.installPanel.centerYAnchor constraintEqualToAnchor:safe.centerYAnchor constant:-24],
        [self.installPanel.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:22],
        [self.installPanel.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-22],
        [self.installPanel.bottomAnchor constraintLessThanOrEqualToAnchor:self.doneButton.topAnchor constant:-8]
    ]];
}

// 手表来图只在当前预览中叠加时间。确认仍交给原会话，绝不把预览图当成手机原图重新安装。
- (void)buildWatchPanel {
    self.watchPreview = [[TSDialPreviewView alloc] initWithFrame:CGRectZero];
    self.watchPreview.aiWatchFaceMode = YES;
    self.watchPreview.enlarged = YES;
    self.watchPreview.accessibilityIdentifier = @"AIWatchFace.watchPreview";
    self.watchPositions = [[TSDialTimePositionView alloc] initWithFrame:CGRectZero];
    self.watchPositions.aiWatchFaceMode = YES;
    self.watchPositions.watchPreviewMode = YES;
    self.watchPositions.hidden = YES;
    NSLayoutConstraint *height = [self.watchPositions.heightAnchor constraintEqualToConstant:self.watchPositions.preferredHeight];
    height.priority = 999;
    height.active = YES;
    self.watchHint = [self label:nil title:NO];
    self.watchHint.accessibilityIdentifier = @"AIWatchFace.watchHint";
    self.watchHint.font = [UIFont systemFontOfSize:13];
    self.watchHint.textColor = [TSDialEditorAppearance color:0x677160];
    self.watchRetry = [self button:@"重新加载时间样式" primary:NO action:@selector(retryLayout)];
    self.watchRetry.hidden = YES;
    self.countdownLabel = [self label:nil title:NO];
    self.commandStatus = [self label:nil title:NO];
    self.commandStatus.textColor = [TSDialEditorAppearance color:0xB54C28];
    self.nextButton = [self button:@"下一步 · 安装" primary:YES action:@selector(confirmWatchPreview:)];
    self.nextButton.accessibilityIdentifier = @"AIWatchFace.confirm";
    self.hideButton = [self button:@"仅在手机关闭" primary:NO action:@selector(hideWatchPreview:)];
    self.hideButton.accessibilityIdentifier = @"AIWatchFace.hide";
    UIStackView *actions = [self stack:@[self.hideButton, self.nextButton] horizontal:YES];
    actions.distribution = UIStackViewDistributionFill;
    actions.spacing = 11;
    NSLayoutConstraint *width = [self.nextButton.widthAnchor constraintEqualToAnchor:self.hideButton.widthAnchor multiplier:1.13];
    width.priority = 999;
    width.active = YES;
    [actions.heightAnchor constraintEqualToConstant:52].active = YES;
    UIStackView *header = [self watchPreviewHeader];
    self.watchPanel = [self stack:@[header, self.watchPreview, self.watchPositions, self.watchRetry,
        self.countdownLabel, self.commandStatus, self.watchHint, actions] horizontal:NO];
    self.watchPanel.accessibilityIdentifier = @"AIWatchFace.watchPanel";
    [self.watchPanel setCustomSpacing:19 afterView:header];
    [self.watchPanel setCustomSpacing:6 afterView:self.watchPreview];
    [self.watchPanel setCustomSpacing:16 afterView:self.watchPositions];
    [self.watchPanel setCustomSpacing:18 afterView:self.watchHint];
    self.watchPanel.hidden = YES;
}

// 拖动区域只覆盖标题，避免与时间位置和安装按钮争抢手势。
- (UIStackView *)watchPreviewHeader {
    UIView *handle = UIView.new;
    UIView *indicator = UIView.new;
    indicator.backgroundColor = [TSDialEditorAppearance color:0xE0E3DC];
    indicator.layer.cornerRadius = 2;
    indicator.translatesAutoresizingMaskIntoConstraints = NO;
    [handle addSubview:indicator];
    [NSLayoutConstraint activateConstraints:@[
        [indicator.centerXAnchor constraintEqualToAnchor:handle.centerXAnchor],
        [indicator.topAnchor constraintEqualToAnchor:handle.topAnchor],
        [indicator.bottomAnchor constraintEqualToAnchor:handle.bottomAnchor],
        [indicator.widthAnchor constraintEqualToConstant:38],
        [indicator.heightAnchor constraintEqualToConstant:4]
    ]];
    UILabel *origin = [self label:@"来自手表" title:NO];
    origin.font = [UIFont systemFontOfSize:13 weight:UIFontWeightMedium];
    origin.textColor = [TSDialEditorAppearance color:0x586E4D];
    NSTextAttachment *icon = NSTextAttachment.new;
    icon.image = [[UIImage systemImageNamed:@"applewatch"] imageWithTintColor:origin.textColor
        renderingMode:UIImageRenderingModeAlwaysOriginal];
    icon.bounds = CGRectMake(0, -3, 15, 17);
    NSMutableAttributedString *heading = [[NSAttributedString attributedStringWithAttachment:icon] mutableCopy];
    [heading appendAttributedString:[[NSAttributedString alloc] initWithString:@"  来自手表"]];
    origin.attributedText = heading;
    origin.accessibilityLabel = @"来自手表";
    UILabel *title = [self label:@"图片已生成" title:YES];
    title.font = [UIFont systemFontOfSize:23 weight:UIFontWeightSemibold];
    UIStackView *header = [self stack:@[handle, origin, title] horizontal:NO];
    header.accessibilityIdentifier = @"AIWatchFace.watchHeader";
    header.spacing = 7;
    [header setCustomSpacing:17 afterView:handle];
    self.watchHeaderPan = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(dragWatchHeader:)];
    [header addGestureRecognizer:self.watchHeaderPan];
    return header;
}

// 与点击遮罩相同，下滑只在手机端隐藏当前图片。
- (void)dragWatchHeader:(UIPanGestureRecognizer *)pan {
    if (pan.state != UIGestureRecognizerStateEnded || self.overlay != self.watchPanel) return;
    CGPoint movement = [pan translationInView:self.view];
    if (movement.y >= 48 && movement.y > fabs(movement.x)) [self hideWatchPreview:nil];
}

// 水平操作等宽，纵向只排列可见控件。
- (UIStackView *)stack:(NSArray<UIView *> *)views horizontal:(BOOL)horizontal {
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:views];
    stack.axis = horizontal ? UILayoutConstraintAxisHorizontal : UILayoutConstraintAxisVertical;
    stack.spacing = 12;
    if (horizontal) stack.distribution = UIStackViewDistributionFillEqually;
    return stack;
}

// 与原型一样优先展示完整弹窗。横屏等高度不足时允许上下滚动，不挤压图片和操作按钮。
- (UIScrollView *)watchSheetForPanel:(UIStackView *)panel {
    UIScrollView *sheet = UIScrollView.new;
    sheet.accessibilityIdentifier = @"AIWatchFace.watchSheet";
    sheet.backgroundColor = UIColor.whiteColor;
    sheet.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    sheet.delaysContentTouches = NO;
    [sheet.panGestureRecognizer requireGestureRecognizerToFail:self.watchHeaderPan];
    [sheet addSubview:panel];
    UILayoutGuide *content = sheet.contentLayoutGuide;
    NSLayoutConstraint *fit = [sheet.heightAnchor constraintEqualToAnchor:panel.heightAnchor];
    fit.priority = UILayoutPriorityDefaultLow - 1;
    [NSLayoutConstraint activateConstraints:@[
        [panel.topAnchor constraintEqualToAnchor:content.topAnchor],
        [panel.bottomAnchor constraintEqualToAnchor:content.bottomAnchor],
        [panel.leadingAnchor constraintEqualToAnchor:content.leadingAnchor],
        [panel.trailingAnchor constraintEqualToAnchor:content.trailingAnchor],
        [panel.widthAnchor constraintEqualToAnchor:sheet.frameLayoutGuide.widthAnchor],
        [sheet.heightAnchor constraintLessThanOrEqualToAnchor:panel.heightAnchor], fit
    ]];
    return sheet;
}

// 手机弹层在本页显示，不增加新的导航层级，也不向手表发送关闭命令。
- (void)showOverlay:(UIStackView *)panel {
    if (self.overlay == panel) return;
    [self closeOverlay];
    [self.view endEditing:YES];
    UIControl *shade = UIControl.new;
    shade.backgroundColor = [UIColor colorWithRed:.07 green:.10 blue:.05 alpha:.35];
    [shade addTarget:self action:@selector(closeBackground) forControlEvents:UIControlEventTouchUpInside];
    self.backdrop = shade;
    shade.accessibilityViewIsModal = YES;
    shade.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:shade];
    BOOL fromWatch = panel == self.watchPanel;
    if (fromWatch) shade.accessibilityIdentifier = @"AIWatchFace.watchBackdrop";
    if (fromWatch && !UIAccessibilityIsReduceTransparencyEnabled()) {
        // 弱化用户原先所在的页面，点击空白区域仍由遮罩响应。
        UIVisualEffectView *blur = [[UIVisualEffectView alloc] initWithEffect:
            [UIBlurEffect effectWithStyle:UIBlurEffectStyleSystemUltraThinMaterialLight]];
        blur.frame = shade.bounds;
        blur.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        blur.userInteractionEnabled = NO;
        blur.alpha = 0.4;
        [shade addSubview:blur];
    }
    self.overlay = panel;
    panel.hidden = NO;
    panel.translatesAutoresizingMaskIntoConstraints = NO;
    panel.backgroundColor = UIColor.whiteColor;
    UIView *sheet = fromWatch ? [self watchSheetForPanel:panel] : panel;
    sheet.translatesAutoresizingMaskIntoConstraints = NO;
    sheet.layer.cornerRadius = fromWatch ? 32 : 28;
    sheet.layer.maskedCorners = kCALayerMinXMinYCorner | kCALayerMaxXMinYCorner;
    [shade addSubview:sheet];
    panel.layoutMarginsRelativeArrangement = YES;
    panel.insetsLayoutMarginsFromSafeArea = NO;
    panel.layoutMargins = fromWatch ? UIEdgeInsetsMake(10, 22, 36, 22) :
        UIEdgeInsetsMake(24, 22, MAX(24, self.view.safeAreaInsets.bottom), 22);
    panel.accessibilityViewIsModal = YES;
    [NSLayoutConstraint activateConstraints:@[
        [shade.topAnchor constraintEqualToAnchor:self.view.topAnchor],
        [shade.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
        [shade.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
        [shade.bottomAnchor constraintEqualToAnchor:self.view.bottomAnchor],
        [sheet.topAnchor constraintGreaterThanOrEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor],
        fromWatch ? [sheet.bottomAnchor constraintEqualToAnchor:shade.bottomAnchor] :
            [sheet.bottomAnchor constraintEqualToAnchor:self.view.keyboardLayoutGuide.topAnchor
                                              constant:self.view.safeAreaInsets.bottom],
        [sheet.centerXAnchor constraintEqualToAnchor:shade.centerXAnchor]
    ]];
    NSLayoutConstraint *fill = [sheet.widthAnchor constraintEqualToAnchor:shade.widthAnchor];
    if (fromWatch) {
        fill.priority = 999;
        [sheet.widthAnchor constraintLessThanOrEqualToConstant:480].active = YES;
        [sheet.heightAnchor constraintLessThanOrEqualToAnchor:shade.heightAnchor multiplier:.96].active = YES;
    }
    fill.active = YES;
    if (!UIAccessibilityIsReduceMotionEnabled()) {
        shade.alpha = 0;
        sheet.transform = CGAffineTransformMakeTranslation(0, 30);
        [UIView animateWithDuration:.22 animations:^{
            sheet.transform = CGAffineTransformIdentity;
            shade.alpha = 1;
        }];
    }
}

// 点击遮罩时按浮层类型隐藏预览、取消录音或关闭浮层。
- (void)closeBackground {
    if (self.overlay == self.watchPanel) [self hideWatchPreview:nil];
    else if (self.recordingTimer || self.speechTaskID) [self abandonCreation:nil];
    else [self closeOverlay];
}

// 移除浮层和遮罩，停止录音计时并释放临时控件。
- (void)closeOverlay {
    [self.recordingTimer invalidate];
    self.recordingTimer = nil;
    self.recordingLabel = nil;
    self.recordingHint = nil;
    self.transcript = nil;
    self.expanded = nil;
    self.finishButton = nil;
    [self.overlay removeFromSuperview];
    self.overlay = nil;
    [self.backdrop removeFromSuperview];
    self.backdrop = nil;
}

// 放大和实时预览使用同一编辑状态，不把时间图写回背景。
- (void)expandPreview {
    if (self.overlay || !self.appActive) return;
    TSDialPreviewView *view = [[TSDialPreviewView alloc] initWithFrame:CGRectZero];
    view.aiWatchFaceMode = YES;
    view.enlarged = YES;
    [self configurePreview:view];
    NSLayoutConstraint *height = [view.heightAnchor constraintEqualToConstant:265];
    height.priority = UILayoutPriorityDefaultHigh;
    height.active = YES;
    UIButton *done = [self button:@"完成" primary:YES action:@selector(closeOverlay)];
    done.accessibilityIdentifier = @"AIWatchFace.closeOverlay";
    UILabel *detail = [self label:nil title:NO];
    TSPeripheralScreen *screen = self.draftScreen ?: self.layoutPeripheral.screenInfo;
    NSString *size = [NSString stringWithFormat:@"%.0f × %.0f", screen.screenSize.width, screen.screenSize.height];
    NSDictionary *names = @{@(eTSDialTimePositionTop):@"上方", @(eTSDialTimePositionBottom):@"下方",
                             @(eTSDialTimePositionLeft):@"左侧", @(eTSDialTimePositionRight):@"右侧"};
    NSString *position = names[@(self.localDraft ? self.editorState.timePosition : eTSDialTimePositionTop)];
    detail.text = self.layoutConstraint ? [size stringByAppendingFormat:@"　·　时间位于%@", position] : size;
    [self showOverlay:[self stack:@[[self label:@"表盘预览" title:YES], view, detail, done] horizontal:NO]];
    self.expanded = view;
}

// 使用说明只展示真实可用的操作。
- (void)showHelp {
    if (self.overlay || !self.installPanel.hidden) return;
    [self showOverlay:[self stack:@[
        [self label:@"使用说明" title:YES],
        [self label:@"输入文字、点击麦克风或从相册选图。图片生成后，可调整构图和设备支持的时间位置。" title:NO],
        [self label:@"手表生成图片时，手机会自动显示预览。关闭预览不会取消手表上的操作。" title:NO],
        [self button:@"知道了" primary:YES action:@selector(closeOverlay)]] horizontal:NO]];
}

// 建立录音面板，等待 SDK 确认麦克风已经开始采音。
- (void)showRecording {
    UILabel *status = [self label:nil title:YES];
    UILabel *hint = [self label:@"请说出你想要的画面" title:NO];
    UIImageView *sound = [[UIImageView alloc] initWithImage:[UIImage systemImageNamed:@"waveform"
        withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:38]]];
    sound.tintColor = [TSDialEditorAppearance color:0xF16D43];
    sound.contentMode = UIViewContentModeCenter;
    UIButton *finish = [self button:@"结束录音" primary:YES action:@selector(finishRecording:)];
    finish.accessibilityIdentifier = @"AIWatchFace.finishRecording";
    [self showOverlay:[self stack:@[sound, status, hint,
        [self stack:@[[self button:@"取消" primary:NO action:@selector(abandonCreation:)], finish] horizontal:YES]] horizontal:NO]];
    self.finishButton = finish;
    self.recordingLabel = status;
    self.recordingHint = hint;
    self.recordedDuration = 0;
    [self updateRecordingState:TSAIASRMicrophoneStateConnecting];
}

// 仅累计实际采音时间，恢复后从上一次时长继续。
- (void)refreshRecordingDuration {
    NSTimeInterval elapsed = self.recordedDuration + (NSProcessInfo.processInfo.systemUptime - self.recordingStart);
    NSInteger seconds = MAX(0, (NSInteger)elapsed);
    self.recordingLabel.text = [NSString stringWithFormat:@"正在听…  %02ld:%02ld",
        (long)(seconds / 60), (long)(seconds % 60)];
}

// 连接、恢复及识别期间不显示正在采音，自动结束与手动结束共用识别状态。
- (void)updateRecordingState:(TSAIASRMicrophoneState)state {
    if (!self.recordingLabel || self.finishingSpeech) return;
    BOOL ready = state == TSAIASRMicrophoneStateReady;
    self.recordingHint.hidden = !ready;
    self.finishButton.enabled = ready;
    if (!ready && self.recordingTimer) {
        self.recordedDuration += NSProcessInfo.processInfo.systemUptime - self.recordingStart;
        [self.recordingTimer invalidate];
        self.recordingTimer = nil;
    }
    switch (state) {
        case TSAIASRMicrophoneStateConnecting:
            self.recordingLabel.text = @"正在连接麦克风…";
            break;
        case TSAIASRMicrophoneStateReady: {
            if (self.recordingTimer) return;
            self.recordingStart = NSProcessInfo.processInfo.systemUptime;
            [self refreshRecordingDuration];
            __weak typeof(self) weakSelf = self;
            self.recordingTimer = [NSTimer scheduledTimerWithTimeInterval:1 repeats:YES block:^(NSTimer *timer) {
                [weakSelf refreshRecordingDuration];
            }];
            break;
        }
        case TSAIASRMicrophoneStateRecovering:
            self.recordingLabel.text = @"正在恢复录音…";
            break;
        case TSAIASRMicrophoneStateRecognizing:
            self.finishingSpeech = YES;
            self.recordingLabel.text = @"正在识别…";
            break;
    }
    self.editorStatus.text = ready ? self.recordingHint.text : self.recordingLabel.text;
}

// 先给用户核对识别结果，确认后才真正发起生图。
- (void)confirmTranscript:(NSString *)text {
    UITextView *field = UITextView.new;
    field.backgroundColor = [TSDialEditorAppearance color:0xF7F8F4];
    field.layer.cornerRadius = 14;
    field.textContainerInset = UIEdgeInsetsMake(12, 10, 12, 10);
    field.font = [UIFont systemFontOfSize:16];
    field.text = text;
    field.accessibilityIdentifier = @"AIWatchFace.transcript";
    NSLayoutConstraint *height = [field.heightAnchor constraintEqualToConstant:96];
    height.priority = UILayoutPriorityDefaultHigh;
    height.active = YES;
    [self showOverlay:[self stack:@[[self label:@"确认语音描述" title:YES], [self label:@"可以修改文字，再生成图片。" title:NO],
        field, [self stack:@[[self button:@"取消" primary:NO action:@selector(closeOverlay)],
        [self button:@"生成图片" primary:YES action:@selector(useTranscript)]] horizontal:YES]] horizontal:NO]];
    self.transcript = field;
    // 软键盘升起时为两个操作保留间距。
    UIEdgeInsets margins = self.overlay.layoutMargins;
    margins.bottom = MAX(margins.bottom, self.view.safeAreaInsets.bottom + 12);
    self.overlay.layoutMargins = margins;
}

// 将核对后的语音文本填入描述框，当前允许生成时立即提交。
- (void)useTranscript {
    self.promptField.text = self.transcript.text;
    [self closeOverlay];
    if (!self.generateButton.enabled) {
        self.editorStatus.text = @"已保留描述，手表任务结束后可继续生成。";
        return;
    }
    [self generateFromText:nil];
}

// 按标题或正文样式创建居中的多行标签。
- (UILabel *)label:(NSString *)text title:(BOOL)title {
    UILabel *label = [TSDialEditorAppearance label:text ?: @"" size:title ? 21 : 14 color:title ? 0x252823 : 0x647757];
    if (title) label.font = [UIFont systemFontOfSize:21 weight:UIFontWeightSemibold];
    label.numberOfLines = 0;
    label.textAlignment = NSTextAlignmentCenter;
    return label;
}

// 创建主操作或次操作按钮并绑定点击事件。
- (UIButton *)button:(NSString *)title primary:(BOOL)primary action:(SEL)action {
    UIButtonConfiguration *style = UIButtonConfiguration.filledButtonConfiguration;
    style.baseBackgroundColor = [TSDialEditorAppearance color:primary ? 0xF16D43 : 0xF5F6F0];
    style.baseForegroundColor = primary ? UIColor.whiteColor : [TSDialEditorAppearance color:0x303C2B];
    style.cornerStyle = UIButtonConfigurationCornerStyleFixed;
    style.background.cornerRadius = 15;
    style.contentInsets = NSDirectionalEdgeInsetsMake(10, 6, 10, 6);
    style.attributedTitle = [[NSAttributedString alloc] initWithString:title
        attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:15 weight:UIFontWeightSemibold]}];
    UIButton *button = [UIButton buttonWithConfiguration:style primaryAction:nil];
    button.titleLabel.adjustsFontSizeToFitWidth = YES;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    NSLayoutConstraint *height = [button.heightAnchor constraintGreaterThanOrEqualToConstant:48];
    height.priority = UILayoutPriorityDefaultHigh;
    height.active = YES;
    return button;
}

#pragma mark - 私有方法 - 手表来图

// 原图始终来自 SDK。预览 JPEG 已按缩略图圆角裁过，外层按其圆角裁去黑色边缘。
- (TSDialEditorState *)showWatchImage:(UIImage *)image inView:(TSDialPreviewView *)preview
                               screen:(TSPeripheralScreen *)screen position:(TSDialTimePosition)position {
    TSPeripheralScreen *canvas = TSPeripheralScreen.new;
    BOOL validSize = screen.screenSize.width > 0 && screen.screenSize.height > 0;
    canvas.screenSize = validSize ? screen.screenSize : image.size;
    canvas.shape = screen.shape;
    canvas.screenBorderRadius = screen.screenBorderRadius;
    if (screen.dialPreviewSize.width > 0 && screen.dialPreviewBorderRadius > 0 &&
        CGSizeEqualToSize(image.size, screen.dialPreviewSize)) {
        canvas.screenBorderRadius = screen.dialPreviewBorderRadius * canvas.screenSize.width / screen.dialPreviewSize.width;
    }
    if (preview.enlarged) {
        canvas.screenBorderRadius = MAX(canvas.screenBorderRadius, MIN(canvas.screenSize.width, canvas.screenSize.height) * .135);
        CGFloat ratio = canvas.screenSize.width > 0 && canvas.screenSize.height > 0 ?
            canvas.screenSize.height / canvas.screenSize.width : 1;
        if (!self.watchPreviewHeight || fabs(self.watchPreviewHeight.multiplier - ratio) > .0001) {
            self.watchPreviewHeight.active = NO;
            self.watchPreviewHeight = [preview.heightAnchor constraintEqualToAnchor:preview.widthAnchor multiplier:ratio];
            self.watchPreviewHeight.priority = UILayoutPriorityDefaultHigh;
            self.watchPreviewHeight.active = YES;
        }
    }
    if (!self.layoutConstraint || !self.timeImage ||
        !CGSizeEqualToSize(canvas.screenSize, self.layoutConstraint.screenSize)) {
        [preview configureWithInstalledImage:image screen:canvas];
        return nil;
    }
    TSDialEditorState *state = [TSDialEditorState aiWatchFaceState];
    state.images = @[@{@"name": @"手表预览", @"image": image}];
    state.screenSize = canvas.screenSize;
    state.timePosition = position;
    [preview configureWithState:state screen:canvas constraint:self.layoutConstraint timeImage:self.timeImage];
    return state;
}

// 位置选择取决于模板；手机能否确认只决定下一步能否提交。
- (void)updateWatchPanelForSnapshot:(TSAIWatchFaceSnapshot *)snapshot screen:(TSPeripheralScreen *)screen {
    if (!self.watchPreview || !snapshot.previewImage) return;
    TSDialTimePosition position = self.canConfirmWatchImage ?
        [self.coordinator watchPositionForSnapshot:snapshot] : self.previewOnlyPosition;
    TSDialEditorState *state = [self showWatchImage:snapshot.previewImage inView:self.watchPreview
                                            screen:screen position:position];
    BOOL selectable = state && self.layoutConstraint.positions.count > 1;
    self.watchPositions.hidden = !selectable;
    self.watchRetry.hidden = !self.layoutFailed;
    if (selectable) {
        [self.watchPositions configureWithState:state constraint:self.layoutConstraint];
        self.watchHint.text = self.canConfirmWatchImage ?
            @"在手表上安装时，时间固定在上方。" :
            @"仅可预览位置，手表安装时仍显示在上方。";
    } else if (self.layoutRequest) {
        self.watchHint.text = @"正在加载时间位置选项…";
    } else if (self.layoutFailed) {
        self.watchHint.text = @"时间样式加载失败，请重试或使用默认位置安装。";
    } else if (!self.canConfirmWatchImage) {
        self.watchHint.text = @"请在手表上安装。关闭手机预览不影响手表操作。";
    } else {
        self.watchHint.text = @"关闭手机预览后，仍可在手表上安装。";
    }
    __weak typeof(self) weakSelf = self;
    self.watchPositions.onPositionSelected = ^(NSInteger requested) {
        __strong typeof(weakSelf) page = weakSelf;
        if (!page || !page.watchPositions.userInteractionEnabled || page.watchPositions.hidden ||
            page.displayedSnapshot != snapshot || page.overlay != page.watchPanel) return;
        for (TSCustomDialPositionOption *option in page.layoutConstraint.positions) {
            if (requested < 0 || (NSUInteger)requested != option.position) continue;
            if (!page.canConfirmWatchImage) {
                page.previewOnlyPosition = option.position;
                [page updateWatchPanelForSnapshot:snapshot screen:screen];
            } else if ([page.coordinator selectWatchPosition:option.position forSnapshot:snapshot]) {
                [page updateWatchPanelForSnapshot:snapshot screen:screen];
            } else {
                [page.coordinator refresh];
            }
            break;
        }
    };
}

#pragma mark - 私有方法 - 本机时间布局

// 每个有效连接只查询一次，不在每条进度回调里重新下载。
- (void)prepareLayoutForConnection:(TSDeviceConnectionSnapshot *)connection {
    TSPeripheral *peripheral = connection.peripheral;
    if (!peripheral || !self.watchPanel || !self.coordinator.dial || !connection.isReady) return;
    if (peripheral == self.layoutPeripheral && self.layoutGeneration == connection.connectionGeneration) return;
    self.layoutPeripheral = peripheral;
    self.layoutGeneration = connection.connectionGeneration;
    self.layoutRequest = nil;
    self.layoutFailed = NO;
    self.layoutConstraint = nil;
    self.timeImage = nil;
    self.scrollView.retryButton.hidden = YES;
    if (connection.activeSDKType != eTSSDKTypeTPB) return;
    NSString *path = [self.coordinator localTemplatePathForPeripheral:peripheral];
    if (!path.length) return;

    TSAIWatchFaceTimeLayout *request = TSAIWatchFaceTimeLayout.new;
    self.layoutRequest = request;
    __weak typeof(self) weakSelf = self;
    __weak TSAIWatchFaceTimeLayout *weakRequest = request;
    [request loadWithDial:self.coordinator.dial templatePath:path
        completion:^(TSCustomDialStyleConstraint *layout, UIImage *timeImage) {
            __strong typeof(weakSelf) page = weakSelf;
            if (!weakRequest || page.layoutRequest != weakRequest || page.layoutPeripheral != peripheral) return;
            page.layoutRequest = nil;
            [page applyLayout:layout timeImage:timeImage];
            // 重连时，非顶部位置要等布局核对完成后才能提交。
            [page render];
        }];
}

// 预览选择器与模板回调只接受共同支持的四个方向，按语义选择默认顶部。
- (void)applyLayout:(TSCustomDialStyleConstraint *)constraint timeImage:(UIImage *)timeImage {
    TSPeripheralScreen *screen = self.draftScreen ?: self.layoutPeripheral.screenInfo;
    BOOL valid = timeImage && constraint && CGSizeEqualToSize(screen.screenSize, constraint.screenSize);
    BOOL hasTop = NO;
    BOOL hasPosition = NO;
    for (TSCustomDialPositionOption *option in constraint.positions) {
        if (option.position > eTSDialTimePositionRight || CGRectIsEmpty(option.frame) ||
            !CGRectContainsRect((CGRect){CGPointZero, screen.screenSize}, option.frame)) valid = NO;
        hasTop |= option.position == eTSDialTimePositionTop;
        hasPosition |= option.position == self.editorState.timePosition;
    }
    valid = valid && hasTop;
    self.layoutFailed = !valid;
    self.layoutConstraint = valid ? constraint : nil;
    self.timeImage = valid ? timeImage : nil;
    if (!valid || !hasPosition) self.editorState.timePosition = eTSDialTimePositionTop;
    self.scrollView.retryButton.hidden = valid || !self.localDraft;
    [self updatePreview];
    [self.scrollView setNeedsLayout];
}

// 重试只刷新时间配置，不重发安装或生图命令。
- (void)retryLayout {
    self.layoutPeripheral = nil;
    [self render];
}

// 应用模板支持的时间位置并刷新预览。
- (void)selectPosition:(NSInteger)position {
    if (!self.cropButton.enabled || !self.localDraft || self.submission || self.overlay) return;
    for (TSCustomDialPositionOption *option in self.layoutConstraint.positions) {
        if (position >= 0 && option.position == (NSUInteger)position) {
            self.editorState.timePosition = option.position;
            [self updatePreview];
            return;
        }
    }
}

// 编辑器和放大页读取同一份单图配置。无有效样式时仍可直接安装原图。
- (void)configurePreview:(TSDialPreviewView *)preview {
    if (!preview) return;
    TSPeripheralScreen *screen = self.draftScreen ?: self.layoutPeripheral.screenInfo;
    NSDictionary *draft = self.localDraft ?: self.scrollView.inspirations.lastObject;
    if (!draft || !screen) return;
    if (self.layoutConstraint && self.timeImage) {
        TSDialEditorState *state = self.localDraft ? self.editorState : [TSDialEditorState aiWatchFaceState];
        state.screenSize = screen.screenSize;
        state.images = @[draft];
        [preview configureWithState:state screen:screen constraint:self.layoutConstraint timeImage:self.timeImage];
    } else {
        [preview configureWithInstalledImage:draft[@"image"] screen:screen];
    }
}

// 同步刷新时间选择器、当前预览和放大预览。
- (void)updatePreview {
    BOOL selectable = self.localDraft && self.layoutConstraint && self.timeImage;
    self.scrollView.positions.hidden = !selectable;
    if (selectable) [self.scrollView.positions configureWithState:self.editorState constraint:self.layoutConstraint];
    [self configurePreview:self.localDraft ? self.localPreview : self.scrollView.example];
    [self configurePreview:self.expanded];
}

// 画面切换时保留本次裁切和时间选择；首次点击灵感只将提示词交给真实 AI 服务。
- (void)selectMaterialAtIndex:(NSUInteger)index {
    if (!self.generateButton.enabled || index >= self.materials.count) return;
    NSDictionary *record = self.materials[index];
    self.promptField.text = record[@"prompt"];
    if (!self.localDraft) {
        [self generateFromText:nil];
        return;
    }
    self.localDraft = record;
    self.localSessionID = nil;
    self.editorStatus.text = nil;
    [self render];
}

// 草稿记录沿用自定义裁切器格式，保留其他素材的选区。
- (void)replaceDraft:(NSDictionary *)draft {
    NSMutableArray *items = [self.materials mutableCopy];
    NSUInteger index = [items indexOfObjectIdenticalTo:self.localDraft];
    if (items.count && index < items.count) {
        items[index] = draft;
        self.materials = items;
    }
    self.localDraft = draft;
}

// 手机关闭预览后可主动返回同一张手表图，不会自动重弹。
- (void)revealImage {
    if (self.coordinator.snapshot.outcome == TSAIWatchFaceInstallOutcomeUnknown) {
        NSString *session = self.coordinator.snapshot.sessionID;
        UIAlertController *alert = [UIAlertController alertControllerWithTitle:@"请先查看手表"
            message:@"安装结果未能同步。请核对手表上的表盘，避免重复安装。" preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:@"稍后" style:UIAlertActionStyleCancel handler:nil]];
        __weak typeof(self) weakSelf = self;
        [alert addAction:[UIAlertAction actionWithTitle:@"已核对" style:UIAlertActionStyleDefault
            handler:^(UIAlertAction *action) {
                weakSelf.acknowledgedSession = session;
                [weakSelf render];
            }]];
        [self presentViewController:alert animated:YES completion:nil];
        return;
    }
    if (self.coordinator.snapshot.state != TSAIWatchFaceStateWaitingForConfirmation) return;
    self.coordinator.hiddenImageID = nil;
    [self render];
}

// 记录已查看的成功会话并清空安装预览。
- (void)finishInstall {
    self.completedSession = self.coordinator.snapshot.sessionID;
    self.presentedSession = nil;
    [self.installPreview configureWithInstalledImage:nil screen:nil];
    [self render];
}

// 安装中重进页面恢复进度。无本次草稿时不拿其他图片冒充正在安装的表盘。
- (void)updateInstallation:(TSAIWatchFaceSnapshot *)current screen:(TSPeripheralScreen *)screen {
    BOOL running = current.state == TSAIWatchFaceStatePreparingDial || current.state == TSAIWatchFaceStateInstalling;
    BOOL complete = current.state == TSAIWatchFaceStateSucceeded &&
        [self.presentedSession isEqualToString:current.sessionID] && ![self.completedSession isEqualToString:current.sessionID];
    if (running && ![self.presentedSession isEqualToString:current.sessionID]) {
        self.presentedSession = current.sessionID;
        self.installPreview.hidden = YES;
        if (self.localDraft && [current.sessionID isEqualToString:self.localSessionID]) {
            [self configurePreview:self.installPreview];
            self.installPreview.hidden = NO;
        } else if (self.displayedSnapshot.previewImage &&
                   [current.sessionID isEqualToString:self.displayedSnapshot.sessionID] &&
                   [current.imageID isEqualToString:self.displayedSnapshot.imageID]) {
            // 以 SDK 认领结果为准。手表按钮获胜时进度页同样恢复时间在上方。
            TSDialTimePosition position = current.source == TSAIWatchFaceSourceApp ?
                [self.coordinator watchPositionForSnapshot:current] : eTSDialTimePositionTop;
            [self showWatchImage:self.displayedSnapshot.previewImage inView:self.installPreview
                          screen:screen position:position];
            self.installPreview.hidden = NO;
        }
        [self.viewIfLoaded endEditing:YES];
    }
    if (!running && !complete && self.presentedSession) {
        self.presentedSession = nil;
        [self.installPreview configureWithInstalledImage:nil screen:nil];
    }
    self.installPanel.hidden = !(running || complete);
    self.scrollView.superview.hidden = running || complete;
    self.doneButton.hidden = self.successMark.hidden = !complete;
    self.title = running || complete ? @"安装表盘" : @"AI 表盘";
    self.navigationItem.rightBarButtonItem.enabled = !running && !complete;
    if (complete) {
        UIButtonConfiguration *config = self.doneButton.configuration;
        config.attributedTitle = [[NSAttributedString alloc] initWithString:self.localDraft ? @"继续编辑手机草稿" : @"完成"
            attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:15 weight:UIFontWeightSemibold]}];
        self.doneButton.configuration = config;
    }
    self.installTitle.text = complete ? @"表盘已安装" : current.state == TSAIWatchFaceStatePreparingDial
        ? @"正在制作表盘" : current.progress.integerValue == 100 ? @"正在确认安装结果" : @"正在安装";
    self.installDetail.text = complete ? (self.localDraft ? @"手机草稿已保留，可以继续编辑。" : @"手表已切换到新表盘。")
        : @"请保持蓝牙连接，等待手表确认。";
    self.installPercent.hidden = self.progressView.hidden = current.state != TSAIWatchFaceStateInstalling || !current.progress;
    self.installPercent.text = current.progress ? [NSString stringWithFormat:@"%@%%", current.progress] : nil;
    self.progressView.progress = current.progress.floatValue / 100.0;
}

#pragma mark - 私有方法 - 设备状态

// 前后台只恢复快照，倒计时以 SDK 给出的原期限为准。
- (void)refreshDisplay:(NSNotification *)notification {
    self.appActive = UIApplication.sharedApplication.applicationState == UIApplicationStateActive;
    if (self.pageVisible && self.appActive) [self.coordinator refresh];
    [self render];
    if (self.appActive && self.awaitingRecordingActivation) {
        [self handleRecordingPermission:[TSAIKit microphonePermissionStatus] request:self.speechRequest];
    }
}

// 应用失去活动状态时暂停前台展示并刷新页面。
- (void)pauseDisplay:(NSNotification *)notification {
    self.appActive = NO;
    [self render];
}

// 普通断连保留本地图片；换绑时连同正在执行的旧任务一起移除。
- (void)snapshotChanged:(NSNotification *)notification {
    BOOL changed = self.bindingGeneration != self.coordinator.bindingGeneration;
    if (changed || !self.coordinator.dial) {
        [self invalidateCrop];
        [self closeOverlay];
        self.layoutRequest = nil;
        self.layoutPeripheral = nil;
        self.layoutConstraint = nil;
        self.timeImage = nil;
        self.layoutFailed = NO;
        self.bindingGeneration = self.coordinator.bindingGeneration;
        self.confirmingImageID = nil;
        self.submission = nil;
        self.editorStatus.text = nil;
        self.commandStatus.text = nil;
        if (changed) {
            self.acknowledgedSession = nil;
            self.completedSession = nil;
            self.reconnecting = NO;
            [self clearLocalDraft];
            self.localSessionID = nil;
            self.promptField.text = nil;
            [self.picker dismissViewControllerAnimated:NO completion:nil];
            self.picker = nil;
        }
        [self discardCreation];
    }
    [self render];
}

// 不抢占宿主的连接状态监听。
- (void)reconnect {
    if (self.reconnecting) return;
    self.reconnecting = YES;
    [self render];
    __weak typeof(self) weakSelf = self;
    NSUInteger generation = self.bindingGeneration;
    [TSDeviceCoordinator.sharedInstance reconnectWithCompletion:^(BOOL success, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (generation != weakSelf.bindingGeneration) return;
            weakSelf.reconnecting = NO;
            [weakSelf render];
            if (!success && !weakSelf.coordinator.dial) weakSelf.deviceStatus.text = @"重连失败，请检查蓝牙和手表";
        });
    }];
}

// 当前图和手机草稿分别显示，安装期间不再提交。
- (void)render {
    [self renderWithConnection:TSDeviceCoordinator.sharedInstance.snapshot];
}

// 手表发起的预览独立于手机传图，只有后者需要自定义表盘能力。
- (BOOL)supportsLocalInstallation {
    id<TSPeripheralDialInterface> dial = self.coordinator.dial;
    return [dial respondsToSelector:@selector(installAIWatchFaceWithImage:options:completion:)] &&
        dial.dialCapability.supportsCustom;
}

// 单次渲染固定同一份连接信息，避免就绪状态和屏幕来自不同设备。
- (void)renderWithConnection:(TSDeviceConnectionSnapshot *)connection {
    TSAIWatchFaceSnapshot *current = self.coordinator.snapshot;
    BOOL ready = self.coordinator.dial && connection.isReady;
    BOOL show = ready && self.pageVisible && self.appActive &&
        current.state == TSAIWatchFaceStateWaitingForConfirmation &&
        current.previewImage && current.imageID.length && current.sessionID.length &&
        ![current.imageID isEqualToString:self.coordinator.hiddenImageID];
    BOOL newImage = show && (![current.imageID isEqualToString:self.displayedImageID] ||
                             ![current.sessionID isEqualToString:self.displayedSnapshot.sessionID]);
    if (newImage || !show) {
        self.previewOnlyPosition = eTSDialTimePositionTop;
        // 手指尚未抬起就换图时，旧按钮的操作不能落到新图上。
        [self.nextButton cancelTrackingWithEvent:nil];
        [self.hideButton cancelTrackingWithEvent:nil];
        self.watchHeaderPan.enabled = NO;
        self.watchHeaderPan.enabled = show;
        self.commandStatus.text = nil;
    }
    BOOL busyInstall = current.state == TSAIWatchFaceStatePreparingDial || current.state == TSAIWatchFaceStateInstalling;
    BOOL incoming = current.state == TSAIWatchFaceStateWaitingForConfirmation;
    BOOL idle = current && (current.state == TSAIWatchFaceStateIdle ||
        current.state == TSAIWatchFaceStateSucceeded || current.state == TSAIWatchFaceStateFailed ||
        current.state == TSAIWatchFaceStateRejected || current.state == TSAIWatchFaceStateCancelled);
    BOOL unknown = current.outcome == TSAIWatchFaceInstallOutcomeUnknown &&
        ![self.acknowledgedSession isEqualToString:current.sessionID];
    if ((busyInstall || show) && self.speechRequest && self.speechRequest == self.creationRequest) {
        [self abandonCreation:nil];
        return;
    }
    if ((busyInstall || show) && self.overlay && self.overlay != self.watchPanel) {
        if (self.transcript) self.promptField.text = self.transcript.text;
        [self closeOverlay];
    }
    // 成功页必须按本次终态清理后的真实草稿决定是否能继续编辑。
    if (!self.watchPreviewOnly) {
        [self updateSubmittedDraft:current];
        [self updateInstallation:current screen:connection.peripheral.screenInfo];
    }
    self.displayedImageID = show ? current.imageID : nil;
    self.watchPanel.hidden = !show;
    self.displayedSnapshot = show ? current : nil;
    self.canConfirmWatchImage = show && current.canConfirm &&
        [self.coordinator.dial respondsToSelector:@selector(confirmAIWatchFaceWithImageID:completion:)];
    self.nextButton.hidden = !show;
    if (show && self.overlay != self.watchPanel) {
        [self showOverlay:self.watchPanel];
    } else if (!show && self.overlay && self.overlay == self.watchPanel) {
        [self closeOverlay];
    }
    self.commandStatus.hidden = !self.commandStatus.text.length;
    [self updateCountdown];
    if (self.watchPreviewOnly) {
        if (show) [self prepareLayoutForConnection:connection];
        [self renderWatchImage:show snapshot:current screen:connection.peripheral.screenInfo];
        return;
    }
    self.reconnectButton.hidden = connection.isReady || !connection.hasBinding;
    self.reconnectButton.enabled = !self.reconnecting && !connection.isTransitioning;
    self.revealButton.hidden = !ready || !(unknown || (incoming && !show && current.previewImage));
    self.deviceStatus.text = current ? [self statusForSnapshot:current] :
        (self.coordinator.unavailableMessage ?: @"正在读取表盘状态…");
    if (!ready && current.state == TSAIWatchFaceStateFailed && current.error.code != TSAIWatchFaceErrorDisconnected) {
        self.deviceStatus.text = [@"手表已断开 · " stringByAppendingString:self.deviceStatus.text];
    }
    BOOL unsupported = ready && idle && !unknown && ![self supportsLocalInstallation];
    BOOL editable = ready && idle && !self.submission && !self.creationRequest && !unknown && !unsupported;
    self.promptField.enabled = self.generateButton.enabled = self.photoButton.enabled = self.recordButton.enabled = editable;
    TSPeripheralScreen *screen = ready ? connection.peripheral.screenInfo : nil;
    BOOL canvasReady = [self prepareDraftScreen:screen];
    [self.scrollView updateDrafts:self.materials selected:self.localDraft editable:editable busy:self.creationRequest != nil];
    BOOL missingScreen = ready && self.localDraft && !canvasReady && idle;
    if (missingScreen) self.deviceStatus.text = @"暂时无法读取手表屏幕尺寸，请重新连接";
    self.banner.hidden = ready && !missingScreen && !unknown &&
        (idle || busyInstall || show) && current.state != TSAIWatchFaceStateFailed &&
        !(current.state == TSAIWatchFaceStateSucceeded && !self.completedSession && !self.localDraft);
    if (current.state == TSAIWatchFaceStateFailed && [self.localSessionID isEqualToString:current.sessionID] &&
        ready && !unknown && self.editorStatus.text.length) self.banner.hidden = YES;
    if (unsupported) {
        self.deviceStatus.text = @"当前手表无法从手机安装自定义表盘";
        self.banner.hidden = NO;
    }
    // 自动弹出时可能从未经过空闲态。等待确认时也要初始化背景、屏幕比例及时间图层。
    if (ready && (idle || incoming) && !unsupported && !missingScreen && !self.submission) {
        [self prepareLayoutForConnection:connection];
    }
    [self renderWatchImage:show snapshot:current screen:screen];
    self.scrollView.retryButton.hidden = !self.localDraft || !self.layoutFailed;
    [self updatePreview];
    self.localPreview.hidden = !self.draftScreen || !self.appActive;
    self.scrollView.example.hidden = self.localDraft != nil || !self.appActive;
    self.footer.hidden = !self.localDraft || busyInstall;
    BOOL canUseDraft = editable && canvasReady && self.pageVisible && self.appActive && !self.cropController;
    self.cropButton.enabled = canUseDraft;
    self.installButton.enabled = canUseDraft && (!self.layoutRequest || self.editorState.timePosition == eTSDialTimePositionTop);
    self.scrollView.retryButton.enabled = canUseDraft;
    self.scrollView.positions.userInteractionEnabled = canUseDraft;
}

// 两种入口用同一份快照更新弹窗，离开预览时及时释放旧图及其点击回调。
- (void)renderWatchImage:(BOOL)visible snapshot:(TSAIWatchFaceSnapshot *)snapshot screen:(TSPeripheralScreen *)screen {
    if (visible) {
        [self updateWatchPanelForSnapshot:snapshot screen:screen];
    } else if (self.watchPositions.onPositionSelected) {
        self.watchPositions.onPositionSelected = nil;
        [self.watchPreview configureWithInstalledImage:nil screen:nil];
    }
}

// 仅同一手机草稿确认安装成功后释放原图。失败保留原图，不自动重试。
- (void)updateSubmittedDraft:(TSAIWatchFaceSnapshot *)current {
    if (![self.localSessionID isEqualToString:current.sessionID] || !self.localDraft) return;
    // 受理先于首份制表快照，收到本轮快照前不能按上一轮空闲状态开放安装。
    self.submission = nil;
    if (current.outcome == TSAIWatchFaceInstallOutcomeSucceeded) {
        [self clearLocalDraft];
        self.editorStatus.text = nil;
    } else if (!self.creationRequest && current.state == TSAIWatchFaceStateFailed) {
        self.editorStatus.text = [TSAIWatchFaceVC failureMessageForSnapshot:current];
    } else if (!self.creationRequest && (current.state == TSAIWatchFaceStateRejected ||
                                        current.state == TSAIWatchFaceStateCancelled)) {
        self.editorStatus.text = @"本次安装已停止，图片已保留";
    }
}

// 在本机隐藏当前手表预览并关闭页面。
- (void)closePage {
    // 左上角关闭和预览里的本地关闭遵循同一规则。
    if (self.displayedImageID.length) self.coordinator.hiddenImageID = self.displayedImageID;
    [self dismissViewControllerAnimated:YES completion:nil];
}

// 倒计时只负责临时禁用操作，零秒不代表手表安装失败。
- (void)updateCountdown {
    TSAIWatchFaceSnapshot *current = self.coordinator.snapshot;
    BOOL visible = !self.watchPanel.hidden && self.pageVisible && self.appActive &&
        self.coordinator.dial != nil && current.state == TSAIWatchFaceStateWaitingForConfirmation;
    NSDate *deadline = visible && [current respondsToSelector:@selector(confirmationDeadline)]
        ? current.confirmationDeadline : nil;
    NSTimeInterval remaining = deadline.timeIntervalSinceNow;
    BOOL expired = deadline && remaining <= 0;
    BOOL canPreview = visible && !expired && ![current.imageID isEqualToString:self.confirmingImageID];
    self.nextButton.enabled = canPreview && self.canConfirmWatchImage && current.canConfirm;
    self.watchPositions.userInteractionEnabled = self.watchRetry.enabled = canPreview;
    self.watchPositions.alpha = canPreview ? 1 : .5;
    self.countdownLabel.hidden = !deadline;
    if (!deadline || expired) {
        [self.countdownTimer invalidate];
        self.countdownTimer = nil;
        self.countdownLabel.text = expired ? NSLocalizedString(@"等待设备结果", nil) : nil;
        return;
    }
    self.countdownLabel.text = [NSString localizedStringWithFormat:
        NSLocalizedString(@"剩余 %ld 秒", @"表盘确认倒计时"), (long)ceil(remaining)];
    if (self.countdownTimer) return;
    __weak typeof(self) weakSelf = self;
    self.countdownTimer = [NSTimer timerWithTimeInterval:0.5 repeats:YES block:^(NSTimer *timer) {
        [weakSelf updateCountdown];
    }];
    [NSRunLoop.mainRunLoop addTimer:self.countdownTimer forMode:NSRunLoopCommonModes];
}

// 关闭只影响当前图，不给手表发送拒绝命令。
- (IBAction)hideWatchPreview:(id)sender {
    if (!self.displayedImageID.length) return;
    self.coordinator.hiddenImageID = self.displayedImageID;
    [self render];
    if (self.watchPreviewOnly || (self.navigationController.presentingViewController &&
        self.navigationController.viewControllers.firstObject == self)) [self closePage];
}

// 重新校验确认期限和图片标识后提交手表预览确认请求。
- (IBAction)confirmWatchPreview:(id)sender {
    // 在两次计时刷新之间点击，也要按此刻的期限检查。
    [self updateCountdown];
    if (self.watchPanel.hidden || !self.nextButton.enabled) return;
    NSString *imageID = self.displayedImageID;
    NSString *sessionID = self.coordinator.snapshot.sessionID;
    if (!imageID.length || !sessionID.length || ![sessionID isEqualToString:self.displayedSnapshot.sessionID] ||
        ![imageID isEqualToString:self.coordinator.snapshot.imageID]) return;
    self.confirmingImageID = imageID;
    self.commandStatus.text = @"";
    [self render];

    __weak typeof(self) weakSelf = self;
    [self.coordinator.dial confirmAIWatchFaceWithImageID:imageID completion:^(BOOL accepted, NSError *error) {
        __strong typeof(weakSelf) page = weakSelf;
        if (![page.confirmingImageID isEqualToString:imageID]) return;
        page.confirmingImageID = nil;
        if (!accepted && page.coordinator.snapshot.state == TSAIWatchFaceStateWaitingForConfirmation &&
            [page.coordinator.snapshot.sessionID isEqualToString:sessionID] &&
            [page.coordinator.snapshot.imageID isEqualToString:imageID] && !page.watchPanel.hidden) {
            page.commandStatus.text = [TSAIWatchFaceVC messageForError:error
                fallback:NSLocalizedString(@"暂时无法确认，请查看手表", nil)];
        }
        [page render];
    }];
}

// 根据快照状态和确认来源生成当前任务的提示文案。
- (NSString *)statusForSnapshot:(TSAIWatchFaceSnapshot *)current {
    switch (current.state) {
        case TSAIWatchFaceStateIdle: return @"在手表上发起 AI 表盘，预览会自动显示。";
        case TSAIWatchFaceStateReceivingAudio: return @"正在接收语音";
        case TSAIWatchFaceStateRecognizing: return @"正在识别或等待手表请求图片";
        case TSAIWatchFaceStateGenerating: return @"正在生图或发送预览";
        case TSAIWatchFaceStateWaitingForConfirmation:
            if ([current.imageID isEqualToString:self.coordinator.hiddenImageID]) return @"手机预览已关闭，请在手表上选择";
            return self.canConfirmWatchImage ? @"在手机或手表上确认安装" : @"请在手表上选择";
        case TSAIWatchFaceStatePreparingDial:
            return current.source == TSAIWatchFaceSourceWatch
                ? @"手表已确认，正在制表" : @"正在制表";
        case TSAIWatchFaceStateInstalling:
            return current.progress
                ? [NSString stringWithFormat:@"正在安装 %@%%", current.progress]
                : @"正在安装";
        case TSAIWatchFaceStateRejected: return @"手表已拒绝图片";
        case TSAIWatchFaceStateCancelled: return @"本轮已取消";
        case TSAIWatchFaceStateSucceeded:
            return [current.sessionID isEqualToString:self.localSessionID]
                ? @"手机选图安装成功" : @"表盘安装成功";
        case TSAIWatchFaceStateFailed:
            return [TSAIWatchFaceVC failureMessageForSnapshot:current];
    }
    return @"正在更新表盘状态";
}

// 错误按阶段和公开错误码转换，避免显示服务端的原始文本。
+ (NSString *)failureAt:(TSAIWatchFaceStage)stage {
    switch (stage) {
        case TSAIWatchFaceStageAudio: return NSLocalizedString(@"未收到完整语音", nil);
        case TSAIWatchFaceStageRecognition: return NSLocalizedString(@"语音识别失败", nil);
        case TSAIWatchFaceStageGeneration: return NSLocalizedString(@"未能生成图片", nil);
        case TSAIWatchFaceStagePreview: return NSLocalizedString(@"未能发送预览", nil);
        case TSAIWatchFaceStageConfirmation: return NSLocalizedString(@"未能确认图片", nil);
        case TSAIWatchFaceStageBuild: return NSLocalizedString(@"未能制作表盘", nil);
        case TSAIWatchFaceStageInstall: return NSLocalizedString(@"安装未完成，请查看手表", nil);
        case TSAIWatchFaceStageResultSync: return NSLocalizedString(@"结果同步异常，请核对表盘", nil);
        default: return NSLocalizedString(@"本轮处理失败", nil);
    }
}

// 统一映射公开错误，未提供细因时使用阶段提示。
+ (NSString *)messageForError:(NSError *)error fallback:(NSString *)fallback {
    if ([error.domain isEqualToString:TSAIWatchFaceErrorDomain]) {
        switch (error.code) {
            case TSAIWatchFaceErrorUnavailable:
                return NSLocalizedString(@"当前操作不可用，请检查设备和授权", nil);
            case TSAIWatchFaceErrorBusy:
                return NSLocalizedString(@"设备正忙，请稍后重试", nil);
            case TSAIWatchFaceErrorStaleImage:
                return NSLocalizedString(@"预览已失效，请查看当前图片", nil);
            case TSAIWatchFaceErrorAlreadyConfirmed:
                return NSLocalizedString(@"这张图片已确认，请查看进度", nil);
            case TSAIWatchFaceErrorTimeout:
                return NSLocalizedString(@"等待超时，请查看手表状态", nil);
            case TSAIWatchFaceErrorDisconnected:
                return NSLocalizedString(@"设备已断开，请重新连接", nil);
            case TSAIWatchFaceErrorNetworkUnavailable:
                return NSLocalizedString(@"网络不可用，请检查网络", nil);
            case TSAIWatchFaceErrorContentRejected:
                return NSLocalizedString(@"请修改描述后重新生成", nil);
            case TSAIWatchFaceErrorInsufficientBattery:
                return NSLocalizedString(@"手表电量不足，请充电后重试", nil);
            case TSAIWatchFaceErrorInsufficientStorage:
                return NSLocalizedString(@"手表空间不足，请清理后重试", nil);
            case TSAIWatchFaceErrorInvalidInput:
                return NSLocalizedString(@"请检查输入或选择其他图片", nil);
            default: return fallback;
        }
    }
    if ([error.domain isEqualToString:TSAIErrorDomain]) {
        switch (error.code) {
            case TSAIErrorCodeAuthorizationRequired:
            case TSAIErrorCodeAuthorizationRejected:
                return NSLocalizedString(@"请检查 AI 服务授权", nil);
            case TSAIErrorCodeBusy:
                return NSLocalizedString(@"AI 服务正忙，请稍后重试", nil);
            case TSAIErrorCodeNetworkUnavailable:
                return NSLocalizedString(@"网络不可用，请检查网络", nil);
            case TSAIErrorCodeContentRejected:
                return NSLocalizedString(@"请修改描述后重新生成", nil);
            case TSAIErrorCodeMicrophonePermissionDenied:
                return NSLocalizedString(@"未获麦克风权限，可改用文字", nil);
            default: return fallback;
        }
    }
    return fallback;
}

#pragma mark - 私有方法 - 手机创作

// 只使用当前绑定已完成授权的 Context。
- (TSAIContext *)readyContext {
    TSAIContext *context = TSAIKit.sharedInstance.activeContext;
    TSAppDelegate *host = (TSAppDelegate *)UIApplication.sharedApplication.delegate;
    if (host.isCurrentWatchAIAuthenticated && self.coordinator.dial && context.state == TSAIContextStateActive &&
        context.authorizationState == TSAIAuthorizationStateAuthenticated) return context;
    [host retryAIPreparationIfNeeded];
    self.editorStatus.text = @"正在检查 AI 服务授权，请稍后重试或从相册选图。";
    return nil;
}

// 先让旧回调失效，再用发起任务的服务取消。
- (void)discardCreation {
    self.creationRequest = nil;
    self.speechRequest = nil;
    self.awaitingRecordingActivation = NO;
    if (self.recordingLabel) [self closeOverlay];
    if (self.speechTaskID.length)
        [self.creationContext.speech cancelRecognitionWithTaskId:self.speechTaskID];
    if (self.imageTaskID.length)
        [self.creationContext.imageGeneration cancelImageGenerationWithTaskId:self.imageTaskID];
    self.speechTaskID = nil;
    self.imageTaskID = nil;
    self.creationContext = nil;
    self.finishingSpeech = NO;
    [self render];
}

// 校验图片描述和服务能力后按手表屏幕尺寸请求生图。
- (IBAction)generateFromText:(id)sender {
    if (self.creationRequest || self.submission || !self.generateButton.enabled) return;
    [self.view endEditing:YES];
    NSString *prompt = [self.promptField.text stringByTrimmingCharactersInSet:
        NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if (!prompt.length) {
        self.editorStatus.text = NSLocalizedString(@"请输入图片描述", nil);
        return;
    }
    TSAIContext *context = [self readyContext];
    if (!context) return;
    id<TSAIImageGenerationInterface> service = context.imageGeneration;
    if (!service || service.maximumImageCount < 1) {
        self.editorStatus.text = NSLocalizedString(@"当前服务不支持生图", nil);
        return;
    }

    [self discardCreation];
    self.creationContext = context;
    NSUUID *request = self.creationRequest = NSUUID.UUID;
    self.editorStatus.text = @"正在生成图片…";
    [self render];

    TSDialCapability *info = [self.coordinator.dial respondsToSelector:@selector(dialCapability)]
        ? self.coordinator.dial.dialCapability : nil;
    CGSize size = info.screenWidth > 0 && info.screenHeight > 0
        ? CGSizeMake(info.screenWidth, info.screenHeight) : CGSizeMake(512, 512);
    // 当前 Demo 的 AIBuds 生图要求非空风格。优先采用服务快照，缺失时沿用手表端的兼容风格。
    NSString *styleIdentifier = nil;
    for (TSAIImageGenerationStyle *style in service.availableStyles) {
        styleIdentifier = [style.styleIdentifier stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if (styleIdentifier.length) break;
    }
    if (!styleIdentifier.length) styleIdentifier = @"308";
    TSAIImageGenerationConfig *config =
        [TSAIImageGenerationConfig configWithStyleIdentifier:styleIdentifier imageSize:size];
    __weak typeof(self) weakSelf = self;
    self.imageTaskID = [service generateImagesWithPrompt:prompt config:config
        completion:^(TSAIImageGenerationResult *result, NSError *error) {
            __strong typeof(weakSelf) page = weakSelf;
            if (page.creationRequest != request) return;
            page.imageTaskID = nil;
            BOOL same = page.creationContext == [page readyContext];
            [page discardCreation];
            if (!same || error || !result.images.firstObject) {
                page.editorStatus.text = [TSAIWatchFaceVC messageForError:(same ? error : nil)
                    fallback:NSLocalizedString(@"生成未完成，请重试", nil)];
                return;
            }
            [page showLocalImage:result.images.firstObject];
        }];
}

// 三种来源共用原图。预览视图按实屏等比居中铺满，未手调时仍由 SDK 处理原图。
- (void)showLocalImage:(UIImage *)image {
    if (!image) return;
    [self discardCreation];
    [self invalidateCrop];
    self.localSessionID = nil;
    NSDictionary *record = @{@"name": @"我的背景", @"source": image, @"image": image,
                             @"prompt": self.promptField.text ?: @""};
    NSMutableArray *items = [self.materials mutableCopy];
    if (!self.localDraft && items.count) [items removeObjectAtIndex:0];
    [items insertObject:record atIndex:0];
    if (items.count > 4) [items removeLastObject];
    self.materials = items;
    self.localDraft = record;
    self.editorStatus.text = nil;
    [self.scrollView setContentOffset:CGPointZero animated:NO];
    [self render];
}

// 释放原图、选区和预览视图持有的图片，保留已完成会话的结果文案。
- (void)clearLocalDraft {
    self.localDraft = nil;
    self.materials = self.scrollView.inspirations;
    self.editorState = [TSDialEditorState aiWatchFaceState];
    self.promptField.text = nil;
    self.draftScreen = nil;
    [self.localPreview configureWithInstalledImage:nil screen:nil];
}

// 只使用真实屏幕像素，不用表盘列表缩略图尺寸；断连期间保留上次已确认的构图。
- (BOOL)prepareDraftScreen:(TSPeripheralScreen *)screen {
    CGSize size = screen.screenSize;
    if (!self.localDraft || !isfinite(size.width) || !isfinite(size.height) ||
        size.width < 1 || size.height < 1 || size.width > 4096 || size.height > 4096) return NO;
    if (self.draftScreen && CGSizeEqualToSize(self.draftScreen.screenSize, size) &&
        self.draftScreen.shape == screen.shape && self.draftScreen.screenBorderRadius == screen.screenBorderRadius) {
        return YES;
    }
    if (self.draftScreen) {
        [self invalidateCrop];
        self.layoutPeripheral = nil;
        self.layoutRequest = nil;
        self.layoutConstraint = nil;
        self.timeImage = nil;
        NSMutableArray *items = NSMutableArray.new;
        for (NSDictionary *item in self.materials) {
            NSDictionary *reset = @{@"name": item[@"name"], @"prompt": item[@"prompt"] ?: @"",
                                    @"source": item[@"source"], @"image": item[@"source"]};
            if (item == self.localDraft) self.localDraft = reset;
            [items addObject:reset];
        }
        self.materials = items;
        self.editorStatus.text = @"屏幕参数已改变，请重新确认构图";
    }
    TSPeripheralScreen *canvas = TSPeripheralScreen.new;
    canvas.screenSize = size;
    canvas.shape = screen.shape;
    canvas.screenBorderRadius = screen.screenBorderRadius;
    self.draftScreen = canvas;
    return YES;
}

// 设备失效时废弃未提交的选区。若正在展示，由转场完成回调负责收起。
- (void)invalidateCrop {
    UINavigationController *navigation = self.cropController.navigationController;
    self.cropController = nil;
    if (navigation.presentingViewController && !navigation.isBeingPresented && !navigation.isBeingDismissed) {
        [navigation dismissViewControllerAnimated:NO completion:nil];
    }
}

// 裁切只修改本地背景，不提交安装，不改变手表任务。
- (void)adjustLocalImage {
    if (!self.cropButton.enabled || self.presentedViewController || self.cropController ||
        !self.localDraft || !self.draftScreen || self.submission || self.creationRequest) return;
    [self.view endEditing:YES];
    TSDialImageCropVC *crop = [self cropControllerForCurrentDraft];
    UINavigationController *navigation = [[UINavigationController alloc] initWithRootViewController:crop];
    navigation.modalPresentationStyle = UIModalPresentationFullScreen;
    __weak typeof(self) weakSelf = self;
    [self presentViewController:navigation animated:YES completion:^{
        if (weakSelf.cropController != crop && !navigation.isBeingDismissed) {
            [navigation dismissViewControllerAnimated:NO completion:nil];
        }
    }];
}

// 重新进入时裁切器从 source 和上一次 crop 恢复，取消由裁切器自行关页。
- (TSDialImageCropVC *)cropControllerForCurrentDraft {
    NSDictionary *draft = self.localDraft;
    NSUInteger generation = self.bindingGeneration;
    TSDialImageCropVC *crop = [[TSDialImageCropVC alloc] initWithRecords:@[draft] screen:self.draftScreen];
    self.cropController = crop;
    __weak typeof(self) weakSelf = self;
    __weak TSDialImageCropVC *weakCrop = crop;
    crop.onCropCancelled = ^{
        if (weakSelf.cropController == weakCrop) weakSelf.cropController = nil;
    };
    crop.onCropBatchComplete = ^(NSArray<NSDictionary *> *records) {
        __strong typeof(weakSelf) page = weakSelf;
        TSDialImageCropVC *active = weakCrop;
        if (!page || !active || page.cropController != active) return;
        page.cropController = nil;
        NSDictionary *result = records.firstObject;
        if (generation == page.coordinator.bindingGeneration && page.coordinator.dial &&
            page.localDraft == draft && result[@"source"] == draft[@"source"] && result[@"image"]) {
            NSMutableDictionary *updated = [draft mutableCopy];
            [updated addEntriesFromDictionary:result];
            [page replaceDraft:updated.copy];
            page.localSessionID = nil;
            page.editorStatus.text = nil;
        }
        [active.navigationController dismissViewControllerAnimated:YES completion:nil];
        [page render];
    };
    return crop;
}

// 获取录音授权后再次校验任务，避免取消后误开麦克风。
- (IBAction)recordPrompt:(id)sender {
    if (!self.pageVisible || !self.appActive || !self.recordButton.enabled || self.creationRequest || self.submission) return;
    TSAIContext *context = [self readyContext];
    if (!context) return;
    if (!context.speech) {
        self.editorStatus.text = NSLocalizedString(@"语音暂不可用，请输入文字", nil);
        return;
    }
    [self discardCreation];
    self.creationContext = context;
    NSUUID *request = self.creationRequest = NSUUID.UUID;
    self.speechRequest = request;
    self.editorStatus.text = @"正在检查麦克风权限…";
    [self render];
    if (self.speechRequest != request) return;
    __weak typeof(self) weakSelf = self;
    [TSAIKit requestMicrophonePermissionWithCompletion:^(TSAIMicrophonePermissionStatus status) {
        [weakSelf handleRecordingPermission:status request:request];
    }];
}

// 系统权限弹窗会短暂打断前台活动，退场或进后台则彻底取消本次授权请求。
- (void)handleRecordingPermission:(TSAIMicrophonePermissionStatus)status request:(NSUUID *)request {
    if (!request || self.speechRequest != request || self.creationRequest != request || self.speechTaskID.length) return;
    if (!self.pageVisible || self.overlay) {
        [self abandonCreation:nil];
        return;
    }
    self.awaitingRecordingActivation = status == TSAIMicrophonePermissionStatusGranted && !self.appActive;
    if (self.awaitingRecordingActivation) return;
    if (status != TSAIMicrophonePermissionStatusGranted ||
        self.creationContext != [self readyContext] || !self.creationContext.speech) {
        [self discardCreation];
        self.editorStatus.text = NSLocalizedString(@"录音不可用，仍可输入文字", nil);
        return;
    }
    [self beginRecording:request];
}

// 启动麦克风识别并仅处理当前创作请求的回调。
- (void)beginRecording:(NSUUID *)request {
    __weak typeof(self) weakSelf = self;
    [self showRecording];
    NSString *task = [self.creationContext.speech recognizeSpeechWithMicrophoneConfig:nil
        onStateChange:^(NSString *taskId, TSAIASRMicrophoneState state) {
            __strong typeof(weakSelf) page = weakSelf;
            if (page.creationRequest != request) return;
            [page updateRecordingState:state];
        } completion:^(TSAIASRResult *result, NSError *error) {
            __strong typeof(weakSelf) page = weakSelf;
            if (page.creationRequest != request) return;
            page.speechTaskID = nil;
            BOOL same = page.creationContext == [page readyContext];
            [page discardCreation];
            if (!same || error || !result.text.length) {
                page.editorStatus.text = [TSAIWatchFaceVC messageForError:(same ? error : nil)
                    fallback:NSLocalizedString(@"请重新录音或输入文字", nil)];
                return;
            }
            page.editorStatus.text = nil;
            if (page.generateButton.enabled && page.pageVisible && page.appActive && !page.overlay) {
                [page confirmTranscript:result.text];
            } else {
                page.promptField.text = result.text;
            }
        }];
    if (self.creationRequest != request) return;
    self.speechTaskID = task;
    if (!task.length) {
        [self discardCreation];
        self.editorStatus.text = @"录音未开始，请重试或输入文字。";
    }
    [self render];
}

// 停止麦克风录音并等待识别结果，避免重复请求。
- (IBAction)finishRecording:(id)sender {
    if (self.speechTaskID.length && self.finishButton.enabled && !self.finishingSpeech) {
        [self updateRecordingState:TSAIASRMicrophoneStateRecognizing];
        [self.creationContext.speech stopMicrophoneRecognitionWithTaskId:self.speechTaskID];
    }
}

// 取消当前创作任务并提示用户。
- (IBAction)abandonCreation:(id)sender {
    [self discardCreation];
    self.editorStatus.text = @"已停止本次创作";
}

// 语音按钮先开始，再结束。也可随时点取消放弃本次任务。
- (void)toggleRecording {
    [self.view endEditing:YES];
    if (self.speechTaskID.length) [self finishRecording:nil];
    else [self recordPrompt:nil];
}

// 离开页面或进入后台时，一并撤销未返回的录音授权，不打断生图或选图。
- (void)stopRecordingIfNeeded:(NSNotification *)notification {
    if (self.speechRequest && self.speechRequest == self.creationRequest) [self abandonCreation:nil];
}

// 手机独立安装，等待相应 sessionID 的终态。
- (IBAction)installLocalImage:(id)sender {
    if (!self.installButton.enabled || self.submission || self.creationRequest || self.cropController) return;
    if (![self supportsLocalInstallation]) {
        [self render];
        return;
    }
    UIImage *source = self.localDraft[@"image"];
    if (!source) return;

    NSUUID *request = self.submission = NSUUID.UUID;
    self.localSessionID = nil;
    [self render];
    __weak typeof(self) weakSelf = self;
    [self.coordinator installLocalImage:source
        position:self.layoutConstraint ? self.editorState.timePosition : eTSDialTimePositionTop
        completion:^(NSString *sessionID, NSError *error) {
            __strong typeof(weakSelf) page = weakSelf;
            if (page.submission != request) return;
            BOOL sameDraft = page.localDraft[@"image"] == source && !page.creationRequest;
            if (!sameDraft || !sessionID.length) page.submission = nil;
            if (sameDraft) {
                if (sessionID.length) {
                    page.localSessionID = sessionID;
                    page.editorStatus.text = nil;
                    [page.scrollView setContentOffset:CGPointZero animated:YES];
                } else {
                    page.editorStatus.text = [TSAIWatchFaceVC messageForError:error
                        fallback:NSLocalizedString(@"未受理，已保留图片", nil)];
                }
            }
            [page render];
        }];
}

// 系统相册只提供用户选中的图片，无需申请全相册读取权限。
- (void)choosePhoto {
    if (!self.photoButton.enabled || self.presentedViewController) return;
    PHPickerConfiguration *configuration = PHPickerConfiguration.new;
    configuration.selectionLimit = 1;
    configuration.filter = PHPickerFilter.imagesFilter;
    PHPickerViewController *picker = [[PHPickerViewController alloc] initWithConfiguration:configuration];
    picker.delegate = self;
    self.picker = picker;
    [self presentViewController:picker animated:YES completion:nil];
}

#pragma mark - Delegate

// 按下回车时收起键盘，描述框同时触发生图。
- (BOOL)textFieldShouldReturn:(UITextField *)textField {
    [textField resignFirstResponder];
    if (textField == self.promptField) [self generateFromText:nil];
    return YES;
}

// 在临时文件有效期内按像素降采样，避免解码相册原始大图。
- (void)picker:(PHPickerViewController *)picker didFinishPicking:(NSArray<PHPickerResult *> *)results {
    [picker dismissViewControllerAnimated:YES completion:nil];
    if (picker != self.picker) return;
    self.picker = nil;
    NSItemProvider *provider = results.firstObject.itemProvider;
    if (!provider || !self.coordinator.dial) return;
    NSUUID *request = self.creationRequest = NSUUID.UUID;
    self.editorStatus.text = @"正在读取照片…";
    [self render];
    __weak typeof(self) weakSelf = self;
    [provider loadFileRepresentationForTypeIdentifier:UTTypeImage.identifier completionHandler:^(NSURL *file, NSError *error) {
        CGImageSourceRef source = file ? CGImageSourceCreateWithURL((__bridge CFURLRef)file, NULL) : NULL;
        UIImage *image = nil;
        if (source) {
            NSDictionary *options = @{(__bridge NSString *)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
                                      (__bridge NSString *)kCGImageSourceCreateThumbnailWithTransform: @YES,
                                      (__bridge NSString *)kCGImageSourceThumbnailMaxPixelSize: @1600};
            CGImageRef thumbnail = CGImageSourceCreateThumbnailAtIndex(source, 0, (__bridge CFDictionaryRef)options);
            if (thumbnail) {
                image = [UIImage imageWithCGImage:thumbnail];
                CGImageRelease(thumbnail);
            }
            CFRelease(source);
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            __strong typeof(weakSelf) page = weakSelf;
            if (page.creationRequest != request) return;
            if (image) {
                page.promptField.text = nil;
                [page showLocalImage:image];
            } else {
                [page discardCreation];
                page.editorStatus.text = @"未能读取照片，请重新选择。";
            }
        });
    }];
}

@end
