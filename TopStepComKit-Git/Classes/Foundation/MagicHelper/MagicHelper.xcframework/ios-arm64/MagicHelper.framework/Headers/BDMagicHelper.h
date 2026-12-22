
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#import "ASRRequestBody.h"
#import "TTSRequestBody.h"
#import "ChatRequestBody.h"
#import "ChatPictureRequestBody.h"
#import "TranslateRequestBody.h"
#import "HealthQABody.h"
#import "HealthAnalysisBody.h"

#import "ChatIntlRequestBody.h"
#import "ChatPictureIntlRequestBody.h"
#import "IntlAudioInput.h"

#import "AIMusicRequestBody.h"

#import "AIGCV3RequestBody.h"
#import "ASRFileIntlRequestBody.h"

#import "ChatRequestBodyV2.h"
#import "SimultInterpretationRequestBody.h"
#import "MeetingSummaryRequestBody.h"
#import "MeetingSummaryV2RequestBody.h"

#import "MagicHelperError.h"
#import "MagicRecognitionSession.h"
#import "MagicTextSession.h"
#import "RecognitionImageBody.h"
#import "TranslationImageBody.h"
#import "SimultInterpretationV2RequestBody.h"
#import "SimultInterpretationV5RequestBody.h"
#import "SimultInterpretationV5Capabilities.h"
#import "ASRLongFileIntlRequestBody.h"
#import "TranslationImageBodyV2.h"

NS_ASSUME_NONNULL_BEGIN

@protocol MagicHelperDelegate <NSObject>

@optional

/// 初始化结果回调
/// - Parameters:
///   - result: result != nil 即为校验通过
///   result = @{@"useArea":@(1:国内 2:海外), @"support_langure":@"zh_cn,....", @"ttsConfig":@[@{language = "zh_cn";vcn = xiaoyan;}]}
/// 调用方需要根据useArea字段来区分调用方法
- (void)didReceiveInitResult:(nullable NSDictionary *)result error:(nullable NSError *)error;

/// 文本转语音结果回调
/// - Parameters:
///   - result: @{@"url":@"本地文件路径", @"qid":@"请求id"}
- (void)didReceiveTTSResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 实时语音转文本结果回调，该方法会多次回调
- (void)didReceiveStreamAsrResponse:(NSDictionary *)result error:(nullable NSError *)error;

/// 语音文件转文本结果回调
- (void)didReceiveFileAsrResponse:(NSDictionary *)result error:(nullable NSError *)error;

/// chat结果回调
/// 如果是流式该方法会多次回调
- (void)didReceiveChatResponse:(NSDictionary *)result error:(nullable NSError *)error;

/// AI Image结果回调
/// - discussion: 从请求图片到回调耗时比较久，请耐心等待回调。
- (void)didReceiveAIImageResult:(NSDictionary *)images error:(nullable NSError *)error;

/// AI Image Style结果回调
- (void)didReceiveAIStyleResult:(nullable NSArray *)styles error:(nullable NSError *)error;

/// 翻译结果回调
- (void)didReceiveTranslateResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 健康问答结果回调
- (void)didReceiveHealthQAResult:(nullable NSDictionary *)result error:(nullable NSError *)error;

/// 健康数据分析结果回调
- (void)didReceiveHealthAnalysisResult:(nullable NSDictionary *)result error:(nullable NSError *)error;

/// 海外版TTS回调
/// result: @{@"url":@"本地文件路径", @"qid":@"请求id", @"tid":@"xxxx"}
- (void)didReceiveIntlTTSResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 海外版实时语音识别回调，该方法会多次回调
- (void)didReceiveIntlASRResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 海外版语音文件识别回调
- (void)didReceiveIntlFileASRResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 长语音文件转文本结果回调
- (void)didReceiveIntlLongFileASRResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 海外版gpt回调,该方法会多次回调
- (void)didReceiveIntlGptResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 海外版aigc回调
- (void)didReceiveIntlAigcResult:(NSDictionary *)result error:(nullable NSError *)error;

