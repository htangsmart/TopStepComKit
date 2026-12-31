#import <UIKit/UIKit.h>
#import "TSAIWatchFaceDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Immutable SDK snapshot whose fields describe the same watch face update.
 * @chinese 由 SDK 创建的不可变快照，同一快照的字段来自同一次状态更新。
 */
@interface TSAIWatchFaceSnapshot : NSObject

/**
 * @brief Unique session identifier, or nil when idle. Regenerating an image keeps it, while recording again or starting another request replaces it.
 * @chinese 会话唯一标识，空闲时为 nil。同轮换图保持不变，重录或新请求会重新分配。
 */
@property (nonatomic, copy, readonly, nullable) NSString *sessionID;

/**
 * @brief Unique preview version, or nil if absent. Retained after confirmation only to identify the displayed image.
 * @chinese 唯一的预览图版本，无关联图片时为 nil。即使内容相同也不复用，确认后保留标识以便关页，不能再次提交。
 */
@property (nonatomic, copy, readonly, nullable) NSString *imageID;

/**
 * @brief Sequence number within a binding, incremented on each update and recovery after reconnection.
 * @chinese 同一绑定范围的顺序编号，首值可为零，有效变更和同设备重连恢复时递增，不跨绑定比较。
 */
@property (nonatomic, assign, readonly) uint64_t sequence;

/**
 * @brief Current state from which a late subscriber can restore the interface.
 * @chinese 当前可观察状态，晚订阅者可直接据此恢复界面，无须推算历史事件。
 */
@property (nonatomic, assign, readonly) TSAIWatchFaceState state;

/**
 * @brief Party that confirmed installation, fixed until the session ends even when the other party initiated the request.
 * @chinese 确认安装的一方，确认后一直保持到终态。手表发起、App 确认时为 App。
 */
@property (nonatomic, assign, readonly) TSAIWatchFaceSource source;

/**
 * @brief Measured installation percentage from 0 to 100, or nil if unavailable. Reaching 100 does not prove activation.
 * @chinese 实际安装进度百分比，范围为 0 至 100，未知或不适用时为 nil。0 是有效值，100 不代表激活成功。
 */
@property (nonatomic, strong, readonly, nullable) NSNumber *progress;

/**
 * @brief Current watch preview while awaiting confirmation, or nil when unavailable.
 * @chinese 等待确认时与手表一致的预览图，不可用时为 nil。
 *
 * @discussion
 * [EN]: Initial and later callbacks and synchronous reads use the same rules. Regenerating, confirming or ending
 *     clears the preview. Check canConfirm before enabling Next. The SDK retains the background for the final
 *     build.
 * [CN]: 首次回调、后续回调和同步查询遵循同一规则。换图、确认或结束后清空预览。请按 canConfirm 控制下一步按钮，正式制表使用 SDK 保留的背景图。
 */
@property (nonatomic, strong, readonly, nullable) UIImage *previewImage;

/**
 * @brief Whether the app can submit this preview for confirmation.
 * @chinese 当前预览能否在手机上提交确认。
 *
 * @discussion
 * [EN]: YES requires an available preview, valid identifiers and permission to confirm. The SDK checks again on
 *     submission without reserving resources.
 * [CN]: 预览图可用、标识有效且允许手机确认时为 YES。该值不预留资源，提交时仍会重新校验。
 */
@property (nonatomic, assign, readonly) BOOL canConfirm;

/**
 * @brief Earliest known deadline while waiting for confirmation, or nil if none is available.
 * @chinese 等待确认时已知的最早截止时间，没有可展示的期限时为 nil。
 *
 * @discussion
 * [EN]: A read-only preview may also expire. Check canConfirm separately. Subscribing late does not extend the
 *     deadline. Use the latest snapshot after a clock change or reconnection. The SDK sends no per-second
 *     updates. At zero, temporarily disable Next and wait for the SDK result. Withdrawal, replacement,
 *     confirmation or completion clears the deadline.
 * [CN]: 只读预览也可能有期限，请单独检查 canConfirm。晚订阅不会续期，调时或重连后使用最新快照。SDK 不逐秒回调，倒计时归零时可暂时禁用下一步并等待 SDK 的最终结果。撤回、换图、确认或结束后清空期限。
 */
@property (nonatomic, strong, readonly, nullable) NSDate *confirmationDeadline;

/**
 * @brief Installation outcome to interpret alongside state. A successful installation remains successful if reporting the result fails.
 * @chinese 实际安装结果，须与 state 一并判断。安装成功后若结果回写失败，仍保留 Succeeded。
 */
@property (nonatomic, assign, readonly) TSAIWatchFaceInstallOutcome outcome;

/**
 * @brief Session error present only in the failed state, excluding command rejection, failed cancellation requests, subscription invalidation and user rejection.
 * @chinese 仅在 Failed 状态下提供的业务错误，命令被拒、取消请求失败、订阅失效和用户正常拒绝均不会写入该字段。
 */
@property (nonatomic, strong, readonly, nullable) NSError *error;

/**
 * @brief First stage that failed, or None for all other states including cancellation.
 * @chinese 失败时最早出错的阶段，其他状态包括取消时均为 None。
 */
@property (nonatomic, assign, readonly) TSAIWatchFaceStage failedStage;

/**
 * @brief Direct initialization is unavailable because the SDK supplies the session state.
 * @chinese 快照由 SDK 提供会话状态并创建，禁止直接初始化。
 *
 * @return
 * EN: No instance is available through this initializer.
 * CN: 此初始化方法不可用，无法通过它获取实例。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Direct creation with new is unavailable.
 * @chinese 禁止通过 new 创建快照。
 *
 * @return
 * EN: No instance is available through this method.
 * CN: 此方法不可用，无法通过它获取实例。
 */
+ (instancetype)new NS_UNAVAILABLE;
@end

NS_ASSUME_NONNULL_END
