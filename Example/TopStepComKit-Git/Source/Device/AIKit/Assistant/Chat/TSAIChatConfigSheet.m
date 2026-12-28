//
//  TSAIChatConfigSheet.m
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/5/19.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSAIChatConfigSheet.h"

#import <TopStepAIKit/TopStepAIKit.h>

#import "TSRootVC.h"
#import "TSAIChatAgentSelector.h"
#import "TSAIVadThresholdView.h"

/// 内置智能体预设
static NSArray<TSAIChatAgentEntry *> *TSAIChatBuiltInAgents(void) {
    static NSArray<TSAIChatAgentEntry *> *list = nil;
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        list = @[
            [TSAIChatAgentEntry entryWithAgentId:@"ZNT002"
                                       speakerId:@"zh_female_tianmeitaozi_mars_bigtts"
                                     displayName:@"🇨🇳 中文助手"],
            [TSAIChatAgentEntry entryWithAgentId:@"ZNT005"
                                       speakerId:@"zh_female_tianmeitaozi_mars_bigtts"
                                     displayName:@"🇺🇸 English"],
        ];
    });
    return list;
}

@interface TSAIChatConfigSheet () <UITextFieldDelegate, UITextViewDelegate, TSAIChatAgentSelectorDelegate>

@property (nonatomic, strong) TSAIChatConfig *editingConfig;

@property (nonatomic, strong) UIScrollView *scrollView;
@property (nonatomic, strong) UIStackView  *formStack;

@property (nonatomic, strong) UISegmentedControl     *languageSegment;
@property (nonatomic, strong) UIButton               *audioRouteButton;
@property (nonatomic, copy) NSArray<TSAIAudioRouteCapability *> *audioRouteCapabilities;
@property (nonatomic, strong) TSAIChatAgentSelector  *agentSelector;
@property (nonatomic, strong) NSMutableArray<TSAIChatAgentEntry *> *customAgents;
@property (nonatomic, strong) UISegmentedControl     *usagePlanSegment;
@property (nonatomic, strong) UITextView         *promptTextView;
@property (nonatomic, strong) UILabel            *promptPlaceholder;
@property (nonatomic, strong) UISwitch           *voiceSwitch;
@property (nonatomic, strong) UISwitch           *interruptSwitch;
// 会话回声处理策略。
@property (nonatomic, strong) UISegmentedControl *echoControlSegment;
// 起声检测灵敏度。
@property (nonatomic, strong) UISegmentedControl *speechSensitivitySegment;
// 仅在 SDK 支持会话阈值时展示。
@property (nonatomic, strong, nullable) TSAIVadThresholdView *vadThresholdView;
@property (nonatomic, strong) UISlider           *silenceSlider;
@property (nonatomic, strong) UILabel            *silenceValueLabel;
@property (nonatomic, strong) UISlider           *timeoutSlider;
@property (nonatomic, strong) UILabel            *timeoutValueLabel;

@property (nonatomic, strong) UIButton *applyButton;
@property (nonatomic, strong) UIButton *resetButton;

@end

@implementation TSAIChatConfigSheet

#pragma mark - 生命周期

- (instancetype)initWithConfig:(TSAIChatConfig *)config {
    self = [super initWithNibName:nil bundle:nil];
    if (self) {
        _editingConfig = [self snapshotFromConfig:config ?: [TSAIChatConfig defaultConfig]];
        _customAgents  = [NSMutableArray array];
        if (@available(iOS 13.0, *)) {
            self.modalPresentationStyle = UIModalPresentationPageSheet;
        } else {
            self.modalPresentationStyle = UIModalPresentationFormSheet;
        }
    }
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = TSColor_Background;
    self.title = @"会话配置";

    self.navigationItem.leftBarButtonItem  = [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemCancel
                                                                                            target:self
                                                                                            action:@selector(onCancelTapped)];
    self.navigationItem.rightBarButtonItem = [[UIBarButtonItem alloc] initWithTitle:@"应用"
                                                                              style:UIBarButtonItemStyleDone
                                                                             target:self
                                                                             action:@selector(onApplyTapped)];

    [self.view addSubview:self.scrollView];
    [self.scrollView addSubview:self.formStack];

    // 自动拾音的单轮隐藏完整路由选择，无需在打开设置时同步查询端口。
    if (!self.hidesAudioRouteSelection) {
        [self refreshAudioRouteCapabilities];
    }
    [self buildFormRows];
    [self setupLayoutConstraints];
    [self syncFormFromConfig];
}

#pragma mark - 公开方法 / 无

#pragma mark - 私有方法

