//
//  WQATGlassesAIChatManager.h
//  WQAITranslateSDK
//
//  Created by jasen on 2026/7/17.
//

#import <Foundation/Foundation.h>
#import "WQATDefine.h"
#import "WQATGlassesAISocketResponseModel.h"
#import "WQATGlassesAIMessageModel.h"
#import "WQATGlassesAIAnswerModel.h"
#import "WQATGlassesAIChatDBModel.h"

NS_ASSUME_NONNULL_BEGIN

#define WQATGlassesAIChatLog @"AIGlasses"

/// 语音识别结果回调。cancel 等场景 message / imagePath 可能为 nil，须显式 nullable，避免 Swift 侧按非空桥接后 EXC_BAD_ACCESS
typedef void(^WQATGlassesAIChatDidReceiveMessageBlock)(WQATGlassesAISpeechState state,
                                                       WQATGlassesAIMessageModel *_Nullable message,
                                                       NSString *_Nullable imagePath);
typedef void(^WQATGlassesAIChatMessageModelBlock)(WQATGlassesAIMessageModel *_Nullable message);
typedef void(^WQATGlassesAIChatAnswerModelBlock)(WQATGlassesAIAnswerModel *_Nullable answer);
typedef void(^WQATGlassesAIChatDBModelBlock)(WQATGlassesAIChatDBModel *_Nullable model);
/// 接收到了 AI 回应 TTS 的音频流；参数为音频 NSData（非模型）
typedef void(^WQATGlassesAIChatAudioDataBlock)(NSData *_Nullable audioData);

@interface WQATGlassesAIChatManager : NSObject

#pragma mark - UI / Result Callbacks

/// socket状态变更block
@property (nonatomic, copy, nullable) WQATIntegerBlock socketConnectStateBlock;

/// 接收到语音消息，第一个参数为 WQATGlassesAISpeechState，第二个参数为 WQATGlassesAIMessageModel，第三个参数为 imagePath
@property (nonatomic, copy, nullable) WQATGlassesAIChatDidReceiveMessageBlock didReceiveMessageBlock;
/// AI打断时，上一轮用户提问未识别完成，需要丢弃掉用户提问block；参数为 WQATGlassesAIMessageModel
@property (nonatomic, copy, nullable) WQATGlassesAIChatMessageModelBlock discardOnInterruptDuringRecognitionBlock;
/// 接收到了AI聊天回应文本；参数为 WQATGlassesAIAnswerModel
@property (nonatomic, copy, nullable) WQATGlassesAIChatAnswerModelBlock didReceiveChatMessageBlock;
/// 接收到了AI回应TTS的音频流；参数为 NSData
@property (nonatomic, copy, nullable) WQATGlassesAIChatAudioDataBlock didReceiveDataBlock;
/// 数据库更新回调；参数为 WQATGlassesAIChatDBModel（最新一条消息：用户提问、时间、AI回答；存储到数据库成功后，接入的UI层要根据最终存到数据库中的数据进行刷新）
@property (nonatomic, copy, nullable) WQATGlassesAIChatDBModelBlock didUpdateDBModelBlock;

/// 后台是否在播报AI回答<正在播报AI回答的音频>
@property (nonatomic, assign, readonly) BOOL isPlaying;
/// 用户主动 quit 后仍在播告别 TTS，此时应忽略设备 stopAudio 回包，避免打断播报
@property (nonatomic, assign, readonly) BOOL shouldIgnoreDeviceStopDuringQuitTTS;
/// 后台AI播报完成
@property (nonatomic, copy, nullable) dispatch_block_t playEndBlock;

/// 后台是否在进行AI对话<用户问题开始识别startSpeechRecognition到AI回答的音频结束audioEnd>
@property (nonatomic, assign, readonly) BOOL isInBackgroundAIChat;

