//
//  WQATSDKFacade.h
//  WQAITranslateSDK
//
//  SDK 对外唯一入口。请通过本类初始化并获取各业务 Manager，勿直接创建 Manager。
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@class WQATCapability;
@class WQATGlassesAIChatManager;
@class WQATGlassesAIChatConfigManager;
@class WQATNormalTranslateManager;
@class WQATSimultaneousEardanceManager;
@class WQATMeetingMinutesManager;

/// 初始化完成回调。
/// @param success 是否成功（含命中合法本地缓存后立刻成功的情况）
/// @param capability 当前能力开关；失败时可能为 nil
/// @param message 说明文案，便于日志与提示
typedef void(^WQATSDKInitCompletion)(BOOL success, WQATCapability *_Nullable capability, NSString *message);

/// SDK 日志回调。
/// @param type 业务分类标签
/// @param message 日志正文
typedef void(^WQATSDKLogBlock)(NSString *type, NSString *message);

FOUNDATION_EXPORT NSErrorDomain const WQATSDKErrorDomain;

typedef NS_ENUM(NSInteger, WQATSDKErrorCode) {
    /// 尚未完成初始化
    WQATSDKErrorCodeNotInitialized = 1001,
    /// 当前设备未开通对应能力
    WQATSDKErrorCodeFeatureUnsupported = 1002,
    /// 设备未激活（预留）
    WQATSDKErrorCodeDeviceNotActivated = 1003,
};

/// 设备能力开关。初始化成功后可读；能力变更时请以最新 completion / capability 刷新界面。
@interface WQATCapability : NSObject
/// 是否支持眼镜 AI 对话
@property (nonatomic, assign, readonly) BOOL supportAi;
/// 是否支持对话翻译（翻译机）
@property (nonatomic, assign, readonly) BOOL supportTranslation;
/// 是否支持同声传译（耳返）
@property (nonatomic, assign, readonly) BOOL supportSimultaneousInterpretation;
/// 是否支持会议纪要（上传音频并查询生成结果）
@property (nonatomic, assign, readonly) BOOL supportVoiceNoteNew;
/// YES：限量语种；NO：全量语种（默认）。影响翻译机、同传等可选语种范围。
@property (nonatomic, assign, readonly) BOOL supportLimitChinaModel;
@end

@interface WQATSDK : NSObject

/// 初始化 SDK。获取任一业务 Manager 前须先成功调用。
///
/// @param mac 设备 MAC，必传
/// @param appKey 鉴权 appKey，必传
/// @param appSecret 鉴权 appSecret，必传
/// @param bundleId 须与宿主 App 的 Bundle Identifier 一致，必传
/// @param completion 结果回调；有合法缓存时可能先成功，后台刷新后若能力变化可能再次回调
///
/// 换设备请重新初始化。
+ (void)initWithMac:(NSString *)mac
             appKey:(NSString *)appKey
          appSecret:(NSString *)appSecret
           bundleId:(NSString *)bundleId
         completion:(WQATSDKInitCompletion)completion;

/// 是否已完成一次成功初始化（含缓存可用态）。
+ (BOOL)isInitialized;

/// 当前能力开关；未初始化时返回 nil。
+ (nullable WQATCapability *)capability;

/// SDK 版本号（如 @"1.0.2"），与框架 Info.plist 中 CFBundleShortVersionString 一致。
+ (NSString *)sdkVersion;

/// SDK 构建号（如 @"3"），与框架 Info.plist 中 CFBundleVersion 一致。
+ (NSString *)sdkBuild;

/// 是否将 SDK 日志输出到 Xcode 控制台。默认 NO。
+ (void)setConsoleLogEnabled:(BOOL)enabled;

/// 当前是否开启控制台日志。
+ (BOOL)isConsoleLogEnabled;

/// 设置宿主日志回调。与控制台开关相互独立；设置后有日志即回调。
+ (void)setLogBlock:(nullable WQATSDKLogBlock)block;

/// 获取眼镜 AI 对话 Manager。
///
/// 须已初始化且 `capability.supportAi == YES`。
/// 成功返回可用实例；失败返回 nil，并通过 `error` 说明原因（见 WQATSDKErrorCode）。
/// SDK 不含 BLE，设备桥接由宿主完成。
+ (nullable WQATGlassesAIChatManager *)glassesAIChatManagerWithError:(NSError *_Nullable *_Nullable)error;

