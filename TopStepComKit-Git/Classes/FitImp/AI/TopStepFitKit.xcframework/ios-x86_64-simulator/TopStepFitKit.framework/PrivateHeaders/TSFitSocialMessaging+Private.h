//
//  TSFitSocialMessaging+Private.h
//  TopStepFitKit
//

#import "TSFitSocialMessaging.h"
#import <TopStepInterfaceKit/TSKitConfigOptions.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSFitSocialMessaging (Private)

/// 返回当前链接的社交消息插件类（FCSMCompanion），未选装聊天组件时为 Nil。
+ (nullable Class)companionClass;

/// 返回当前链接的 Telegram 配置类（FCSMTelegramConfiguration），未选装聊天组件时为 Nil。
+ (nullable Class)telegramConfigurationClass;

/// 仅供单元测试在未链接插件的目标中注入替身类；传 Nil 恢复默认运行时查找。
+ (void)setTestCompanionClass:(nullable Class)companionClass
   telegramConfigurationClass:(nullable Class)telegramConfigurationClass;

/// 校验 Telegram API ID（1...2147483647）与 32 位十六进制字符 API Hash。
+ (BOOL)isValidTelegramAPIID:(NSInteger)apiID apiHash:(nullable NSString *)apiHash;

/// 构造厂商 Telegram 配置对象；未链接插件或格式无效时返回 nil。
+ (nullable id)telegramConfigurationWithAPIID:(NSInteger)apiID apiHash:(nullable NSString *)apiHash;

/// 在 FitCloudKit 启动前应用 TSKitConfigOptions 中的平台开关、语言和 Telegram 凭据。
+ (void)applyStartupOptions:(nullable TSKitConfigOptions *)options;

@end

NS_ASSUME_NONNULL_END