/// AutoLayout 约束
- (void)setupLayoutConstraints {
    self.scrollView.translatesAutoresizingMaskIntoConstraints = NO;
    self.formStack.translatesAutoresizingMaskIntoConstraints  = NO;

    UILayoutGuide *safeArea = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [self.scrollView.topAnchor      constraintEqualToAnchor:safeArea.topAnchor],
        [self.scrollView.leadingAnchor  constraintEqualToAnchor:safeArea.leadingAnchor],
        [self.scrollView.trailingAnchor constraintEqualToAnchor:safeArea.trailingAnchor],
        [self.scrollView.bottomAnchor   constraintEqualToAnchor:safeArea.bottomAnchor],

        [self.formStack.topAnchor      constraintEqualToAnchor:self.scrollView.topAnchor      constant:TSSpacing_MD],
        [self.formStack.leadingAnchor  constraintEqualToAnchor:self.scrollView.leadingAnchor  constant:TSSpacing_MD],
        [self.formStack.trailingAnchor constraintEqualToAnchor:self.scrollView.trailingAnchor constant:-TSSpacing_MD],
        [self.formStack.bottomAnchor   constraintEqualToAnchor:self.scrollView.bottomAnchor   constant:-TSSpacing_MD],
        [self.formStack.widthAnchor    constraintEqualToAnchor:self.scrollView.widthAnchor    constant:-TSSpacing_MD * 2],
    ]];
}

/// 拼装表单行
- (void)buildFormRows {
    [self.formStack addArrangedSubview:[self rowWithTitle:@"languageHint" detail:@"BCP-47 语言提示"
                                                  control:self.languageSegment]];
    if (!self.hidesAudioRouteSelection) {
        [self.formStack addArrangedSubview:[self rowWithTitle:@"audioRouteConfiguration"
                                                      detail:@"仅可选择当前能力查询返回的完整路由对"
                                                     control:self.audioRouteButton]];
    }
    [self.formStack addArrangedSubview:self.agentSelector];
    [self.formStack addArrangedSubview:[self rowWithTitle:@"usagePlan"
                                                  detail:@"云端计费套餐：Lite 仅普通语音对话（默认）/ Pro 全部能力"
                                                 control:self.usagePlanSegment]];
    [self.formStack addArrangedSubview:[self promptRow]];
    [self.formStack addArrangedSubview:[self switchRowWithTitle:@"enableVoiceOutput"
                                                         detail:@"是否产出 TTS 音频"
                                                       theSwitch:self.voiceSwitch]];
    [self.formStack addArrangedSubview:[self switchRowWithTitle:@"allowUserInterrupt"
                                                         detail:@"是否允许说话打断 AI 播放"
                                                       theSwitch:self.interruptSwitch]];
    [self.formStack addArrangedSubview:[self rowWithTitle:@"回声处理"
                                                  detail:@"自动保护：条件不足时等待播完再说；必须消除回声：条件不足时结束并提示"
                                                 control:self.echoControlSegment]];
    [self.formStack addArrangedSubview:[self rowWithTitle:@"起声灵敏度"
                                                  detail:@"低：减少弱声音触发；高：更容易保留轻声"
                                                 control:self.speechSensitivitySegment]];
    self.vadThresholdView = [[TSAIVadThresholdView alloc] initWithConfigClass:TSAIChatConfig.class];
    if (self.vadThresholdView) {
        [self.formStack addArrangedSubview:[self rowWithTitle:@"vadThreshold"
                                                      detail:@"拖动设置人声阈值（0～1），越高越难触发。火山方案请用畅聊验证。"
                                                     control:self.vadThresholdView]];
    }
    [self.formStack addArrangedSubview:[self sliderRowWithTitle:@"silenceBeforeReplyInterval"
                                                         detail:@"停止说话后等待回复的静默时长（秒）"
                                                         slider:self.silenceSlider
                                                     valueLabel:self.silenceValueLabel]];
    [self.formStack addArrangedSubview:[self sliderRowWithTitle:@"autoEndSessionTimeout"
                                                         detail:@"无输入超时（秒）"
                                                         slider:self.timeoutSlider
                                                     valueLabel:self.timeoutValueLabel]];
}

/// 通用行：标题 + 副标题 + 自定义控件
- (UIView *)rowWithTitle:(NSString *)title detail:(NSString *)detail control:(UIView *)control {
    UIView *row = [[UIView alloc] init];
    row.backgroundColor = TSColor_Card;
    row.layer.cornerRadius = TSRadius_MD;

    UILabel *titleLabel = [[UILabel alloc] init];
    titleLabel.font = TSFont_H2;
    titleLabel.textColor = TSColor_TextPrimary;
    titleLabel.text = title;
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:titleLabel];

    UILabel *detailLabel = [[UILabel alloc] init];
    detailLabel.font = TSFont_Caption;
    detailLabel.textColor = TSColor_TextSecondary;
    detailLabel.text = detail;
    detailLabel.numberOfLines = 0;
    detailLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:detailLabel];

    control.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:control];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor      constraintEqualToAnchor:row.topAnchor      constant:TSSpacing_SM + 2.f],
        [titleLabel.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [titleLabel.trailingAnchor constraintLessThanOrEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],

        [detailLabel.topAnchor      constraintEqualToAnchor:titleLabel.bottomAnchor constant:2.f],
        [detailLabel.leadingAnchor  constraintEqualToAnchor:titleLabel.leadingAnchor],
        [detailLabel.trailingAnchor constraintLessThanOrEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],

        [control.topAnchor      constraintEqualToAnchor:detailLabel.bottomAnchor constant:TSSpacing_SM],
        [control.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [control.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],
        [control.bottomAnchor   constraintEqualToAnchor:row.bottomAnchor   constant:-TSSpacing_SM - 2.f],
    ]];

    return row;
}

