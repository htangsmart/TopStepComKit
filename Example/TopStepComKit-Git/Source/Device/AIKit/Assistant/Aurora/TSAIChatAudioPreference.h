//
//  TSAIChatAudioPreference.h
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/13.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import <Foundation/Foundation.h>
#import <TopStepAIKit/TopStepAIKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Pick-up (input) option shown in the audio sheet
 * @chinese 音频面板里的拾音选项
 *
 * @discussion
 * [EN]: Raw values are persisted; do not reorder. Display order comes from
 *       `orderedInputOptions`.
 * [CN]: 原始值已持久化，不要调整顺序；显示顺序由 `orderedInputOptions` 决定。
 */
typedef NS_ENUM(NSInteger, TSAIChatAudioInputOption) {
    /// 自动：单轮优先耳机，其次手机。畅聊还可自动选用 BLE 设备。
    TSAIChatAudioInputOptionAuto = 0,
    /// BLE 设备拾音：设备麦克风上传 Opus。
    TSAIChatAudioInputOptionDevice,
    /// 耳机：系统蓝牙耳机通话麦（HFP / SCO）
    TSAIChatAudioInputOptionSCO,
    /// 手机麦克风（BuiltInMic）
    TSAIChatAudioInputOptionPhone,
};

/**
 * @brief Playback (output) option shown in the audio sheet
 * @chinese 音频面板里的语音播放选项
 *
 * @discussion
 * [EN]: Raw values are persisted; do not reorder. Display order comes from
 *       `orderedOutputOptions`.
 * [CN]: 原始值已持久化，不要调整顺序；显示顺序由 `orderedOutputOptions` 决定。
 */
typedef NS_ENUM(NSInteger, TSAIChatAudioOutputOption) {
    /// BLE 设备播放：通过设备 PCM 输出通道下发音频。
    TSAIChatAudioOutputOptionDevice = 0,
    /// 耳机：系统蓝牙音频（A2DP，需在 iOS 蓝牙中配对）
    TSAIChatAudioOutputOptionA2DP,
    /// 手机播放器（BuiltInSpeaker）
    TSAIChatAudioOutputOptionPhone,
    /// 跟随系统（SystemDefault）
    TSAIChatAudioOutputOptionSystem,
    /// 不播放语音（None）
    TSAIChatAudioOutputOptionNone,
};

/**
 * @brief Pick-up / playback preference of one AI chat line (spec §2.8)
 * @chinese AI 对话页某一条对话线路的拾音 / 语音播放偏好（规范 §2.8）
 *
 * @discussion
 * [EN]: Single rounds with independent playback request automatic capture.
 *       Other providers and continuous chat keep independent preferences.
 * [CN]: 支持独立播放的单轮由 SDK 每轮自动选择耳机麦或手机麦，只保存播放选择。
 *       其他厂商和畅聊保留各自的拾音与播放偏好。
 */
@interface TSAIChatAudioPreference : NSObject

/**
 * @brief Preference of the line that runs a conversation mode
 * @chinese 某会话模式所在线路的偏好
 *
 * @param mode
 * EN: SingleRound → AI chat line, Continuous → AI flow line
 * CN: SingleRound → AI 对话线路，Continuous → AI 畅聊线路
 *
 * @return
 * EN: Shared instance of that line
 * CN: 该线路的共享实例
 */
+ (instancetype)preferenceForConversationMode:(TSAIChatConversationMode)mode;

/**
 * @brief Read the audio ports and capabilities off the main thread without activating capture.
 * @chinese 后台读取单轮可用路由和端口，不激活麦克风。
 * @param routing EN: Routing interface of the current context. CN: 当前上下文的路由接口。
 * @param completion EN: Main-thread snapshot with an empty route list if unavailable.
 *                   CN: 主线程返回偏好快照，查询不到路由时能力列表为空。
 */
+ (void)loadSingleRoundPreferenceWithRouting:(nullable id<TSAIAudioRoutingInterface>)routing
                                 completion:(void (^)(TSAIChatAudioPreference *preference))completion;