/// aigc升级接口回调
- (void)didReceiveAigcV3Result:(NSDictionary *)result error:(nullable NSError *)error;

/// aigcStyle升级接口回调
- (void)didReceiveAigcV3StylesResult:(nullable NSArray *)styles error:(nullable NSError *)error;

/// AI音乐回调
- (void)didReceiveAIMusicResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 获取支持的大模型回调
- (void)didReceiveSupportedModelTypes:(nullable NSArray *)types error:(nullable NSError *)error;

/// 国内大模型回调,该方法会多次回调
- (void)didReceiveModelV2Result:(NSDictionary *)result error:(nullable NSError *)error;

/// 同声传译回调
- (void)didReceiveSimultInterpretationResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 会议纪要回调
- (void)didReceiveSummaryResult:(NSDictionary *)result error:(nullable NSError *)error;

/// 会议纪要v2回调
- (void)didReceiveSummaryV2Result:(NSDictionary *)result error:(nullable NSError *)error;

/// 会议纪要v2模版回调
- (void)didReceiveSummaryTemplates:(nullable NSArray *)Templates error:(nullable NSError *)error;

/// 图片识别回调
- (void)didReceiveRecognitionImage:(NSDictionary *)result error:(nullable NSError *)error;

/// 图片翻译回调
- (void)didReceiveTranslationImage:(NSDictionary *)result error:(nullable NSError *)error;

/// 图片翻译V2回调
- (void)didReceiveTranslationImageV2:(NSDictionary *)result error:(nullable NSError *)error;
@end

/// 设备类型
typedef NSString * MagicDeviceType NS_STRING_ENUM;
/// 手表
FOUNDATION_EXPORT MagicDeviceType const MagicDeviceWatch;
/// 眼镜
FOUNDATION_EXPORT MagicDeviceType const MagicDeviceGlass;
/// 耳机
FOUNDATION_EXPORT MagicDeviceType const MagicDeviceEarphone;

/// TTS流回调
typedef void(^MGTTSOnAudioChunk)(NSDictionary *chunk);
///
typedef void(^MGCompletionHandler)(NSDictionary *result, NSError * _Nullable error);

/// 支持语言查询的功能类型；不是语言代码。
typedef NS_ENUM(NSInteger, MGSupportLanguageType) {
    MGSupportLanguageTypeSimultaneous = 0,/**< 同传 */
    MGSupportLanguageTypeRecording = 1,/**< ASR */
    MGSupportLanguageTypeTranslation = 2,/**< 文本翻译 */
    MGSupportLanguageTypeTTS = 5,/**< TTS */
};

/// 服务端支持语言记录，字段原样返回，不归一化 code/targetCode、不自动过滤或排序。
@interface MGSupportedLanguage : NSObject

@property (nonatomic, strong, readonly, nullable) NSNumber *languageId;
@property (nonatomic, copy, readonly) NSString *type;
/// 客户端语言代码；语音能力使用 BCP 47 区域语言代码，例如 zh-CN、en-US。
@property (nonatomic, copy, readonly) NSString *code;
/// 可空；展示时可回退到 code。
@property (nonatomic, copy, readonly, nullable) NSString *name;
/// 后端调用第三方的代码，如 zh-Hans；不应与客户端 code 混用。
@property (nonatomic, copy, readonly, nullable) NSString *targetCode;
/// 服务端可选提示词。
@property (nonatomic, copy, readonly, nullable) NSString *prompt;
/// 1=启用，0=禁用；nil 表示服务端未提供。
@property (nonatomic, strong, readonly, nullable) NSNumber *status;
@property (nonatomic, strong, readonly, nullable) NSNumber *sortOrder;
@property (nonatomic, copy, readonly, nullable) NSString *remark;

@end