/// Switch 行：控件靠右
- (UIView *)switchRowWithTitle:(NSString *)title detail:(NSString *)detail theSwitch:(UISwitch *)theSwitch {
    UIView *row = [[UIView alloc] init];
    row.backgroundColor = TSColor_Card;
    row.layer.cornerRadius = TSRadius_MD;

    UILabel *titleLabel = [[UILabel alloc] init];
    titleLabel.font = TSFont_H2;
    titleLabel.textColor = TSColor_TextPrimary;
    titleLabel.text = title;
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:titleLabel];

    UILabel *detailLabel = [[UILabel alloc] init];
    detailLabel.font = TSFont_Caption;
    detailLabel.textColor = TSColor_TextSecondary;
    detailLabel.text = detail;
    detailLabel.numberOfLines = 0;
    detailLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:detailLabel];

    theSwitch.translatesAutoresizingMaskIntoConstraints = NO;
    theSwitch.onTintColor = TSColor_Primary;
    [row addSubview:theSwitch];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor      constraintEqualToAnchor:row.topAnchor      constant:TSSpacing_SM + 2.f],
        [titleLabel.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [titleLabel.trailingAnchor constraintLessThanOrEqualToAnchor:theSwitch.leadingAnchor constant:-TSSpacing_SM],

        [detailLabel.topAnchor      constraintEqualToAnchor:titleLabel.bottomAnchor constant:2.f],
        [detailLabel.leadingAnchor  constraintEqualToAnchor:titleLabel.leadingAnchor],
        [detailLabel.trailingAnchor constraintLessThanOrEqualToAnchor:theSwitch.leadingAnchor constant:-TSSpacing_SM],
        [detailLabel.bottomAnchor   constraintEqualToAnchor:row.bottomAnchor   constant:-TSSpacing_SM - 2.f],

        [theSwitch.centerYAnchor constraintEqualToAnchor:row.centerYAnchor],
        [theSwitch.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],
    ]];

    return row;
}

/// Slider 行：滑杆 + 当前值
- (UIView *)sliderRowWithTitle:(NSString *)title
                        detail:(NSString *)detail
                        slider:(UISlider *)slider
                    valueLabel:(UILabel *)valueLabel {
    UIView *row = [[UIView alloc] init];
    row.backgroundColor = TSColor_Card;
    row.layer.cornerRadius = TSRadius_MD;

    UILabel *titleLabel = [[UILabel alloc] init];
    titleLabel.font = TSFont_H2;
    titleLabel.textColor = TSColor_TextPrimary;
    titleLabel.text = title;
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:titleLabel];

    UILabel *detailLabel = [[UILabel alloc] init];
    detailLabel.font = TSFont_Caption;
    detailLabel.textColor = TSColor_TextSecondary;
    detailLabel.text = detail;
    detailLabel.numberOfLines = 0;
    detailLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:detailLabel];

    valueLabel.translatesAutoresizingMaskIntoConstraints = NO;
    valueLabel.font = TSFont_Caption;
    valueLabel.textColor = TSColor_Primary;
    valueLabel.textAlignment = NSTextAlignmentRight;
    [row addSubview:valueLabel];

    slider.translatesAutoresizingMaskIntoConstraints = NO;
    slider.minimumTrackTintColor = TSColor_Primary;
    [row addSubview:slider];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor      constraintEqualToAnchor:row.topAnchor      constant:TSSpacing_SM + 2.f],
        [titleLabel.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [titleLabel.trailingAnchor constraintLessThanOrEqualToAnchor:valueLabel.leadingAnchor constant:-TSSpacing_SM],

        [valueLabel.centerYAnchor  constraintEqualToAnchor:titleLabel.centerYAnchor],
        [valueLabel.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],
        [valueLabel.widthAnchor    constraintGreaterThanOrEqualToConstant:60.f],

        [detailLabel.topAnchor      constraintEqualToAnchor:titleLabel.bottomAnchor constant:2.f],
        [detailLabel.leadingAnchor  constraintEqualToAnchor:titleLabel.leadingAnchor],
        [detailLabel.trailingAnchor constraintLessThanOrEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],

        [slider.topAnchor      constraintEqualToAnchor:detailLabel.bottomAnchor constant:TSSpacing_SM],
        [slider.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [slider.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],
        [slider.bottomAnchor   constraintEqualToAnchor:row.bottomAnchor   constant:-TSSpacing_SM],
    ]];

    return row;
}

