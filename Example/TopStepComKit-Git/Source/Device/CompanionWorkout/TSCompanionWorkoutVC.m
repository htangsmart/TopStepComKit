//
//  TSCompanionWorkoutVC.m
//  TopStepComKit_Example
//

#import "TSCompanionWorkoutVC.h"
#import <math.h>
#import "TSDeviceCoordinator.h"

// SDK 的两类监听各只有一个槽位，页面交接在主线程完成。
static __weak TSCompanionWorkoutVC *TSWorkoutListenerOwner;

@interface TSCompanionWorkoutVC ()

// 当前设备能力。
@property (nonatomic, strong) UILabel *capabilityLabel;
// 已确认状态和最近一次操作结果。
@property (nonatomic, strong) UITextView *resultTextView;
// 查询当前会话。
@property (nonatomic, strong) UIButton *queryButton;
// 从空闲状态开始运动。
@property (nonatomic, strong) UIButton *startButton;
// 暂停当前运动。
@property (nonatomic, strong) UIButton *pauseButton;
// 继续当前运动。
@property (nonatomic, strong) UIButton *resumeButton;
// 发送当前运动的演示数据。
@property (nonatomic, strong) UIButton *reportButton;
// 结束当前运动。
@property (nonatomic, strong) UIButton *stopButton;

// 本次订阅所属的连接快照。
@property (nonatomic, strong) TSDeviceConnectionSnapshot *connection;
// 仅注销本页实际注册的接口。
@property (nonatomic, strong) id<TSCompanionWorkoutInterface> workoutInterface;
// 由查询或设备通知确认的会话，空闲时为 nil。
@property (nonatomic, strong) TSCompanionWorkoutInfoModel *workoutInfo;
// 在途控制不能覆盖已确认的会话。
@property (nonatomic, strong) TSCompanionWorkoutEventModel *pendingEvent;
// 尚未确认设备状态时禁止开始或控制。
@property (nonatomic, assign) BOOL statusKnown;
// 同一时刻只保留一次查询。
@property (nonatomic, assign) BOOL querying;
// 设备事件和连接变化使旧的异步结果失效。
@property (nonatomic, assign) NSUInteger revision;
// 同一场运动的演示累计时长。
@property (nonatomic, assign) NSInteger workoutDuration;
// 独立保留设备状态，避免操作结果和实时读数覆盖它。
@property (nonatomic, copy) NSString *statusText;

@end

@implementation TSCompanionWorkoutVC

#pragma mark - 生命周期

// 创建页面。
- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"互联运动";
    self.view.backgroundColor = TSColor_Background;
    [self setupViews];
}

// 切回页面时重新核对手表状态。
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    if (TSWorkoutListenerOwner == self) { return; }
    [TSWorkoutListenerOwner stopObserving];
    TSWorkoutListenerOwner = self;
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(connectionDidChange:)
                                                 name:TSDeviceConnectionSnapshotDidChangeNotification
                                               object:TSDeviceCoordinator.sharedInstance];
    [self refreshConnection];
}

// 新页已接管时，旧页无需再注销。
- (void)viewDidDisappear:(BOOL)animated {
    [super viewDidDisappear:animated];
    if (TSWorkoutListenerOwner == self) { [self stopObserving]; }
}

// 交接时已清空旧页的接口，释放旧页不会清除新页的监听。
- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [_workoutInterface registerWorkoutEventDidChanged:nil];
    [_workoutInterface registerPeriodicReportDataDidChanged:nil];
}

#pragma mark - 私有方法

// 退出页面时结束对连接快照的观察。
- (void)stopObserving {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    TSWorkoutListenerOwner = nil;
    [self detachWorkout];
}