/// 管理类
@interface BDMagicHelper : NSObject

/// delegate
/// - See: BDHelperDelegate
@property (nonatomic, weak) id<MagicHelperDelegate> delegate;

/// 是否是测试环境，默认NO（商用）
/// 切换环境需要重新初始化
@property (nonatomic, assign) BOOL isTestEnv;

/// 是否开启日志,默认NO
@property (nonatomic, assign) BOOL logEnable;

/// 是否开启海外版GPT测试链接， 默认NO
@property (nonatomic, assign) BOOL isTestIntlGPT;

/// 多模态实例
@property (nonatomic, strong) MagicRecognitionSession *recognitionSession;

/// 纯文本大模型会话实例
@property (nonatomic, strong) MagicTextSession *textSession;

/// 是否支持多模态(初始化SDK接口后有效)
@property (nonatomic, assign, readonly) BOOL isSupportMultiModelAi;

/// 单例
+ (instancetype)share;

/// 创建独立实例。调用方强持有并复用同一实例完成鉴权、业务调用和取消。
+ (instancetype)createInstance;

/// 结束独立实例的任务及会话。可重复调用，对 share 无效。再次使用请创建新实例。
- (void)invalidate;

/// 查询当前设备支持的多模态语言。原 AILanguageCodeUtil 类方法仍读取默认设备。
- (NSArray<NSDictionary *> *)multimodalLanguages;

/// Forward UIApplicationDelegate's background URLSession event callback here.
/// Returns NO for a session owned by another SDK. In-memory callbacks survive suspension, not process termination.
- (BOOL)handleEventsForBackgroundURLSession:(NSString *)identifier
                        completionHandler:(void (^)(void))completionHandler;

/// 初始化SDK
/// mac:设备mac地址
/// channel:渠道ID,由服务器分配
/// - Discussion: 该方法必须先调用，不然其它方法会出错，每次切换设备都需要调用
- (void)initMagicWithMac:(NSString *)mac
                 channel:(NSString *)channel __attribute__((deprecated("请使用 initMagicWithUerId:mac:channel:deviceType: 替代")));
/// 初始化SDK
- (void)initMagicWithUerId:(NSString *)userid
                       mac:(NSString *)mac
                   channel:(NSString *)channel
                deviceType:(MagicDeviceType)type __attribute__((deprecated("请使用 initMagicWithUerId:mac:channel:deviceType:language 替代")));

/// 初始化SDK
/// - Parameters:
///   - userid: 接入APP的userid
///   - mac: 设备mac地址
///   - channel: 渠道ID,由服务器分配
///   - type: 设备类型
- (void)initMagicWithUerId:(NSString *)userid
                       mac:(NSString *)mac
                   channel:(NSString *)channel
                deviceType:(MagicDeviceType)type
                  language:(nullable NSString *)language;

/// 文本转语音
- (void)text2Audio:(TTSRequestBody *)body __attribute__((deprecated("请使用 intlTtsV2: 或 intlTtsV3:onAudioChunk:completion: 替代")));

/// 语音转文本
/// 音频文件转文本 body.data设置为整个音频文件
- (void)audio2Text:(ASRRequestBody *)body __attribute__((deprecated("请使用 intlFileAsr: 替代")));

/// 音频流转文本 body.data为实时音频流
- (void)audioStream2Text:(ASRRequestBody *)body __attribute__((deprecated("请使用 intlAsr: 替代")));

/// chat gpt
- (void)chatWithBody:(ChatRequestBody *)body __attribute__((deprecated("请使用 chatWithBodyV2: 替代")));

/// 国内大模型
/// ChatRequestBody.type可选大模型
- (void)chatWithBodyV2:(ChatRequestBodyV2 *)body;

/// AI image
- (void)aiImageWithBody:(ChatPictureRequestBody *)body __attribute__((deprecated("请使用 aigcV3: 替代")));