/// 多行 Prompt 行：UITextView + 占位符
- (UIView *)promptRow {
    UIView *row = [[UIView alloc] init];
    row.backgroundColor = TSColor_Card;
    row.layer.cornerRadius = TSRadius_MD;

    UILabel *titleLabel = [[UILabel alloc] init];
    titleLabel.font = TSFont_H2;
    titleLabel.textColor = TSColor_TextPrimary;
    titleLabel.text = @"initialPrompt";
    titleLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:titleLabel];

    UILabel *detailLabel = [[UILabel alloc] init];
    detailLabel.font = TSFont_Caption;
    detailLabel.textColor = TSColor_TextSecondary;
    detailLabel.text = @"AI 角色初始上下文";
    detailLabel.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:detailLabel];

    self.promptTextView.translatesAutoresizingMaskIntoConstraints = NO;
    [row addSubview:self.promptTextView];
    self.promptPlaceholder.translatesAutoresizingMaskIntoConstraints = NO;
    [self.promptTextView addSubview:self.promptPlaceholder];

    [NSLayoutConstraint activateConstraints:@[
        [titleLabel.topAnchor      constraintEqualToAnchor:row.topAnchor      constant:TSSpacing_SM + 2.f],
        [titleLabel.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [titleLabel.trailingAnchor constraintLessThanOrEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],

        [detailLabel.topAnchor      constraintEqualToAnchor:titleLabel.bottomAnchor constant:2.f],
        [detailLabel.leadingAnchor  constraintEqualToAnchor:titleLabel.leadingAnchor],
        [detailLabel.trailingAnchor constraintLessThanOrEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],

        [self.promptTextView.topAnchor      constraintEqualToAnchor:detailLabel.bottomAnchor constant:TSSpacing_SM],
        [self.promptTextView.leadingAnchor  constraintEqualToAnchor:row.leadingAnchor  constant:TSSpacing_MD],
        [self.promptTextView.trailingAnchor constraintEqualToAnchor:row.trailingAnchor constant:-TSSpacing_MD],
        [self.promptTextView.heightAnchor   constraintEqualToConstant:80.f],
        [self.promptTextView.bottomAnchor   constraintEqualToAnchor:row.bottomAnchor   constant:-TSSpacing_SM - 2.f],

        [self.promptPlaceholder.topAnchor      constraintEqualToAnchor:self.promptTextView.topAnchor      constant:6.f],
        [self.promptPlaceholder.leadingAnchor  constraintEqualToAnchor:self.promptTextView.leadingAnchor  constant:5.f],
        [self.promptPlaceholder.trailingAnchor constraintEqualToAnchor:self.promptTextView.trailingAnchor constant:-5.f],
    ]];

    return row;
}

/// 把 editingConfig 同步到表单控件
- (void)syncFormFromConfig {
    NSArray *langValues = @[@"", @"zh-CN", @"en-US", @"ja-JP"];
    NSUInteger langIndex = 0;
    NSString *current = self.editingConfig.languageHint ?: @"";
    NSUInteger idx = [langValues indexOfObject:current];
    if (idx != NSNotFound) langIndex = idx;
    self.languageSegment.selectedSegmentIndex = (NSInteger)langIndex;
    [self syncAudioRouteButton];

    [self syncAgentSelectorFromConfig];
    self.usagePlanSegment.selectedSegmentIndex =
        self.editingConfig.usagePlan == TSAIUsagePlanPro ? 1 : 0;

    self.promptTextView.text = self.editingConfig.initialPrompt;
    self.promptPlaceholder.hidden = (self.promptTextView.text.length > 0);

    self.voiceSwitch.on     = self.editingConfig.enableVoiceOutput;
    self.interruptSwitch.on = self.editingConfig.allowUserInterrupt;
    TSAIChatAudioProcessingConfiguration *processing = self.editingConfig.audioProcessingConfiguration
        ?: [TSAIChatAudioProcessingConfiguration defaultConfiguration];
    self.echoControlSegment.selectedSegmentIndex =
        processing.echoControlPolicy == TSAIChatEchoControlPolicyRequireAEC ? 1 : 0;
    self.speechSensitivitySegment.selectedSegmentIndex = processing.speechDetectionSensitivity;
    [self.vadThresholdView loadFromConfig:self.editingConfig];

    self.silenceSlider.value = (float)self.editingConfig.silenceBeforeReplyInterval;
    self.timeoutSlider.value = (float)self.editingConfig.autoEndSessionTimeout;
    [self updateSilenceValueLabel];
    [self updateTimeoutValueLabel];
}

