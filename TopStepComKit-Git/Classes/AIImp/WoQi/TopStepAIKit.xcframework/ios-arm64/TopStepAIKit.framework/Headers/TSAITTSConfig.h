//
//  TSAITTSConfig.h
//  TopStepAIKit
//
//  Created by 磐石 on 2026/5/15.
//

#import <Foundation/Foundation.h>
#import "TSAIDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief TTS request configuration
 * @chinese 文本转语音请求配置
 *
 * @discussion
 * [EN]: Select a speaker and an optional target language for a single TTS request.
 * [CN]: 为单次语音合成请求指定发音人和可选的目标语种。
 */
@interface TSAITTSConfig : NSObject

/**
 * @brief Speaker (voice) identifier
 * @chinese 发音人标识
 *
 * @discussion
 * [EN]: String ID identifying the voice. The value space is defined by the
 *       backend AI provider (e.g. "xiaogang", "aiqi"). Using a string instead
 *       of an enum avoids SDK upgrades whenever the server adds a new voice.
 * [CN]: 标识发音人的字符串 ID，取值由后端 AI 提供方定义（如 "xiaogang"、"aiqi"）。
 *       使用字符串而非枚举，是为了让服务端新增发音人时无需升级 SDK。
 */
@property (nonatomic, copy) NSString *speakerId;

/**
 * @brief Optional target language for TTS synthesis
 * @chinese 可选的语音合成目标语种（默认 TSAILanguageUnknown，表示使用 App 当前语言）
 */
@property (nonatomic, assign) TSAILanguage language;

/**
 * @brief Create a config with the given speaker ID
 * @chinese 通过发音人 ID 创建配置
 *
 * @param speakerId
 * EN: Speaker identifier
 * CN: 发音人标识
 *
 * @return
 * EN: A new config instance
 * CN: 新创建的配置对象
 */
+ (instancetype)configWithSpeakerId:(NSString *)speakerId;

@end

NS_ASSUME_NONNULL_END