/// 获取AI image场景
- (void)aiStyle __attribute__((deprecated("请使用 aigcV3Styles: 替代")));

/// 翻译
/// 支持语种见：https://docs.qq.com/sheet/DWXhuY3dsTU11akts?tab=BB08J2
- (void)translateWithBody:(TranslateRequestBody *)body;

/// 海外版语音文件识别
/// - Parameter path: 语音文件路径
/// 支持语种：https://docs.qq.com/document/DWWZBY0dObHVNamFI?nlc=1&_bid=1&client=drive_file&tab=v3qifl
- (void)intlFileAsr:(ASRFileIntlRequestBody *)body;

/// 海外版长语音文件识别
/// 带说话人分离、时间点
/// 音频数据长度小于 2 小时且大小小于 300 MB
/// 支持语种：https://docs.qq.com/document/DWWZBY0dObHVNamFI?nlc=1&_bid=1&client=drive_file&tab=v3qifl
- (void)intlLongFileAsr:(ASRLongFileIntlRequestBody *)body;

/// 海外版语音识别(asr)
/// 支持语种：https://docs.qq.com/document/DWWZBY0dObHVNamFI?nlc=1&_bid=1&client=drive_file&tab=v3qifl
- (nullable IntlAudioInput *)intlAsr:(ASRIntlRequestBody *)body;

/// 海外内部 ASR：仅支持 PCM 16000Hz、16bit、单声道、小端序。
/// 持续通过 IntlAudioInput 写入音频，sendFinish 后提交整段音频识别。
/// 成功时 didReceiveIntlASRResult:error: 依次回调 status 2 和 status 3。
- (nullable IntlAudioInput *)startInternalAsrOverseas:(ASRIntlRequestBody *)body;

/// 海外版语音合成(tts)
/// 支持语种：https://docs.qq.com/document/DWWZBY0dObHVNamFI?nlc=1&_bid=1&client=drive_file&tab=v3qifl
- (void)intlTts:(TTSIntlRequestBody *)body __attribute__((deprecated("请使用 intlTtsV2: 或 intlTtsV3:onAudioChunk:completion: 替代")));

/// 海外tts v2版本
/// 支持语种：https://docs.qq.com/document/DWWZBY0dObHVNamFI?nlc=1&_bid=1&client=drive_file&tab=v3qifl
- (void)intlTtsV2:(TTSIntlRequestBody *)body;

/// 海外版aigc (aigc)
- (void)intlAigc:(ChatPictureRequestBody *)body __attribute__((deprecated("请使用 aigcV3: 替代")));

/// 海外版gpt
- (void)intlGpt:(GptIntlRequestBody *)body;

/// 海外版gpt（asr/文本 + gpt + tts?）
- (nullable IntlAudioInput *)startWithGptIntl:(ChatIntlRequestBody *)body;

/// 海外版aigc (asr/文本 + aigc)
- (nullable IntlAudioInput *)startWithAigcIntl:(ChatPictureIntlRequestBody *)body;

/// 海外版aigc (asr/文本 + aigc) 补充方法，用来确认语音识别文本
/// 该方法在ChatPictureIntlRequestBody.confirmText = YES时生效
/// - Parameters:
///   - qid: startWithAigcIntl对应的qid
///   - text: 确认好的文本，该文本必须是中、英文
/// - Return: YES则表示流程继续，返回NO则表示未找到该qid的任务
- (BOOL)aigcIntlContinueWithQid:(NSString *)qid text:(NSString *)text tid:(NSString *)tid;

/// 海外版aigc (asr/文本 + aigc) 补充方法，如果对识别文本不满意可以调改方法取消本次aigc任务
/// - Parameter qid: aigc任务id
- (void)aigcIntlCancelWithQid:(NSString *)qid;

/// aigc v3版本,不分国内、海外
- (void)aigcV3:(AIGCV3RequestBody *)body;

