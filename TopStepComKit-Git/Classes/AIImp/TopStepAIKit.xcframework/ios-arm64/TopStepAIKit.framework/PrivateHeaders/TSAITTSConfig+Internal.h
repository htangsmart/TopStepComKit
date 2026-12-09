#import "TSAITTSConfig.h"

@interface TSAITTSConfig ()
/** @brief Language of the finalized translation @chinese 本轮定稿译文的目标语言 */
@property (nonatomic, copy, nullable) NSString *translationLanguageCode;
/** @brief Context vendor at the start of translation @chinese 翻译开始时的厂商标识 */
@property (nonatomic, assign) NSUInteger translationVendor;
@end