/// 反查 editingConfig 对应的 entry；不在预设里则作为自定义追加并选中
- (void)syncAgentSelectorFromConfig {
    NSString *agentId   = self.editingConfig.agentId ?: @"";
    NSString *speakerId = self.editingConfig.speakerId ?: @"";

    TSAIChatAgentEntry *matched = nil;
    NSArray<TSAIChatAgentEntry *> *merged = [self mergedAgentEntries];
    for (TSAIChatAgentEntry *entry in merged) {
        if ([entry.agentId isEqualToString:agentId]
            && [entry.speakerId isEqualToString:speakerId]) {
            matched = entry;
            break;
        }
    }

    // config 里没有 agentId 时，默认选中第一个预设
    if (!matched && agentId.length == 0) {
        matched = TSAIChatBuiltInAgents().firstObject;
        if (matched) {
            self.editingConfig.agentId   = matched.agentId;
            self.editingConfig.speakerId = matched.speakerId;
        }
    }

    // 有 agentId 但不在预设里 → 自动追加为自定义并选中
    if (!matched && agentId.length > 0) {
        matched = [TSAIChatAgentEntry entryWithAgentId:agentId
                                             speakerId:speakerId
                                           displayName:@"⭐ 自定义"];
        [self.customAgents addObject:matched];
    }

    [self.agentSelector setEntries:[self mergedAgentEntries]];
    [self.agentSelector setSelectedEntry:matched];
}

/// 预设 + 自定义合并
- (NSArray<TSAIChatAgentEntry *> *)mergedAgentEntries {
    NSMutableArray *all = [NSMutableArray arrayWithArray:TSAIChatBuiltInAgents()];
    [all addObjectsFromArray:self.customAgents];
    return [all copy];
}

/// 查询 AI 对话支持的完整音频路由对
- (void)refreshAudioRouteCapabilities {
    id<TSAIAudioRoutingInterface> audioRouting =
        [TSAIKit sharedInstance].activeContext.audioRouting;
    self.audioRouteCapabilities =
        [audioRouting audioRouteCapabilitiesForFeature:TSAIFeatureAIChat] ?: @[];
}

/// 同步音频路由按钮标题
- (void)syncAudioRouteButton {
    TSAIAudioRouteConfiguration *route =
        self.editingConfig.audioRouteConfiguration;
    NSString *title = route == nil ||
        route.inputChannel == TSAIAudioInputChannelAutomatic ||
        route.outputChannel == TSAIAudioOutputChannelAutomatic
        ? @"Automatic"
        : [self titleForInputChannel:route.inputChannel
                      outputChannel:route.outputChannel];
    [self.audioRouteButton setTitle:title forState:UIControlStateNormal];
}

/// 返回完整音频路由对的显示名称
- (NSString *)titleForInputChannel:(TSAIAudioInputChannel)inputChannel
                     outputChannel:(TSAIAudioOutputChannel)outputChannel {
    NSString *inputTitle = @"Unknown";
    switch (inputChannel) {
        case TSAIAudioInputChannelBuiltInMic:
            inputTitle = @"BuiltInMic";
            break;
        case TSAIAudioInputChannelSCO:
            inputTitle = @"SCO";
            break;
        case TSAIAudioInputChannelOpus:
            inputTitle = @"Opus";
            break;
        default:
            break;
    }
    NSString *outputTitle = @"Unknown";
    switch (outputChannel) {
        case TSAIAudioOutputChannelNone:
            outputTitle = @"None";
            break;
        case TSAIAudioOutputChannelBuiltInSpeaker:
            outputTitle = @"BuiltInSpeaker";
            break;
        case TSAIAudioOutputChannelSCO:
            outputTitle = @"SCO";
            break;
        case TSAIAudioOutputChannelA2DP:
            outputTitle = @"A2DP";
            break;
        case TSAIAudioOutputChannelOpus:
            outputTitle = @"Opus";
            break;
        default:
            break;
    }
    return [NSString stringWithFormat:@"%@ → %@", inputTitle, outputTitle];
}

