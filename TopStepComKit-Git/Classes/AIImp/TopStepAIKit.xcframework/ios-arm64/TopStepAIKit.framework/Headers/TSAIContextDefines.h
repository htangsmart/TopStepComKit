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

/** @brief AI language catalog scenario @chinese AI 语言目录适用场景 */
typedef NS_ENUM(NSInteger, TSAILanguageScenario) {
    /** @brief AI chat @chinese AI 对话 */
    TSAILanguageScenarioAIChat NS_SWIFT_NAME(aiChat),
    /** @brief Simultaneous interpretation @chinese 同声传译 */
    TSAILanguageScenarioSimultaneousInterpretation,
    /** @brief Speech recognition @chinese 语音识别 */
    TSAILanguageScenarioSpeechRecognition,
    /** @brief Text translation @chinese 文本翻译 */
    TSAILanguageScenarioTextTranslation,
    /** @brief Text to speech @chinese 语音合成 */
    TSAILanguageScenarioTextToSpeech,
};

/** @brief Ordered language codes or an error @chinese 按服务顺序返回语言码，失败时返回空数组和错误 */
typedef void (^TSAILanguageCodesCompletion)(NSArray<NSString *> *languageCodes, NSError * _Nullable error);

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
