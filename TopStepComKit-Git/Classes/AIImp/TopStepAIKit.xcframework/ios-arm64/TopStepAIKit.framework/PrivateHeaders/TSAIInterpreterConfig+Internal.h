#import "TSAIInterpreterConfig.h"

@interface TSAIInterpreterConfig ()
/** @brief Whether this standard translation has a streaming output route @chinese 本次标准翻译的有效输出通道支持逐片播放 */
@property (nonatomic, assign) BOOL supportsStreamingTranslationOutput;
@end