/** @brief Route combinations for this preference. @chinese 当前偏好对应的路由能力。 */
@property (nonatomic, copy, readonly) NSArray<TSAIAudioRouteCapability *> *routeCapabilities;
/** @brief Bluetooth audio connection for playback. @chinese 系统蓝牙音频播放连接状态。 */
@property (nonatomic, assign, readonly) BOOL bluetoothConnected;
/** @brief Earbuds microphone state for this route. @chinese 当前路由的耳机麦克风状态。 */
@property (nonatomic, strong, readonly, nullable) TSAIEarbudsMicrophoneStatus *microphoneStatus;
/** @brief Whether the earbuds microphone can be selected. @chinese 耳机麦克风是否可以选择。 */
@property (nonatomic, assign, readonly) BOOL earbudsMicrophoneSelectable;

/**
 * @brief Validate a route using this preference's captured ports and capabilities.
 * @chinese 用同一份端口和能力快照检查指定路由。
 * @param route EN: Requested route. CN: 本轮请求路由。
 * @param deviceConnected EN: Device readiness. CN: 设备是否就绪。
 * @return EN: Failure reason, or nil for an available route. CN: 不可用原因，可用时为空。
 */
- (nullable NSString *)unavailableReasonForRoute:(TSAIAudioRouteConfiguration *)route
                                deviceConnected:(BOOL)deviceConnected;

/** @brief Conversation mode of this line @chinese 本线路的会话模式 */
@property (nonatomic, assign, readonly) TSAIChatConversationMode conversationMode;

/** @brief Input preference @chinese 拾音偏好 */
@property (nonatomic, assign) TSAIChatAudioInputOption input;

/** @brief Output preference @chinese 语音播放偏好 */
@property (nonatomic, assign) TSAIChatAudioOutputOption output;

/** @brief Whether this line offers BLE audio @chinese 本线路是否提供 BLE 设备选项 */
@property (nonatomic, assign, readonly) BOOL offersCaseOptions;

/** @brief Whether the requested routes are strict @chinese 当前线路是否严格保留所选通道 */
@property (nonatomic, assign, readonly) BOOL usesExplicitRoutes;

/** @brief Whether only the SDK can select the microphone @chinese 是否只允许 SDK 自动选择麦克风 */
@property (nonatomic, assign, readonly) BOOL usesAutomaticInput;

/**
 * @brief Current SDK route capabilities for AI chat
 * @chinese 当前 SDK 的 AI 对话路由能力
 * @return EN: All advertised combinations. CN: 当前声明的全部组合。
 */
+ (NSArray<TSAIAudioRouteCapability *> *)chatCapabilities;

/**
 * @brief Check if a route can be requested with strict activation
 * @chinese 检查路由是否可以交给 SDK 严格激活
 * @param route EN: The candidate route. CN: 候选路由。
 * @param capabilities EN: The same capability snapshot. CN: 同一次查询得到的能力列表。
 * @return EN: YES if activation can be attempted. CN: 可以尝试激活时返回 YES。
 */
+ (BOOL)canRequestRoute:(TSAIAudioRouteCapability *)route
         inCapabilities:(NSArray<TSAIAudioRouteCapability *> *)capabilities;

/**
 * @brief Check the frozen single-round route before starting a question
 * @chinese 发起提问前检查本轮已确定的音频通道
 * @param route EN: Requested route. CN: 本轮请求路由。
 * @param deviceConnected EN: BLE device readiness. CN: BLE 设备是否已就绪。
 * @return EN: Localized reason or nil when ready. CN: 不可用原因，可用时返回 nil。
 */
+ (nullable NSString *)unavailableReasonForRoute:(TSAIAudioRouteConfiguration *)route
                                deviceConnected:(BOOL)deviceConnected;

/** @brief Input options of this line in display order @chinese 本线路的拾音选项（显示顺序） */
- (NSArray<NSNumber *> *)orderedInputOptions;

/** @brief Output options of this line in display order @chinese 本线路的播放选项（显示顺序） */
- (NSArray<NSNumber *> *)orderedOutputOptions;

/**
 * @brief Whether a Bluetooth headset is attached to the system audio session (playback options only)
 * @chinese 系统音频里是否有蓝牙耳机（HFP / A2DP / LE Audio 端口），只用于「耳机」播放项
 *
 * @discussion
 * [EN]: Reads AVAudioSession's current route and available inputs. Earbuds pickup does not use
 *       this: it follows the SDK earbuds microphone status (`earbudsMicrophoneStatus`).
 * [CN]: 读取 AVAudioSession 当前路由与可用输入。「耳机」拾音不用它，而是看 SDK 的耳机麦克风状态
 *       （`earbudsMicrophoneStatus`）。
 */
