#import "TSAIRecordProcessingProvider.h"

@protocol TSAIMeetingMinutesProvider;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Process a recording through the current WoQi meeting service.
 * @chinese 通过当前沃奇会议服务处理录音。
 */
@interface TSAIWoQiRecordProcessor : NSObject <TSAIRecordProcessingProvider>

/** @brief Current voice note entitlement. @chinese 当前设备已鉴权且开通录音服务。 */
@property (atomic, assign, getter=isEnabled) BOOL enabled;

/**
 * @brief Bind the processor to one activation.
 * @chinese 绑定本次激活的会议服务和设备身份校验。
 * @param meetingProvider MP3 meeting service. MP3 会议服务。
 * @param identityValidator Main-thread device identity check. 主线程设备身份校验。
 * @return A processor with an isolated cache. 缓存独立的录音处理服务。
 */
- (instancetype)initWithMeetingProvider:(id<TSAIMeetingMinutesProvider>)meetingProvider
                      identityValidator:(BOOL (^)(void))identityValidator NS_DESIGNATED_INITIALIZER;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
