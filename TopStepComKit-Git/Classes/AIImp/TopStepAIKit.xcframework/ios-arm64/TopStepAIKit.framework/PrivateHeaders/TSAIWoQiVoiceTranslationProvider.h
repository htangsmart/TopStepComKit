#import <Foundation/Foundation.h>
#import "TSAIVoiceTranslationProvider.h"
@class TSAIWoQiRuntime;
NS_ASSUME_NONNULL_BEGIN
/**
 * @brief WoQi phone-microphone translation adapter
 * @chinese WoQi 手机麦克风翻译适配器
 */
@interface TSAIWoQiVoiceTranslationProvider : NSObject <TSAIVoiceTranslationProvider>
/**
 * @brief Construct a capability sharing the vendor runtime
 * @chinese 创建共享厂商 Runtime 的能力
 * @param runtime
 * EN: Owning runtime.
 * CN: 所属 Runtime。
 * @return
 * EN: A capability instance.
 * CN: 能力实例。
 */
- (instancetype)initWithRuntime:(TSAIWoQiRuntime *)runtime;
@end
NS_ASSUME_NONNULL_END