/// 是否在录音识别中<AI对话中> startAiAsr 和 stopAiAsr 来判断
@property (nonatomic, assign, readonly) BOOL isInAiAsr;
/// AI对话状态变化
@property (nonatomic, copy, nullable) WQATIntegerBlock aiAsrStateChangeBlock;

/// 是否静音播放，默认 NO；也可用 setMutedState: 更新
@property (nonatomic, assign) BOOL muteChatState;

#pragma mark - Lifecycle Blocks

/// 初始化 Manager（socket 等）。installDefaultDeviceInboundBlocks 会装默认实现 = [self launch]。
/// 宿主开「可被设备唤醒」能力时调用（设备已连接且 supportAi 时可调）。
@property (nonatomic, copy, nullable) dispatch_block_t launchAIGlassesManagerBlock;

#pragma mark - Device Bridge Blocks（BLE → AI 入向：宿主把 BLE 回调接到这些 block）

/// BLE openAiAssistant → 此 block。默认 = startGlassesAiAssistant（开一轮眼镜通道识别）。
@property (nonatomic, copy, nullable) dispatch_block_t startGlassesAiAssistantBlock;
/// 设备发送 AI 音频；Manager 内部会装处理实现，宿主 BLE 推流时调用此 block（PCM/Opus 均走这里）。
@property (nonatomic, copy, nullable) WQATIdBlock glassesSendAiAudioBlock;
/// App 调用设备 AI 拍照识物（出向，宿主接到 letDeviceTakePhotoForAi；WiFi 占用时可改调 stopAudioSendAiAssistantBlock）
@property (nonatomic, copy, nullable) dispatch_block_t glassesTakePhotoForAiBlock;
/// 设备发送 AI 图片数据（入向）
@property (nonatomic, copy, nullable) WQATIdBlock glassesSendAiImageBlock;
/// 设备主动发起拍照识图（入向）。默认 = startGlassesActivelyImageRecognition。
@property (nonatomic, copy, nullable) dispatch_block_t glassesActivelyImageRecognitionBlock;

#pragma mark - Playback & Session Blocks

/// App说完话了并开始等待回复（不分单论和多轮）
@property (nonatomic, copy, nullable) dispatch_block_t appDidEndChatAndWaitResponBlock;
/// App真正开始tts播报（不分单论和多轮）
@property (nonatomic, copy, nullable) dispatch_block_t appRealBeginTTSPlayBlock;
/// App开始后台AI播报(支持边录边播的不用处理；不支持边录边播的此时需要，暂停设备录音)
@property (nonatomic, copy, nullable) dispatch_block_t appBeginPlayTtsBlock;
/// App结束后台AI播报(支持边录边播的不用处理；不支持边录边播的此时需要，开启设备录音)
@property (nonatomic, copy, nullable) dispatch_block_t appStopPlayTtsBlock;
/// 【出向】App→设备退出 AI 态。宿主接到 BLE appStopAiChat。≠ stopAudio，≠ 关 socket。
@property (nonatomic, copy, nullable) dispatch_block_t appStopGlassesAiChat;
/// 【关能力】拆后台会话/关 socket。默认 = stopRealtimeAIChat。宿主关可唤醒时应调此 block，并清空 BLE 的 open/stopAudio 接线。
@property (nonatomic, copy, nullable) dispatch_block_t appStopRealtimeAIChatBlock;
/// 【停麦】BLE stopAudio / VAD 结束 → 此 block。只停本轮上送、等回答。默认：单轮 stopGlassesAiAssistant；多轮(isDuplexModeChat) stopGlassesDuplexAiChat。宿主 WiFi 占用时也可反向调用。≠ 关 socket，≠ appStopGlassesAiChat。
@property (nonatomic, copy, nullable) dispatch_block_t stopAudioSendAiAssistantBlock;
/// App结束后台AI播报，设备端返回结果
@property (nonatomic, copy, nullable) WQATBoolBlock appStopPlayTtsResultBlock;

#pragma mark - AI Command Blocks

