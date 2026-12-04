#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Device-side AI scenes independent from firmware bit positions
 * @chinese 与固件 bit 位置解耦的设备端 AI 场景
 */
typedef NS_ENUM(NSUInteger, TSAIDeviceAIScene) {
    /// @brief Invalid device scene @chinese 非法设备场景
    TSAIDeviceAISceneInvalid = 0,
    /// @brief Chat scene @chinese 对话场景
    TSAIDeviceAISceneChat = 1,
    /// @brief AI recording scene @chinese AI 录音场景
    TSAIDeviceAISceneRecording = 2,
    /// @brief Call recording scene @chinese 通话录音场景
    TSAIDeviceAISceneCallRecording = 3,
    /// @brief Standard translation scene @chinese 标准翻译场景
    TSAIDeviceAISceneTranslation = 4,
    /// @brief Ride-hailing scene @chinese 打车场景
    TSAIDeviceAISceneRideHailing = 5,
    /// @brief Watch-face scene @chinese 表盘场景
    TSAIDeviceAISceneWatchFace = 6,
    /// @brief Question-answer scene @chinese 问答场景
    TSAIDeviceAISceneQuestionAnswer = 7,
    /// @brief Self-side conversation translation @chinese 对话翻译自身侧
    TSAIDeviceAISceneTranslationSelf = 8,
    /// @brief Peer-side conversation translation @chinese 对话翻译对方侧
    TSAIDeviceAISceneTranslationPeer = 9,
};

/**
 * @brief Side that initiates a device-coordinated AI session
 * @chinese 发起设备协同 AI 会话的一侧
 */
typedef NS_ENUM(NSUInteger, TSAISessionInitiator) {
    /// @brief Invalid session initiator @chinese 非法会话发起方
    TSAISessionInitiatorInvalid = 0,
    /// @brief App initiates the device session @chinese App 发起设备会话
    TSAISessionInitiatorApp = 1,
    /// @brief Device initiates the session @chinese 设备发起会话
    TSAISessionInitiatorDevice = 2,
};

/**
 * @brief Voice-translation mode independent from a device Provider
 * @chinese 与设备 Provider 解耦的语音翻译模式
 */
typedef NS_ENUM(NSInteger, TSAIVoiceTranslationMode) {
    /// @brief Invalid translation mode @chinese 非法翻译模式
    TSAIVoiceTranslationModeInvalid = -1,
    /// @brief Standard one-way translation @chinese 标准单向翻译
    TSAIVoiceTranslationModeStandard = 0,
    /// @brief Self-side conversation utterance @chinese 对话翻译自身发言
    TSAIVoiceTranslationModeConversationSelf = 1,
    /// @brief Peer-side conversation utterance @chinese 对话翻译对方发言
    TSAIVoiceTranslationModeConversationPeer = 2,
};

/**
 * @brief Party that supplies PCM audio to an AI recording session
 * @chinese AI 录音会话的音频提供方
 */
typedef NS_ENUM(NSInteger, TSAIAudioRecordInputSource) {
    TSAIAudioRecordInputSourceDevice = 0, ///< Device supplies audio / 设备提供音频
    TSAIAudioRecordInputSourceApp = 1     ///< Host App supplies PCM / 宿主 App 提供 PCM
};

/**
 * @brief Audio input channels available to an AI session
 * @chinese AI 会话可使用的音频输入通道
 */
typedef NS_ENUM(NSInteger, TSAIAudioInputChannel) {
    /// @brief Unknown input channel @chinese 未知输入通道
    TSAIAudioInputChannelUnknown = -1,
    /// @brief Let the provider resolve the input channel @chinese 由服务方解析输入通道
    TSAIAudioInputChannelAutomatic = 0,
    /// @brief Built-in microphone PCM @chinese 系统内置麦克风 PCM
    TSAIAudioInputChannelBuiltInMic = 1,
    /// @brief Bluetooth HFP/SCO microphone @chinese 蓝牙 HFP/SCO 麦克风
    TSAIAudioInputChannelSCO = 2,
    /// @brief Device Opus data decoded to PCM @chinese 设备 Opus 数据解码后的 PCM
    TSAIAudioInputChannelOpus = 3,
    /// @brief No audio capture (text-only round) @chinese 不采集音频（纯文本轮次）
    TSAIAudioInputChannelNone = 4,
    /// @brief Explicit host-supplied PCM without SDK microphone capture @chinese 宿主显式提供PCM，不由SDK打开麦克风
    TSAIAudioInputChannelExternalPCM = 5,
};

/**
 * @brief Audio output channels available to an AI session
 * @chinese AI 会话可使用的音频输出通道
 */
typedef NS_ENUM(NSInteger, TSAIAudioOutputChannel) {
    /// @brief Unknown output channel @chinese 未知输出通道
    TSAIAudioOutputChannelUnknown = -1,
    /// @brief Do not synthesize or play audio @chinese 不合成且不播放音频
    TSAIAudioOutputChannelNone = 0,
    /// @brief Let the provider resolve the output channel @chinese 由服务方解析输出通道
    TSAIAudioOutputChannelAutomatic = 1,
    /// @brief Built-in speaker @chinese 系统内置扬声器
    TSAIAudioOutputChannelBuiltInSpeaker = 2,
    /// @brief Bluetooth HFP/SCO output @chinese 蓝牙 HFP/SCO 输出
    TSAIAudioOutputChannelSCO = 3,
    /// @brief Bluetooth A2DP output @chinese 蓝牙 A2DP 输出
    TSAIAudioOutputChannelA2DP = 4,
    /// @brief PCM sent through the device data channel @chinese 通过设备数据通道下发的 PCM
    TSAIAudioOutputChannelOpus = 5,
    /// @brief Follow the current system media output without enforcing a port type
    /// @chinese 跟随系统当前媒体输出，不强制手机扬声器或蓝牙端口，也不改变输入通道
    TSAIAudioOutputChannelSystemDefault = 6,
};

/**
 * @brief Policy applied when a requested route is unavailable
 * @chinese 请求路由不可用时采用的策略
 */
typedef NS_ENUM(NSInteger, TSAIAudioRouteUnavailablePolicy) {
    /// @brief Fail without changing either channel @chinese 不修改任一通道并直接失败
    TSAIAudioRouteUnavailablePolicyFail = 0,
    /// @brief Resolve another complete automatic route @chinese 重新解析另一条完整自动路由
    TSAIAudioRouteUnavailablePolicyUseAutomaticRoute = 1,
};

NS_ASSUME_NONNULL_END