/// 新版本AIGC场景
/// language: 返回的数据将翻译到目标语种，不传则默认中文
/// 例如英语：en
- (void)aigcV3Styles:(nullable NSString *)language;

/// 获取支持大模型类型列表
- (void)getSupportedModelTypes;

/// 查询支持语言列表
- (void)fetchSupportedLanguagesWithType:(MGSupportLanguageType)type
                              completion:(void (^)(NSArray<MGSupportedLanguage *> * _Nullable languages,
                                                   NSError * _Nullable error))completion;

/// 查询支持语言列表，可指定超时时间（秒），timeout 必须大于 0。
- (void)fetchSupportedLanguagesWithType:(MGSupportLanguageType)type
                                timeout:(NSTimeInterval)timeout
                              completion:(void (^)(NSArray<MGSupportedLanguage *> * _Nullable languages,
                                                   NSError * _Nullable error))completion;

/// 同声传译v1
/// 回调见- (void)didReceiveSimultInterpretationResult:(NSDictionary *)result error:(nullable NSError *)error;
- (nullable IntlAudioInput *)simultInterpretationWithBody:(SimultInterpretationRequestBody *)body;

/// 同声传译v4
/// 回调见- (void)didReceiveSimultInterpretationResult:(NSDictionary *)result error:(nullable NSError *)error;
- (nullable IntlAudioInput *)simultInterpretationV4WithBody:(SimultInterpretationV2RequestBody *)body;

/// 同声传译 V5：MLuo 云端纯 WSS 链路。老接口不变，调用方显式选择 V5。
/// TTS 流式分片通过 didReceiveSimultInterpretationResult 回调：
/// mluoEvent=tts_chunk，ttsData=NSData，ttsLast=BOOL，index/messageId 用于顺序关联；
/// 原有 ttsPath 整段文件回调继续保留。
- (nullable IntlAudioInput *)simultInterpretationV5WithBody:(SimultInterpretationV5RequestBody *)body;

/// 获取云端当前 V5 输入语种、翻译目标和 Azure TTS 音色目录。
- (void)getSimultInterpretationV5Capabilities:(void (^)(SimultInterpretationV5Capabilities * _Nullable capabilities,
                                                         NSError * _Nullable error))completion;
/// 会议纪要
- (void)generateSummaryWithBody:(MeetingSummaryRequestBody *)body __attribute__((deprecated("请使用 generateSummaryV2WithBody: 替代，音频需先转为文本")));

/// 会议纪要v2
- (void)generateSummaryV2WithBody:(MeetingSummaryV2RequestBody *)body;

/// 获取会议纪要v2模版
- (void)getSummaryTemplates;

///多个wav文件合并，合并成功返回新的文件地址，否则返回nil
- (NSString *)mergeWavFiles:(NSArray *)fileList;

/// 识别图片
- (void)recognitionImage:(RecognitionImageBody *)body;

/// 图片翻译
- (void)translationImage:(TranslationImageBody *)body __attribute__((deprecated("请使用 translationImageV2: 替代")));

/// 图片翻译v2
/// 支持返回翻译后的图片
- (void)translationImageV2:(TranslationImageBodyV2 *)body;

/// TTS V3 流式返回音频数据
/// - Parameters:
///   - body: 请求参数
///   - onAudioChunk: 流式回调
///   - completion: 完成回调
/// - Return: 任务id, 如果为nil,则表示创建失败
/// 这个方法返回的都是PCM 16000hz的数据
- (void)intlTtsV3:(TTSIntlRequestBody *)body
     onAudioChunk:(MGTTSOnAudioChunk _Nullable)onAudioChunk
       completion:(MGCompletionHandler)completion;

/// 结束任务
/// 结束任务后onAudioChunk，completion都不会有任何回调了
/// qid就是intlTtsV3中body参数的qid
- (void)cancelTTSV3:(NSString *)qid;

@end

NS_ASSUME_NONNULL_END