/// AI 定制闹钟指令；value 为后台 make_clock 指令的原始 queryDesc
@property (nonatomic, copy, nullable) WQATIdBlock makeClockBlock;
/// AI 定制日程指令；value 为后台 make_itinerary 指令的原始 queryDesc
@property (nonatomic, copy, nullable) WQATIdBlock makeItineraryBlock;
/// AI指令拍照
@property (nonatomic, copy, nullable) dispatch_block_t glassesTakePhotoForNormalBlock;
/// AI指令录像 开启/停止
@property (nonatomic, copy, nullable) WQATBoolBlock glassesRecordVideoBlock;
/// AI指令切换音乐 下一首/上一首
@property (nonatomic, copy, nullable) WQATBoolBlock glassesTrackNextMusicBlock;
/// AI指令播放音乐 播放/暂停
@property (nonatomic, copy, nullable) WQATBoolBlock glassesPlayMusicBlock;
/// AI指令音量调整 减小/增加
@property (nonatomic, copy, nullable) WQATBoolBlock glassesDownVolumeBlock;
/// AI指令电话 接听/拒接
@property (nonatomic, copy, nullable) WQATBoolBlock glassesAnswerCallBlock;
/// AI指令录音 开启/停止
@property (nonatomic, copy, nullable) WQATBoolBlock glassesRecordAudioBlock;
/// 未匹配到已知 general_command 时的兜底；value 为整包 NSDictionary（含 content / queryDesc 等）
@property (nonatomic, copy, nullable) WQATIdBlock generalCommandBlock;

#pragma mark - API

/// 请通过 [WQATSDK glassesAIChatManagerWithError:] 获取实例。
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
- (id)copy NS_UNAVAILABLE;
- (id)mutableCopy NS_UNAVAILABLE;

/// 启动 AI 对话模块，并安装设备入向默认回调（可在覆盖前先调用）。
- (void)launch;
/// 安装入向默认回调（开麦、停麦、识图、结束实时会话等）。
/// 出向能力（TTS 播报通知、通知设备退出 AI、拍照/录像/录音指令等）须由宿主接到 BLE，不会在此安装。
/// 配置 Manager 的 launch 也会调用本方法。
- (void)installDefaultDeviceInboundBlocks;
/// 停止实时 AI 会话并关闭连接（关闭可被唤醒能力时调用）。
- (void)stopRealtimeAIChat;
/// 在会话进行中按条件结束当前轮（超时、打断等）。不同于停麦，也不同于 stopRealtimeAIChat。
- (void)endAIRealtimeChatIfNeeded;
/// 按时间升序查询全部历史记录（宿主历史列表用此 API；勿直接访问内部 DBStore）
- (NSArray<WQATGlassesAIChatDBModel *> *)queryAllHistory;
/// 删除指定 timestamp 的历史记录，并同步当前内存历史；同时删除 playAudioPath / imageSourcePath 对应本地文件（若存在）
- (BOOL)deleteHistoryWithTimestamp:(NSString *)timestamp;
/// 删除指定历史模型，并同步当前内存历史；同时删除关联音频/图片文件（若存在）
- (BOOL)deleteHistoryModel:(WQATGlassesAIChatDBModel *)model;
/// 清空全部历史记录，并同步当前内存历史；同时删除各条关联音频/图片文件（若存在）
- (BOOL)deleteAllHistory;

/// 眼镜-开启一轮AI聊天
- (void)startGlassesAiAssistant;
/// 眼镜-结束一轮AI聊天<设备vad时才调用>
- (void)stopGlassesAiAssistant;
/// 眼镜-结束多轮AI聊天
- (void)stopGlassesDuplexAiChat;
/// 眼镜-主动发起拍照识图
- (void)startGlassesActivelyImageRecognition;

/// 停止后台播报
- (void)stopPlay;
/// App停止设备AI聊天
- (void)stopAppAIChat;

/// 设置是否静音播放（同步更新 muteChatState）
- (void)setMutedState:(BOOL)state;

@end

NS_ASSUME_NONNULL_END