/// 获取眼镜 AI 对话配置 Manager（语速、多轮、音频格式、是否允许开启 AI 实时会话等）。
///
/// 前置条件同 `glassesAIChatManagerWithError:`。
/// 建议先配置并调用 `launch`，再使用 AI 对话 Manager。
+ (nullable WQATGlassesAIChatConfigManager *)glassesAIChatConfigManagerWithError:(NSError *_Nullable *_Nullable)error;

/// 获取对话翻译（翻译机）Manager。
///
/// 须已初始化且 `capability.supportTranslation == YES`。
/// @param leftIndex 无本地语种缓存时的左侧默认语种 index（如 0=zh-CN）
/// @param rightIndex 无本地语种缓存时的右侧默认语种 index（如 1=en-US）
/// @param transMode 翻译模式；当前仅支持 kWQATTransModeTypeTranslator（值为 2）
/// @param error 失败时返回原因
///
/// 若本地已有语种 index 缓存，将优先使用缓存，上述默认 index 不覆盖；
/// 需要切换语种时，请在获取实例后调用 `updateLeftIndex:rightIndex:`。
/// microsoftAbbr 可能重复，宿主请用 index 标识选中项。
+ (nullable WQATNormalTranslateManager *)normalTranslateManagerWithLeftIndex:(NSInteger)leftIndex
                                                                  rightIndex:(NSInteger)rightIndex
                                                                   transMode:(NSInteger)transMode
                                                                       error:(NSError *_Nullable *_Nullable)error;

/// 兼容旧接口：abbr 转列表中首次匹配的 index，再走 normalTranslateManagerWithLeftIndex:...。
+ (nullable WQATNormalTranslateManager *)normalTranslateManagerWithLeftAbbr:(NSString *)leftAbbr
                                                                rightAbbr:(NSString *)rightAbbr
                                                                transMode:(NSInteger)transMode
                                                                    error:(NSError *_Nullable *_Nullable)error
    __attribute__((deprecated("Use normalTranslateManagerWithLeftIndex:rightIndex:transMode:error: instead")));

/// 获取同声传译（耳返）Manager。
///
/// 须已初始化且 `capability.supportSimultaneousInterpretation == YES`。
/// 仅使用手机麦克风采集（不经 BLE 上行音频）；业务模式固定为同声传译，无需再传 transMode。
/// @param leftIndex 无本地语种缓存时的源语言默认 index
/// @param rightIndex 无本地语种缓存时的目标语言默认 index
/// @param error 失败时返回原因
///
/// 语种缓存规则与对话翻译相同。默认开启 TTS；当前无耳机或蓝牙音频输出时，SDK 会暂缓播放。
/// 与 AI 实时会话不宜同时进行时，请由宿主设置配置项 `allowStartAIRealtimeChat`。
+ (nullable WQATSimultaneousEardanceManager *)simultaneousEardanceManagerWithLeftIndex:(NSInteger)leftIndex
                                                                           rightIndex:(NSInteger)rightIndex
                                                                               error:(NSError *_Nullable *_Nullable)error;

/// 兼容旧接口：abbr 转列表中首次匹配的 index，再走 simultaneousEardanceManagerWithLeftIndex:...。
+ (nullable WQATSimultaneousEardanceManager *)simultaneousEardanceManagerWithLeftAbbr:(NSString *)leftAbbr
                                                                          rightAbbr:(NSString *)rightAbbr
                                                                              error:(NSError *_Nullable *_Nullable)error
    __attribute__((deprecated("Use simultaneousEardanceManagerWithLeftIndex:rightIndex:error: instead")));

/// 获取会议纪要 Manager。
///
/// 须已初始化且 `capability.supportVoiceNoteNew == YES`。
/// 仅支持上传本地 mp3 并查询生成状态，不提供录音能力。
+ (nullable WQATMeetingMinutesManager *)meetingMinutesManagerWithError:(NSError *_Nullable *_Nullable)error;

@end

NS_ASSUME_NONNULL_END
