//
//  TSAIContextDefines.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief AI provider product type
 * @chinese AI Provider 产品类型
 */
typedef NS_ENUM(NSUInteger, TSAIProviderType) {
    TSAIProviderTypeUnknown = 0,
    TSAIProviderTypeAIBuds,
    TSAIProviderTypeAliAI,
    /// @brief WoQi AI product @chinese WoQi AI 产品
    TSAIProviderTypeAIWoQi,
    /// @brief YanJie AI product @chinese 岩界AI产品
    TSAIProviderTypeAIYanJie = 4,
};

/**
 * @brief AI Context lifecycle state
 * @chinese AI Context 生命周期状态
 */
typedef NS_ENUM(NSInteger, TSAIContextState) {
    TSAIContextStateInactive = 0,
    TSAIContextStateActivating,
    TSAIContextStateActive,
    TSAIContextStateDeactivating,
    TSAIContextStateFailed,
};

/**
 * @brief AI provider authorization state
 * @chinese AI Provider 鉴权状态
 */
typedef NS_ENUM(NSInteger, TSAIAuthorizationState) {
    TSAIAuthorizationStateUnknown = 0,
    TSAIAuthorizationStateDisconnected,
    TSAIAuthorizationStateAuthenticating,
    TSAIAuthorizationStateAuthenticated,
    TSAIAuthorizationStateFailed,
};

/**
 * @brief Business scenario for language and voice queries.
 * @chinese 查询支持的语言和音色时使用的业务场景。
 */
typedef NS_ENUM(NSInteger, TSAILanguageScenario) {
    /**
     * @brief AI chat.
     * @chinese AI 对话。
     */
    TSAILanguageScenarioAIChat NS_SWIFT_NAME(aiChat) = 0,
    /**
     * @brief Simultaneous interpretation.
     * @chinese 同声传译。
     */
    TSAILanguageScenarioSimultaneousInterpretation,
    /**
     * @brief Speech recognition.
     * @chinese 语音识别。
     */
    TSAILanguageScenarioSpeechRecognition,
    /**
     * @brief Text translation.
     * @chinese 文本翻译。
     */
    TSAILanguageScenarioTextTranslation,
    /**
     * @brief Text-to-speech synthesis.
     * @chinese 语音合成。
     */
    TSAILanguageScenarioTextToSpeech,
    /**
     * @brief Bilingual voice translation on the phone.
     * @chinese 手机双语翻译。
     */
    TSAILanguageScenarioVoiceTranslation,
    /**
     * @brief Meeting minutes.
     * @chinese 会议纪要。
     */
    TSAILanguageScenarioMeetingMinutes,
};

/**
 * @brief A language option for a business scenario.
 * @chinese 指定业务场景下可选的语言。
 */
@interface TSAISupportedLanguage : NSObject

/**
 * @brief Original language code returned by the service, including any region code.
 * @chinese 服务返回的原始语言码，保留其中的地区信息。
 */
@property (nonatomic, copy, readonly) NSString *languageCode;

/**
 * @brief Locale identifier used for localization. Defaults to languageCode.
 * @chinese 用于获取本地化名称的语言区域标识，默认为 languageCode。
 */
@property (nonatomic, copy, readonly) NSString *localeIdentifier;

/**
 * @brief Language name supplied by the service, falling back to the localized name and then languageCode.
 * @chinese 优先显示服务提供的语言名称，其次使用系统本地化名称，最后使用 languageCode。
 */
@property (nonatomic, copy, readonly) NSString *displayName;

/**
 * @brief Service index that distinguishes options with the same language code, or nil if unavailable.
 * @chinese 服务提供的选择序号，用于区分语言码相同的选项，未提供时为 nil。
 */
@property (nonatomic, copy, readonly, nullable) NSNumber *selectionIndex;

/**
 * @brief Create a language option with the original service code.
 * @chinese 使用服务返回的原始语言码创建语言选项。
 *
 * @param languageCode
 * EN: Nonempty language code returned by the service.
 * CN: 服务返回的非空语言码。
 *
 * @param localeIdentifier
 * EN: Optional locale identifier. A nil or empty value defaults to languageCode.
 * CN: 可选的语言区域标识，传入 nil 或空字符串时使用 languageCode。
 *
 * @param displayName
 * EN: Optional language name. If omitted or empty, the system looks up a localized name.
 * CN: 可选的语言名称，传入 nil 或空字符串时尝试获取系统本地化名称。
 *
 * @param selectionIndex
 * EN: Selection index supplied by the service, or nil if unavailable.
 * CN: 服务提供的选择序号，未提供时传入 nil。
 *
 * @return
 * EN: The initialized language option.
 * CN: 初始化后的语言选项。
 */
- (instancetype)initWithLanguageCode:(NSString *)languageCode
                    localeIdentifier:(nullable NSString *)localeIdentifier
                         displayName:(nullable NSString *)displayName
                      selectionIndex:(nullable NSNumber *)selectionIndex NS_DESIGNATED_INITIALIZER;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/**
 * @brief Convert language codes to options in the original order.
 * @chinese 按原始顺序将语言码转换为语言选项。
 *
 * @param codes
 * EN: Language codes returned by the service.
 * CN: 服务返回的语言码列表。
 *
 * @return
 * EN: Options for all nonempty codes, preserving duplicates and region codes.
 * CN: 所有非空语言码对应的选项，保留重复项和地区信息。
 */