/// 把表单控件回写到 editingConfig
- (TSAIChatConfig *)snapshotFromForm {
    TSAIChatConfig *cfg = [self.editingConfig copy];
    NSArray *langValues = @[@"", @"zh-CN", @"en-US", @"ja-JP"];
    NSInteger li = self.languageSegment.selectedSegmentIndex;
    NSString *lang = (li >= 0 && li < (NSInteger)langValues.count) ? langValues[li] : @"";
    cfg.languageHint = lang.length > 0 ? lang : nil;
    cfg.audioRouteConfiguration = self.editingConfig.audioRouteConfiguration;
    TSAIChatAgentEntry *entry = self.agentSelector.selectedEntry;
    cfg.agentId   = entry.agentId.length   > 0 ? entry.agentId   : nil;
    cfg.speakerId = entry.speakerId.length > 0 ? entry.speakerId : nil;
    cfg.initialPrompt = [self trimmedText:self.promptTextView.text];
    cfg.usagePlan = self.usagePlanSegment.selectedSegmentIndex == 1
        ? TSAIUsagePlanPro
        : TSAIUsagePlanLite;
    cfg.enableVoiceOutput  = self.voiceSwitch.on;
    cfg.allowUserInterrupt = self.interruptSwitch.on;
    TSAIChatAudioProcessingConfiguration *processing =
        [TSAIChatAudioProcessingConfiguration defaultConfiguration];
    processing.echoControlPolicy = self.echoControlSegment.selectedSegmentIndex == 1
        ? TSAIChatEchoControlPolicyRequireAEC : TSAIChatEchoControlPolicyAutomatic;
    NSInteger sensitivityIndex = self.speechSensitivitySegment.selectedSegmentIndex;
    processing.speechDetectionSensitivity = sensitivityIndex >= TSAIChatSpeechDetectionSensitivityLow
        && sensitivityIndex <= TSAIChatSpeechDetectionSensitivityHigh
        ? (TSAIChatSpeechDetectionSensitivity)sensitivityIndex : TSAIChatSpeechDetectionSensitivityNormal;
    cfg.audioProcessingConfiguration = processing;
    [self.vadThresholdView applyToConfig:cfg];
    cfg.silenceBeforeReplyInterval = self.silenceSlider.value;
    cfg.autoEndSessionTimeout      = self.timeoutSlider.value;
    return cfg;
}

/// 拷贝出可编辑的快照（避免直接持有外部传入对象）
- (TSAIChatConfig *)snapshotFromConfig:(TSAIChatConfig *)src {
    return [src copy];
}