+ (BOOL)isSystemBluetoothAudioConnected;

/**
 * @brief Earbuds microphone status of AI chat from the SDK
 * @chinese SDK 给出的 AI 对话耳机麦克风状态
 *
 * @return EN: nil when no Context is active. CN: 没有活动 Context 时为 nil。
 */
+ (nullable TSAIEarbudsMicrophoneStatus *)earbudsMicrophoneStatus;

/**
 * @brief Whether the earbuds pickup option can be chosen (SDK status Likely / Verified or a permission state)
 * @chinese 「耳机」拾音项是否可选（SDK 状态为 Likely / Verified 或权限相关状态）
 */
+ (BOOL)isEarbudsMicrophoneSelectable;

/** @brief Resolved input for the link state @chinese 按链路状态解析后的拾音项 */
- (TSAIChatAudioInputOption)effectiveInputWithHeadset:(BOOL)caseConnected;

/** @brief Resolved output for the link state @chinese 按链路状态解析后的播放项 */
- (TSAIChatAudioOutputOption)effectiveOutputWithHeadset:(BOOL)caseConnected;

/** @brief SDK input channel for the link state @chinese 按链路状态解析的 SDK 输入通道 */
- (TSAIAudioInputChannel)inputChannelWithHeadset:(BOOL)caseConnected;

/** @brief SDK output channel for the link state @chinese 按链路状态解析的 SDK 输出通道 */
- (TSAIAudioOutputChannel)outputChannelWithHeadset:(BOOL)caseConnected;

/** @brief Whether an input option needs the case BLE link @chinese 拾音项是否依赖耳机仓 BLE 链路 */
+ (BOOL)inputOptionRequiresCase:(TSAIChatAudioInputOption)option;

/** @brief Whether an input option needs a system Bluetooth headset @chinese 拾音项是否依赖系统蓝牙耳机 */
+ (BOOL)inputOptionRequiresBluetoothHeadset:(TSAIChatAudioInputOption)option;

/** @brief Whether an output option needs the case BLE link @chinese 播放项是否依赖耳机仓 BLE 链路 */
+ (BOOL)outputOptionRequiresCase:(TSAIChatAudioOutputOption)option;

/** @brief Whether an output option needs a system Bluetooth headset @chinese 播放项是否依赖系统蓝牙耳机 */
+ (BOOL)outputOptionRequiresBluetoothHeadset:(TSAIChatAudioOutputOption)option;

/** @brief Input option that displays an SDK input channel (effective route) @chinese SDK 输入通道（生效路由）对应的显示项 */
+ (TSAIChatAudioInputOption)inputOptionForChannel:(TSAIAudioInputChannel)channel;

/** @brief Output option that displays an SDK output channel (effective route) @chinese SDK 输出通道（生效路由）对应的显示项 */
+ (TSAIChatAudioOutputOption)outputOptionForChannel:(TSAIAudioOutputChannel)channel;

/** @brief Title / short title / subtitle / SDK code / SF Symbol of an input option @chinese 拾音项的标题 / 短名 / 副标 / SDK 名 / 图标 */
+ (NSString *)titleForInputOption:(TSAIChatAudioInputOption)option;
+ (NSString *)shortTitleForInputOption:(TSAIChatAudioInputOption)option;
+ (NSString *)subtitleForInputOption:(TSAIChatAudioInputOption)option;
+ (NSString *)codeForInputOption:(TSAIChatAudioInputOption)option;
+ (NSString *)symbolForInputOption:(TSAIChatAudioInputOption)option;

/** @brief Title / short title / subtitle / SDK code / SF Symbol of an output option @chinese 播放项的标题 / 短名 / 副标 / SDK 名 / 图标 */
+ (NSString *)titleForOutputOption:(TSAIChatAudioOutputOption)option;
+ (NSString *)shortTitleForOutputOption:(TSAIChatAudioOutputOption)option;
+ (NSString *)subtitleForOutputOption:(TSAIChatAudioOutputOption)option;
+ (NSString *)codeForOutputOption:(TSAIChatAudioOutputOption)option;
+ (NSString *)symbolForOutputOption:(TSAIChatAudioOutputOption)option;

@end

NS_ASSUME_NONNULL_END
