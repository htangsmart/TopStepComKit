//
//  TSNpkHRVDataSync.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2026/7/10.
//

#import "TSNpkBaseDataSync.h"
@class TSNpkSyncContext;


NS_ASSUME_NONNULL_BEGIN

@interface TSNpkHRVDataSync : TSNpkBaseDataSync

/** @brief Sync and query HRV using a single identity and time range.
 * @chinese 按冻结的用户、设备和时间区间同步 HRV。
 * @param context Sync session / 同步会话。 @param completion Per-type result / 分类结果。
 */
+ (void)syncWithContext:(TSNpkSyncContext *)context completion:(void (^)(TSHealthData *result))completion;

@end

NS_ASSUME_NONNULL_END