/// trim 后空字符串返回 nil
- (nullable NSString *)trimmedText:(nullable NSString *)text {
    NSString *out = [(text ?: @"") stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    return out.length > 0 ? out : nil;
}

- (void)updateSilenceValueLabel {
    self.silenceValueLabel.text = [NSString stringWithFormat:@"%.1f s", self.silenceSlider.value];
}

- (void)updateTimeoutValueLabel {
    self.timeoutValueLabel.text = [NSString stringWithFormat:@"%.0f s", self.timeoutSlider.value];
}

#pragma mark - 事件

/// 选择能力查询返回的完整音频路由对
- (void)onAudioRouteTapped {
    [self refreshAudioRouteCapabilities];
    UIAlertController *alert = [UIAlertController
        alertControllerWithTitle:@"音频路由"
                         message:@"不可用的完整路由对不能选择"
                  preferredStyle:UIAlertControllerStyleActionSheet];
    __weak typeof(self) weakSelf = self;
    [alert addAction:[UIAlertAction actionWithTitle:@"Automatic"
                                              style:UIAlertActionStyleDefault
                                            handler:^(UIAlertAction *action) {
        (void)action;
        __strong typeof(weakSelf) strongSelf = weakSelf;
        strongSelf.editingConfig.audioRouteConfiguration = nil;
        [strongSelf syncAudioRouteButton];
    }]];
    for (TSAIAudioRouteCapability *capability in self.audioRouteCapabilities) {
        NSString *routeTitle = [self titleForInputChannel:capability.inputChannel
                                            outputChannel:capability.outputChannel];
        NSString *actionTitle = capability.isAvailable
            ? routeTitle
            : [routeTitle stringByAppendingString:@"（当前不可用）"];
        UIAlertAction *routeAction =
            [UIAlertAction actionWithTitle:actionTitle
                                     style:UIAlertActionStyleDefault
                                   handler:^(UIAlertAction *action) {
            (void)action;
            __strong typeof(weakSelf) strongSelf = weakSelf;
            strongSelf.editingConfig.audioRouteConfiguration =
                [TSAIAudioRouteConfiguration
                    configurationWithInputChannel:capability.inputChannel
                                      outputChannel:capability.outputChannel
                             routeUnavailablePolicy:TSAIAudioRouteUnavailablePolicyFail];
            if (capability.outputChannel == TSAIAudioOutputChannelNone) {
                strongSelf.voiceSwitch.on = NO;
            }
            [strongSelf syncAudioRouteButton];
        }];
        routeAction.enabled = capability.isAvailable;
        [alert addAction:routeAction];
    }
    [alert addAction:[UIAlertAction actionWithTitle:@"取消"
                                              style:UIAlertActionStyleCancel
                                            handler:nil]];
    alert.popoverPresentationController.sourceView = self.audioRouteButton;
    alert.popoverPresentationController.sourceRect = self.audioRouteButton.bounds;
    [self presentViewController:alert animated:YES completion:nil];
}

- (void)onCancelTapped {
    void(^cb)(void) = self.onCancel;
    [self dismissViewControllerAnimated:YES completion:^{
        if (cb) cb();
    }];
}

- (void)onApplyTapped {
    TSAIChatConfig *cfg = [self snapshotFromForm];
    void(^cb)(TSAIChatConfig *) = self.onApply;
    [self dismissViewControllerAnimated:YES completion:^{
        if (cb) cb(cfg);
    }];
}

- (void)onSilenceChanged {
    [self updateSilenceValueLabel];
}

- (void)onTimeoutChanged {
    [self updateTimeoutValueLabel];
}

#pragma mark - TSAIChatAgentSelectorDelegate

- (void)agentSelector:(TSAIChatAgentSelector *)selector
       didSelectEntry:(TSAIChatAgentEntry *)entry {
    [selector setSelectedEntry:entry];
}

- (void)agentSelectorDidRequestCustomEntry:(TSAIChatAgentSelector *)selector {
    UIAlertController *alert = [UIAlertController
        alertControllerWithTitle:@"自定义智能体"
                         message:@"请填写 name / agentId / speakerId"
                  preferredStyle:UIAlertControllerStyleAlert];

    [alert addTextFieldWithConfigurationHandler:^(UITextField *tf) {
        tf.placeholder = @"name（如 🤖 我的助手）";
        tf.autocapitalizationType = UITextAutocapitalizationTypeNone;
        tf.autocorrectionType = UITextAutocorrectionTypeNo;
    }];
    [alert addTextFieldWithConfigurationHandler:^(UITextField *tf) {
        tf.placeholder = @"agentId（如 ZNT002）";
        tf.autocapitalizationType = UITextAutocapitalizationTypeNone;
        tf.autocorrectionType = UITextAutocorrectionTypeNo;
    }];
    [alert addTextFieldWithConfigurationHandler:^(UITextField *tf) {
        tf.placeholder = @"speakerId（可空）";
        tf.autocapitalizationType = UITextAutocapitalizationTypeNone;
        tf.autocorrectionType = UITextAutocorrectionTypeNo;
    }];

    [alert addAction:[UIAlertAction actionWithTitle:@"取消"
                                              style:UIAlertActionStyleCancel
                                            handler:nil]];

    __weak typeof(self) weakSelf = self;
    [alert addAction:[UIAlertAction actionWithTitle:@"确定"
                                              style:UIAlertActionStyleDefault
                                            handler:^(UIAlertAction *action) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf) return;
        NSString *name      = [strongSelf trimmedText:alert.textFields[0].text];
        NSString *agentId   = [strongSelf trimmedText:alert.textFields[1].text];
        NSString *speakerId = [strongSelf trimmedText:alert.textFields[2].text] ?: @"";

        if (name.length == 0 || agentId.length == 0) {
            [strongSelf showAlertWithMessage:@"name 与 agentId 不能为空"];
            return;
        }

        // 已存在（agentId+speakerId 一致）则复用并选中
        TSAIChatAgentEntry *existing = nil;
        for (TSAIChatAgentEntry *entry in [strongSelf mergedAgentEntries]) {
            if ([entry.agentId isEqualToString:agentId]
                && [entry.speakerId isEqualToString:speakerId]) {
                existing = entry;
                break;
            }
        }
        if (existing) {
            [strongSelf.agentSelector setSelectedEntry:existing];
            return;
        }

        TSAIChatAgentEntry *entry = [TSAIChatAgentEntry entryWithAgentId:agentId
                                                               speakerId:speakerId
                                                             displayName:name];
        [strongSelf.customAgents addObject:entry];
        [strongSelf.agentSelector appendCustomEntry:entry];
        [strongSelf.agentSelector setSelectedEntry:entry];
    }]];

    [self presentViewController:alert animated:YES completion:nil];
}