// 旧连接的回复、状态、运动标识和累计时长均不可带进新连接。
- (void)detachWorkout {
    self.revision++;
    self.connection = nil;
    [self.workoutInterface registerWorkoutEventDidChanged:nil];
    [self.workoutInterface registerPeriodicReportDataDidChanged:nil];
    self.workoutInterface = nil;
    self.workoutInfo = nil;
    self.pendingEvent = nil;
    self.workoutDuration = 0;
    self.statusKnown = NO;
    self.querying = NO;
}

// 仅观察 Demo 的连接广播，不占用 SDK 的蓝牙状态监听。
- (void)connectionDidChange:(NSNotification *)notification {
    if (TSWorkoutListenerOwner == self) { [self refreshConnection]; }
}

// 同一设备重新连接也要先注册监听，再查询运动。
- (void)refreshConnection {
    TSDeviceConnectionSnapshot *snapshot = TSDeviceCoordinator.sharedInstance.snapshot;
    id<TSCompanionWorkoutInterface> provider = snapshot.isReady ? TopStepComKit.sharedInstance.companionWorkout : nil;
    [self applyConnection:snapshot provider:provider];
}

// 相同连接上的重复广播不打断当前操作。
- (void)applyConnection:(TSDeviceConnectionSnapshot *)snapshot provider:(id<TSCompanionWorkoutInterface>)provider {
    if (self.connection.isReady && snapshot.isReady && self.workoutInterface == provider &&
        self.connection.connectionGeneration == snapshot.connectionGeneration &&
        self.connection.activeSDKType == snapshot.activeSDKType &&
        (self.connection.peripheral == snapshot.peripheral ||
         [TSPeripheral isEqualPeripheral:self.connection.peripheral another:snapshot.peripheral])) {
        return;
    }
    [self detachWorkout];
    self.connection = snapshot;
    self.workoutInterface = snapshot.isReady ? provider : nil;
    [self reloadCapabilities];
    if (!self.workoutInterface) {
        self.statusText = @"设备未就绪";
        [self showResult:nil];
        return;
    }
    self.statusText = @"正在确认运动状态";
    [self showResult:nil];
    [self registerCallbacks];
    [self queryWorkout];
}

// 设备事件优先于之前发出的查询，失败不能被当作空闲。
- (void)queryWorkout {
    if (!self.workoutInterface || self.pendingEvent || self.querying) { return; }
    self.querying = YES;
    NSUInteger revision = ++self.revision;
    [self updateControls];
    __weak typeof(self) weakSelf = self;
    [self.workoutInterface queryWorkoutInfoWithCompletion:^(TSCompanionWorkoutInfoModel *info, NSError *error) {
        __strong typeof(weakSelf) self = weakSelf;
        if (!self || revision != self.revision) { return; }
        self.querying = NO;
        if (error) {
            if (!self.statusKnown) { self.statusText = @"运动状态待确认"; }
            [self showResult:[NSString stringWithFormat:@"查询失败：%@", error.localizedDescription]];
            return;
        }
        [self confirmWorkout:info event:nil];
    }];
}

// 只在确认空闲后开始户外跑步。
- (void)startWorkout {
    [self sendEvent:TSCompanionWorkoutEventStart];
}

// 暂停已确认的当前运动。
- (void)pauseWorkout {
    [self sendEvent:TSCompanionWorkoutEventPause];
}

// 继续已暂停的运动。
- (void)resumeWorkout {
    [self sendEvent:TSCompanionWorkoutEventResume];
}

// 结束当前运动。
- (void)stopWorkout {
    [self sendEvent:TSCompanionWorkoutEventStop];
}

// 按钮和实际发送共用同一组条件，手表本地运动的零标识只能展示。
- (BOOL)canSendEvent:(TSCompanionWorkoutEvent)event {
    if (!self.statusKnown || self.querying || self.pendingEvent || !self.workoutInterface.isSupport) { return NO; }
    if (event == TSCompanionWorkoutEventStart) { return self.workoutInfo == nil; }
    if (self.workoutStartTime <= 0) { return NO; }
    if (event == TSCompanionWorkoutEventPause) { return self.workoutInfo.state == TSCompanionWorkoutStateActive; }
    if (event == TSCompanionWorkoutEventResume) { return self.workoutInfo.state == TSCompanionWorkoutStatePaused; }
    return event == TSCompanionWorkoutEventStop;
}

