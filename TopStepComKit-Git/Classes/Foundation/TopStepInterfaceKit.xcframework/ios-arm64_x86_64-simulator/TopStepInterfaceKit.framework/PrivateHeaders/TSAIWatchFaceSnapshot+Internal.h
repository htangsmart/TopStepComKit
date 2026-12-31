#import "TSAIWatchFaceSnapshot.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Construct an immutable snapshot from a single watch face update.
 * @chinese 根据一次表盘状态更新创建只读快照。
 */
@interface TSAIWatchFaceSnapshot (Internal)

/**
 * @brief Capture the fields relevant to the current state and discard the preview and deadline outside confirmation.
 * @chinese 根据当前状态保留有效字段，离开确认阶段即清除预览图和期限。
 *
 * @param sessionID
 * EN: Session identifier, or nil in the idle state.
 * CN: 会话标识，空闲时为 nil。
 *
 * @param imageID
 * EN: Current preview version, or nil if there is no associated preview.
 * CN: 当前预览图版本，无关联图片时为 nil。
 *
 * @param sequence
 * EN: Increasing sequence number within the current binding.
 * CN: 当前绑定范围内递增的快照序号。
 *
 * @param state
 * EN: Current phase or terminal state of the session.
 * CN: 会话当前阶段或终态。
 *
 * @param source
 * EN: Party that confirmed the installation, or None before a decision.
 * CN: 确认安装的一方，尚未确认时为 None。
 *
 * @param progress
 * EN: Measured installation percentage from 0 to 100, or nil when unknown.
 * CN: 实际安装进度百分比，范围为 0 至 100，未知时为 nil。
 *
 * @param previewImage
 * EN: Image available for review while awaiting confirmation, or nil if unavailable.
 * CN: 等待确认时可查看的预览图，不可用时为 nil。
 *
 * @param canConfirm
 * EN: Whether the app can confirm this version. A preview and valid image and session IDs are also required.
 * CN: 是否允许 App 确认当前版本，同时须具备预览图和有效的图片及会话标识。
 *
 * @param confirmationDeadline
 * EN: End of the confirmation window, or nil if unknown.
 * CN: 当前确认窗口的截止时间，未知时为 nil。
 *
 * @param outcome
 * EN: Known installation outcome, or Unknown when it cannot be verified.
 * CN: 已知的安装结果，无法核实时为 Unknown。
 *
 * @param error
 * EN: Cause of failure, retained as a sanitized error only in the failed state.
 * CN: 失败原因，仅在失败状态下保留脱敏后的错误。
 *
 * @param failedStage
 * EN: First stage that failed, or None when the session has not failed.
 * CN: 最早出错的阶段，未失败时为 None。
 *
 * @return
 * EN: An immutable snapshot of this update.
 * CN: 本次状态更新的不可变快照。
 */
- (instancetype)initWithSessionID:(nullable NSString *)sessionID
    imageID:(nullable NSString *)imageID
    sequence:(uint64_t)sequence
    state:(TSAIWatchFaceState)state
    source:(TSAIWatchFaceSource)source
    progress:(nullable NSNumber *)progress
    previewImage:(nullable UIImage *)previewImage
    canConfirm:(BOOL)canConfirm
    confirmationDeadline:(nullable NSDate *)confirmationDeadline
    outcome:(TSAIWatchFaceInstallOutcome)outcome
    error:(nullable NSError *)error
    failedStage:(TSAIWatchFaceStage)failedStage;

@end

NS_ASSUME_NONNULL_END