+ (NSArray<TSAISupportedLanguage *> *)languagesWithCodes:(NSArray<NSString *> *)codes;

@end

/**
 * @brief Completion handler for a supported language query.
 * @chinese 查询场景支持的语言列表时使用的回调。
 *
 * @param languages
 * EN: Ordered language options on success, including an empty array if none are available. Nil on failure.
 * CN: 成功时为有序的语言列表，没有可选语言时为空数组，失败时为 nil。
 *
 * @param error
 * EN: The query error on failure, or nil on success.
 * CN: 失败时为查询错误，成功时为 nil。
 */
typedef void (^TSAILanguageCompletion)(NSArray<TSAISupportedLanguage *> * _Nullable languages,
                                       NSError * _Nullable error);

/**
 * @brief Playback engine that accepts the voice identifier.
 * @chinese 音色标识对应的播放引擎。
 */
typedef NS_ENUM(NSInteger, TSAIVoiceSource) {
    /**
     * @brief Voice provided by the active service.
     * @chinese 当前服务提供的音色。
     */
    TSAIVoiceSourceProvider = 0,
    /**
     * @brief iOS speech synthesis voice.
     * @chinese iOS 系统语音合成音色。
     */
    TSAIVoiceSourceSystem,
};

/**
 * @brief A voice available for a business scenario and output language.
 * @chinese 指定业务场景和输出语言下可选的音色。
 */
@interface TSAISupportedVoice : NSObject

/**
 * @brief Voice identifier valid only for the playback engine specified by source.
 * @chinese 音色标识，仅适用于 source 指定的播放引擎。
 */
@property (nonatomic, copy, readonly) NSString *speakerId;

/**
 * @brief Voice name for display. Defaults to speakerId.
 * @chinese 音色显示名称，默认为 speakerId。
 */
@property (nonatomic, copy, readonly) NSString *displayName;

/**
 * @brief Playback engine for this voice.
 * @chinese 该音色对应的播放引擎。
 */
@property (nonatomic, assign, readonly) TSAIVoiceSource source;

/**
 * @brief Create a voice for the active service.
 * @chinese 创建当前服务提供的音色。
 *
 * @param speakerId
 * EN: Nonempty voice identifier returned by the service.
 * CN: 服务返回的非空音色标识。
 *
 * @param displayName
 * EN: Optional voice name. A nil or empty value defaults to speakerId.
 * CN: 可选的音色名称，传入 nil 或空字符串时使用 speakerId。
 *
 * @return
 * EN: A voice with source set to TSAIVoiceSourceProvider.
 * CN: 来源为 TSAIVoiceSourceProvider 的音色。
 */
- (instancetype)initWithSpeakerId:(NSString *)speakerId
                      displayName:(nullable NSString *)displayName;
/**
 * @brief Create a voice for a specific playback engine.
 * @chinese 为指定的播放引擎创建音色。
 *
 * @param speakerId
 * EN: Nonempty voice identifier recognized by the playback engine.
 * CN: 播放引擎可识别的非空音色标识。
 *
 * @param displayName
 * EN: Optional voice name. A nil or empty value defaults to speakerId.
 * CN: 可选的音色名称，传入 nil 或空字符串时使用 speakerId。
 *
 * @param source
 * EN: Playback engine that accepts speakerId.
 * CN: 可使用 speakerId 的播放引擎。
 *
 * @return
 * EN: The initialized voice.
 * CN: 初始化后的音色。
 */
- (instancetype)initWithSpeakerId:(NSString *)speakerId
                      displayName:(nullable NSString *)displayName
                           source:(TSAIVoiceSource)source NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

/**
 * @brief Completion handler for a supported voice query.
 * @chinese 可用音色列表的查询回调。
 *
 * @param voices
 * EN: An ordered, possibly empty array of voices on success, or nil on failure.
 * CN: 成功时为有序的音色列表，允许返回空数组，失败时为 nil。
 *
 * @param error
 * EN: The query error on failure, or nil on success.
 * CN: 失败时为查询错误，成功时为 nil。
 */
typedef void (^TSAIVoiceCompletion)(NSArray<TSAISupportedVoice *> * _Nullable voices,
                                        NSError * _Nullable error);

/**
 * @brief Fit platform identifier
 * @chinese Fit 平台标识
 */
FOUNDATION_EXPORT NSString * const TSAIPlatformIdentifierFit;

/**
 * @brief NewPlatform platform identifier
 * @chinese NewPlatform 平台标识
 */
FOUNDATION_EXPORT NSString * const TSAIPlatformIdentifierNewPlatform;

/**
 * @brief Persimwear platform identifier
 * @chinese Persimwear 平台标识
 */
FOUNDATION_EXPORT NSString * const TSAIPlatformIdentifierPersimwear;

/**
 * @brief Buds platform identifier
 * @chinese Buds 平台标识
 */
FOUNDATION_EXPORT NSString * const TSAIPlatformIdentifierBuds;

NS_ASSUME_NONNULL_END