// 不提前提交新标识；如果通知已确认状态，迟到的控制结果直接丢弃。
- (void)sendEvent:(TSCompanionWorkoutEvent)event {
    if (![self canSendEvent:event]) { return; }
    BOOL starting = event == TSCompanionWorkoutEventStart;
    TSCompanionWorkoutEventModel *model = [[TSCompanionWorkoutEventModel alloc] init];
    model.event = event;
    model.workoutStartTime = starting ? floor(NSDate.date.timeIntervalSince1970) : self.workoutStartTime;
    model.workoutType = starting ? TSSportTypeOutdoorRunning : self.workoutInfo.workoutType;
    model.workoutDurationInSeconds = starting ? 0 : self.workoutDuration;
    if (event == TSCompanionWorkoutEventPause || event == TSCompanionWorkoutEventStop) {
        model.workoutDurationInSeconds += 30;
    }
    self.pendingEvent = model;
    [self showResult:@"等待设备确认"];
    __weak typeof(self) weakSelf = self;
    [self.workoutInterface sendWorkoutEvent:model completion:^(BOOL success, NSError *error) {
        __strong typeof(weakSelf) self = weakSelf;
        if (self.pendingEvent != model) { return; }
        self.pendingEvent = nil;
        if (success) { self.workoutDuration = model.workoutDurationInSeconds; }
        self.statusKnown = NO;
        [self showResult:success ? @"指令已应答，正在核对状态" : (error.localizedDescription ?: @"操作失败")];
        // 设备可能只返回应答，也可能已执行但应答超时。只查状态，不重发指令。
        [self queryWorkout];
    }];
}

// 周期数据不能建立会话，也不能覆盖暂停或结束状态。
- (void)sendPeriodicReport {
    if (![self canSendEvent:TSCompanionWorkoutEventPause]) { return; }
    TSCompanionWorkoutAppReportModel *report = [[TSCompanionWorkoutAppReportModel alloc] init];
    report.workoutStartTime = self.workoutStartTime;
    report.workoutDurationInSeconds = self.workoutDuration;
    report.distanceInMeters = @1200.5;
    report.caloriesInKilocalories = @88.6;
    report.currentPace = @360;
    report.numberOfSteps = @1600;
    NSUInteger revision = self.revision;
    __weak typeof(self) weakSelf = self;
    [self.workoutInterface sendPeriodicReportData:report completion:^(BOOL success, NSError *error) {
        __strong typeof(weakSelf) self = weakSelf;
        if (!self || revision != self.revision || self.pendingEvent) { return; }
        [self showResult:success ? @"发送周期数据成功" : (error.localizedDescription ?: @"发送周期数据失败")];
    }];
}

// 只接收当前连接的通知和进行中会话的实时数据。
- (void)registerCallbacks {
    TSDeviceConnectionSnapshot *connection = self.connection;
    __weak typeof(self) weakSelf = self;
    [self.workoutInterface registerWorkoutEventDidChanged:^(TSCompanionWorkoutEventModel *event) {
        __strong typeof(weakSelf) self = weakSelf;
        if (self.connection == connection) { [self handleWorkoutEvent:event]; }
    }];
    [self.workoutInterface registerPeriodicReportDataDidChanged:^(TSCompanionWorkoutDeviceReportModel *report) {
        __strong typeof(weakSelf) self = weakSelf;
        if (self.connection != connection || !self.statusKnown || self.pendingEvent ||
            self.workoutInfo.state != TSCompanionWorkoutStateActive || self.workoutStartTime <= 0 ||
            floor(self.workoutStartTime) != floor(report.workoutStartTime)) { return; }
        [self showResult:[NSString stringWithFormat:@"设备周期数据 steps=%@ bpm=%@ distance=%@",
                          report.numberOfSteps, report.bpmValue, report.distanceInMeters]];
    }];
}

