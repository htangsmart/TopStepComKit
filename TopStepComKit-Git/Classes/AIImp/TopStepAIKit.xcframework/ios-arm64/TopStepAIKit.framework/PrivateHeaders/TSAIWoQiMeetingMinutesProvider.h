#import "TSAIMeetingMinutesProvider.h"

@class TSAIWoQiRuntime;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief WoQi MP3 upload and meeting processing implementation
 * @chinese WoQi MP3 上传及会议处理实现
 */
@interface TSAIWoQiMeetingMinutesProvider : NSObject <TSAIMeetingMinutesProvider>

/**
 * @brief Bind to the owning WoQi runtime
 * @chinese 绑定所属 WoQi Runtime
 * @param runtime
 * EN: Initialized process-wide SDK owner.
 * CN: 已初始化的进程级 SDK 所有者。
 * @return
 * EN: A meeting provider sharing this runtime.
 * CN: 共享该 Runtime 的会议 Provider。
 */
- (instancetype)initWithRuntime:(TSAIWoQiRuntime *)runtime NS_DESIGNATED_INITIALIZER;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
