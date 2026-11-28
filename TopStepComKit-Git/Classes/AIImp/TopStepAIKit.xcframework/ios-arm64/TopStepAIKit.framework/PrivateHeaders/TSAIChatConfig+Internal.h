#import "TSAIChatConfig.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Query playback for the owning chat session.
 * @chinese 查询所属对话的播放状态。
 *
 * @param lastEndUptime
 * EN: Optional monotonic time of the last matching stop, or zero if none.
 * CN: 可选回传本会话最近一次停止播放时的单调时钟时间，无记录时为零。
 *
 * @return
 * EN: YES while this session has audio to play.
 * CN: 本会话仍有音频待播或正在播放时返回 YES。
 */
typedef BOOL (^TSAIChatPlaybackActivityBlock)(NSTimeInterval * _Nullable lastEndUptime);

@interface TSAIChatConfig ()

/**
 * @brief Check whether continuous device microphone input must pause for system playback.
 * @chinese 检查连续对话的设备拾音是否需要随系统播报暂停。
 *
 * @return
 * EN: YES for Opus input and system media output with voice interruption disabled.
 * CN: 关闭对话打断且使用 Opus 拾音与系统媒体输出时返回 YES。
 */
- (BOOL)requiresHalfDuplexDeviceChat;

/**
 * @brief Playback activity source for the device microphone and idle timer.
 * @chinese 设备拾音与空闲计时共用的播放状态来源。
 *
 * @discussion
 * [EN]: The adapter binds this block to the session that owns system playback.
 * [CN]: 适配器将该回调绑定到持有系统播放器的对话会话。
 *
 * @note
 * [EN]: A provider may also use the host A2DP playback clock for continuous chat idle timing.
 * [CN]: 连续对话的 Provider 也可用宿主 A2DP 播放时钟计算无输入期限。
 */
@property (nonatomic, copy, nullable) TSAIChatPlaybackActivityBlock deviceChatPlaybackActive;

@end

NS_ASSUME_NONNULL_END