/// 校验失败提示
- (void)showAlertWithMessage:(NSString *)message {
    UIAlertController *a = [UIAlertController alertControllerWithTitle:nil
                                                              message:message
                                                       preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"好" style:UIAlertActionStyleDefault handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}

#pragma mark - UITextViewDelegate

- (void)textViewDidChange:(UITextView *)textView {
    self.promptPlaceholder.hidden = (textView.text.length > 0);
}

#pragma mark - 属性（懒加载）

- (UIScrollView *)scrollView {
    if (!_scrollView) {
        _scrollView = [[UIScrollView alloc] init];
        _scrollView.alwaysBounceVertical = YES;
        _scrollView.keyboardDismissMode = UIScrollViewKeyboardDismissModeOnDrag;
    }
    return _scrollView;
}

- (UIStackView *)formStack {
    if (!_formStack) {
        _formStack = [[UIStackView alloc] init];
        _formStack.axis = UILayoutConstraintAxisVertical;
        _formStack.alignment = UIStackViewAlignmentFill;
        _formStack.spacing = TSSpacing_SM;
    }
    return _formStack;
}

- (UISegmentedControl *)languageSegment {
    if (!_languageSegment) {
        _languageSegment = [[UISegmentedControl alloc] initWithItems:@[@"系统", @"zh-CN", @"en-US", @"ja-JP"]];
        _languageSegment.selectedSegmentIndex = 0;
    }
    return _languageSegment;
}

- (UIButton *)audioRouteButton {
    if (!_audioRouteButton) {
        _audioRouteButton = [UIButton buttonWithType:UIButtonTypeSystem];
        _audioRouteButton.contentHorizontalAlignment =
            UIControlContentHorizontalAlignmentLeft;
        [_audioRouteButton addTarget:self
                              action:@selector(onAudioRouteTapped)
                    forControlEvents:UIControlEventTouchUpInside];
    }
    return _audioRouteButton;
}

- (TSAIChatAgentSelector *)agentSelector {
    if (!_agentSelector) {
        _agentSelector = [[TSAIChatAgentSelector alloc] initWithFrame:CGRectZero];
        _agentSelector.delegate = self;
    }
    return _agentSelector;
}

- (UISegmentedControl *)usagePlanSegment {
    if (!_usagePlanSegment) {
        // 下标与 syncFormFromConfig / snapshotFromForm 对应：0 = Lite（默认），1 = Pro
        _usagePlanSegment = [[UISegmentedControl alloc] initWithItems:@[@"Lite", @"Pro"]];
        _usagePlanSegment.selectedSegmentIndex = 0;
    }
    return _usagePlanSegment;
}

- (UITextView *)promptTextView {
    if (!_promptTextView) {
        _promptTextView = [[UITextView alloc] init];
        _promptTextView.font = TSFont_Body;
        _promptTextView.textColor = TSColor_TextPrimary;
        _promptTextView.backgroundColor = TSColor_Background;
        _promptTextView.layer.cornerRadius = TSRadius_SM;
        _promptTextView.delegate = self;
    }
    return _promptTextView;
}

- (UILabel *)promptPlaceholder {
    if (!_promptPlaceholder) {
        _promptPlaceholder = [[UILabel alloc] init];
        _promptPlaceholder.font = TSFont_Body;
        _promptPlaceholder.textColor = TSColor_TextSecondary;
        _promptPlaceholder.text = @"User's name is John. Location is Beijing.";
        _promptPlaceholder.userInteractionEnabled = NO;
        _promptPlaceholder.numberOfLines = 0;
    }
    return _promptPlaceholder;
}

- (UISwitch *)voiceSwitch {
    if (!_voiceSwitch) {
        _voiceSwitch = [[UISwitch alloc] init];
    }
    return _voiceSwitch;
}

- (UISwitch *)interruptSwitch {
    if (!_interruptSwitch) {
        _interruptSwitch = [[UISwitch alloc] init];
    }
    return _interruptSwitch;
}

// 回声策略使用简单产品文案，算法参数不进入表单。
- (UISegmentedControl *)echoControlSegment {
    if (!_echoControlSegment) {
        _echoControlSegment = [[UISegmentedControl alloc] initWithItems:@[@"自动保护", @"必须消除回声"]];
        _echoControlSegment.selectedSegmentIndex = 0;
    }
    return _echoControlSegment;
}

// 起声灵敏度仅提供三个等级。
- (UISegmentedControl *)speechSensitivitySegment {
    if (!_speechSensitivitySegment) {
        _speechSensitivitySegment = [[UISegmentedControl alloc] initWithItems:@[@"低", @"标准", @"高"]];
        _speechSensitivitySegment.selectedSegmentIndex = TSAIChatSpeechDetectionSensitivityNormal;
    }
    return _speechSensitivitySegment;
}

- (UISlider *)silenceSlider {
    if (!_silenceSlider) {
        _silenceSlider = [[UISlider alloc] init];
        _silenceSlider.minimumValue = 0.3f;
        _silenceSlider.maximumValue = 2.0f;
        [_silenceSlider addTarget:self
                           action:@selector(onSilenceChanged)
                 forControlEvents:UIControlEventValueChanged];
    }
    return _silenceSlider;
}

- (UILabel *)silenceValueLabel {
    if (!_silenceValueLabel) {
        _silenceValueLabel = [[UILabel alloc] init];
    }
    return _silenceValueLabel;
}

- (UISlider *)timeoutSlider {
    if (!_timeoutSlider) {
        _timeoutSlider = [[UISlider alloc] init];
        _timeoutSlider.minimumValue = 5.f;
        _timeoutSlider.maximumValue = 60.f;
        [_timeoutSlider addTarget:self
                           action:@selector(onTimeoutChanged)
                 forControlEvents:UIControlEventValueChanged];
    }
    return _timeoutSlider;
}

- (UILabel *)timeoutValueLabel {
    if (!_timeoutValueLabel) {
        _timeoutValueLabel = [[UILabel alloc] init];
    }
    return _timeoutValueLabel;
}

@end