// 按运动类型和整秒标识确认同一场运动。
- (BOOL)matchesWorkoutType:(TSSportTypeEnum)type startTime:(NSTimeInterval)startTime {
    return self.workoutInfo && self.workoutInfo.workoutType == type &&
        floor(self.workoutStartTime) == floor(startTime);
}

// 保留同场发起方，手表操作手机发起的运动不会改变会话归属。
- (void)handleWorkoutEvent:(TSCompanionWorkoutEventModel *)event {
    BOOL matches = [self matchesWorkoutType:event.workoutType startTime:event.workoutStartTime];
    BOOL matchesStart = self.pendingEvent.event == TSCompanionWorkoutEventStart &&
        self.pendingEvent.workoutType == event.workoutType &&
        floor(self.pendingEvent.workoutStartTime) == floor(event.workoutStartTime);
    BOOL starting = event.event == TSCompanionWorkoutEventStart;
    BOOL unexpected = starting ? (self.workoutInfo != nil || (self.pendingEvent && !matchesStart)) :
        (!matches && !matchesStart && (self.workoutInfo || self.pendingEvent || self.statusKnown));
    if (unexpected) {
        // 不让异场停止或重复开始覆盖当前状态。漏收开始或查询被通知打断时，以新查询为准。
        if (self.pendingEvent || (event.event == TSCompanionWorkoutEventStop && !self.querying)) { return; }
        self.querying = NO;
        [self queryWorkout];
        return;
    }
    if (event.event == TSCompanionWorkoutEventStop) {
        [self confirmWorkout:nil event:event];
        return;
    }
    TSCompanionWorkoutInfoModel *info = [[TSCompanionWorkoutInfoModel alloc] init];
    info.workoutStartTime = event.workoutStartTime;
    info.workoutType = event.workoutType;
    info.state = event.event == TSCompanionWorkoutEventPause ? TSCompanionWorkoutStatePaused : TSCompanionWorkoutStateActive;
    info.initiator = matches ? self.workoutInfo.initiator :
        (event.workoutStartTime > 0 ? TSCompanionWorkoutInitiatorApp : TSCompanionWorkoutInitiatorDevice);
    [self confirmWorkout:info event:event];
}

// 查询和通知共用一个状态更新入口。结束时同时清空标识、类型、时长和待确认指令。
- (void)confirmWorkout:(TSCompanionWorkoutInfoModel *)info event:(TSCompanionWorkoutEventModel *)event {
    if (info.state == TSCompanionWorkoutStateCompleted) { info = nil; }
    if (!info || ![self matchesWorkoutType:info.workoutType startTime:info.workoutStartTime]) {
        self.workoutDuration = 0;
    } else if (event && self.pendingEvent.event == event.event) {
        self.workoutDuration = self.pendingEvent.workoutDurationInSeconds;
    }
    if (info && event.workoutDurationInSeconds > 0) { self.workoutDuration = event.workoutDurationInSeconds; }
    self.revision++;
    self.querying = NO;
    self.statusKnown = YES;
    self.pendingEvent = nil;
    self.workoutInfo = info;
    NSString *description = @"当前无互联运动会话";
    if (info) {
        NSString *state = info.state == TSCompanionWorkoutStatePaused ? @"已暂停" : @"进行中";
        description = [NSString stringWithFormat:@"%@ 状态=%ld 类型=%ld 发起方=%ld 开始=%.0f",
                       state, (long)info.state, (long)info.workoutType, (long)info.initiator, info.workoutStartTime];
    }
    self.statusText = event ? [NSString stringWithFormat:@"设备事件=%ld%@\n%@",
                               (long)event.event, info ? @"" : @" 已结束", description] : description;
    [self showResult:nil];
}

