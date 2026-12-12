//
//  WQATGlassesAIChatConfigManager.h
//  WQAITranslateSDK
//
//  眼镜 AI 对话静态配置。请通过 [WQATSDK glassesAIChatConfigManagerWithError:] 获取实例。
//

#import "WQATDefine.h"

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, WQATGlassesAICommandReplyPolicy) {
    /// 普通 AI 对话：AI 指令后按常规文本/音频回复流程处理
    WQATGlassesAICommandReplyPolicyNormal = 0,
    /// AI 指令收到文字回复后直接结束 AI 对话
    WQATGlassesAICommandReplyPolicyEndChatAfterCommand,
    /// AI 指令收到文字回复后跳过 TTS 播放，进入下一轮对话
    WQATGlassesAICommandReplyPolicyNextTurnAfterCommand
};

/// AI 对话静态配置（宿主可配）。设备桥接与会话回调见 WQATGlassesAIChatManager。
@interface WQATGlassesAIChatConfigManager : NSObject

#pragma mark - Access

/// 是否允许开启核心 AI 对话，默认 YES；设置为 NO 时会主动结束当前 AI 对话
@property (nonatomic, assign) BOOL allowStartAIRealtimeChat;

#pragma mark - Language

/// 语言上传的类型，默认 3；0 - 不上传语言，1 - 上传用户自己在眼镜ai界面设置的语言，2 - 上传app的语言简称，3 - 上传app的语言全称
@property (nonatomic, assign) NSInteger uploadLanType;
/// App 当前界面语言，示例：zh-Hans-CN / en-US；为空时回退到 NSLocale preferredLanguages
@property (nonatomic, copy, nullable) NSString *appLanguageCode;

#pragma mark - Audio

/// 语速，默认 1.0
@property (nonatomic, assign) CGFloat voiceSpeed;
/// 是否不播放AI回答完成的提示音，多轮模式，默认NO播放
@property (nonatomic, assign) BOOL isNotPlayAiAnsweredMusic;
/// 是否不播放AI对话中的所有提示音，包括思考、回答完成、超时等，默认NO播放
@property (nonatomic, assign) BOOL isNotPlayAllPromptTone;
/// 上传的数据是否是裸的opus数据，默认NO传pcm
@property (nonatomic, assign) BOOL rawOpus;
/// 上传的数据裸的opus数据是否需要后台转为pcm（因为部分设备opus发送的不均匀导致部分问题，转为pcm能优化部分问题）
@property (nonatomic, assign) BOOL isNeedOpusToPcm;

#pragma mark - Chat Mode

/// 是否是多轮对话模式(使用后台多模态大模型Vad进行断句)
@property (nonatomic, assign) BOOL isDuplexModeChat;
/// 是否是设备长录音模式(支持边录边播)
@property (nonatomic, assign) BOOL isDeviceLongVoice;
/// 是否是后台模型断句，并且是一问一答模式; YES时AI播报完不在进入下一轮，需要用户重新唤醒
@property (nonatomic, assign) BOOL isSingleTurnMode;
/// 用于是否支持连续说话(支持边录边播的设备：打开后可以随时打断AI，进行下一轮对话；关闭后等AI回答完才能打断AI，然后才能继续说话)
@property (nonatomic, assign) BOOL continuousChat;
/// AI等待语音识别超时时间(不传时默认10秒，使用后台多模态大模型Vad进行断句时有效)
@property (nonatomic, assign) NSTimeInterval pendingAiTranscribeTimeout;
/// AI聊天等待后台回答超时时间，默认30秒
@property (nonatomic, assign) NSTimeInterval aiChatAnswerTimeout;
/// 多轮模式，不是长录音，开启下一轮的延时时间，默认0.2秒
@property (nonatomic, assign) NSTimeInterval startDuplexModeNextChatDelayTime;
/// AI 指令回复策略，默认 Normal；用于控制指令后是否跳过音频并结束/进入下一轮
@property (nonatomic, assign) WQATGlassesAICommandReplyPolicy commandReplyPolicy;
/// 是否支持开启AI对话打断上一轮对话时，若用户问题还在识别中时丢掉已识别的问题，默认YES支持
@property (nonatomic, assign) BOOL isSupportDiscardOnInterruptDuringRecognition;
/// 支持历史记录上传，上下文对话(关联10条)，默认YES支持
@property (nonatomic, assign) BOOL supportHistory;

#pragma mark - Capabilities

/// 是否不支持AI识图，默认NO支持
@property (nonatomic, assign) BOOL isNotSupportAIPictureRecognition;
/// 连接经典时候ai对话才播放声音，默认NO
@property (nonatomic, assign) BOOL connectedClassicBTWithPlay;
/// 开启ai音频时候是否不允许播放音乐，默认NO允许
@property (nonatomic, assign) BOOL canStopMusicWithAIchat;

/// 请通过 [WQATSDK glassesAIChatConfigManagerWithError:] 获取实例。
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
- (id)copy NS_UNAVAILABLE;
- (id)mutableCopy NS_UNAVAILABLE;

/// 应用配置并准备 AI 对话（含安装设备入向默认回调）。
- (void)launch;

@end

NS_ASSUME_NONNULL_END