// 从已确认的会话取标识。
- (NSTimeInterval)workoutStartTime {
    return self.workoutInfo.workoutStartTime;
}

// 初始化操作按钮和结果区域。
- (void)setupViews {
    self.capabilityLabel = [[UILabel alloc] init];
    self.capabilityLabel.font = TSFont_Body;
    self.capabilityLabel.numberOfLines = 0;

    self.resultTextView = [[UITextView alloc] init];
    self.resultTextView.editable = NO;
    self.resultTextView.font = TSFont_Body;
    self.resultTextView.backgroundColor = TSColor_Card;
    self.resultTextView.layer.cornerRadius = TSRadius_MD;
    [self.resultTextView.heightAnchor constraintEqualToConstant:180].active = YES;

    self.queryButton = [self buttonWithTitle:@"查询当前会话" action:@selector(queryWorkout)];
    self.startButton = [self buttonWithTitle:@"开始户外跑步" action:@selector(startWorkout)];
    self.pauseButton = [self buttonWithTitle:@"暂停（+30 秒）" action:@selector(pauseWorkout)];
    self.resumeButton = [self buttonWithTitle:@"继续" action:@selector(resumeWorkout)];
    self.reportButton = [self buttonWithTitle:@"发送周期数据" action:@selector(sendPeriodicReport)];
    self.stopButton = [self buttonWithTitle:@"结束（+30 秒）" action:@selector(stopWorkout)];
    UIStackView *stackView = [[UIStackView alloc] initWithArrangedSubviews:@[
        self.capabilityLabel, self.queryButton, self.startButton, self.pauseButton,
        self.resumeButton, self.reportButton, self.stopButton, self.resultTextView,
    ]];
    stackView.axis = UILayoutConstraintAxisVertical;
    stackView.spacing = TSSpacing_SM;
    stackView.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stackView];
    [NSLayoutConstraint activateConstraints:@[
        [stackView.topAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.topAnchor constant:TSSpacing_MD],
        [stackView.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor constant:TSSpacing_MD],
        [stackView.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor constant:-TSSpacing_MD],
    ]];
}

// 构造统一样式的操作按钮。
- (UIButton *)buttonWithTitle:(NSString *)title action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setTitle:title forState:UIControlStateNormal];
    button.backgroundColor = TSColor_Card;
    button.layer.cornerRadius = TSRadius_SM;
    [button.heightAnchor constraintEqualToConstant:44].active = YES;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    return button;
}

// 在连接就绪或断开时更新能力。
- (void)reloadCapabilities {
    TSCompanionWorkoutCapabilitiesModel *capabilities =
        [self.workoutInterface capabilities];
    self.capabilityLabel.text = [NSString stringWithFormat:@"支持=%@ GPS=%@ 八字段=%@",
        capabilities.isCompanionWorkoutSupported ? @"是" : @"否",
        capabilities.isDeviceGPSSupported ? @"是" : @"否",
        capabilities.isEightFieldPeriodicReportSupported ? @"是" : @"否"];
}

// 仅开放当前会话可执行的动作。
- (void)updateControls {
    self.queryButton.enabled = self.workoutInterface && !self.pendingEvent && !self.querying;
    self.startButton.enabled = [self canSendEvent:TSCompanionWorkoutEventStart];
    self.pauseButton.enabled = [self canSendEvent:TSCompanionWorkoutEventPause];
    self.resumeButton.enabled = [self canSendEvent:TSCompanionWorkoutEventResume];
    self.reportButton.enabled = self.pauseButton.enabled;
    self.stopButton.enabled = [self canSendEvent:TSCompanionWorkoutEventStop];
}

// 状态始终可见，附加信息单独更新。
- (void)showResult:(NSString *)message {
    NSString *text = message.length ? [NSString stringWithFormat:@"%@\n%@", self.statusText, message] : self.statusText;
    TSLog(@"[CompanionWorkout] %@", text);
    self.resultTextView.text = text;
    [self updateControls];
}

@end
