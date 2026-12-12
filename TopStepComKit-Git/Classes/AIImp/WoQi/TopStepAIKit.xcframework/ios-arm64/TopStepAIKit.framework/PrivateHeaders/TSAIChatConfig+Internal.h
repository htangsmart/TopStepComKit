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

/** @brief Playback reported by the provider for one chat. @chinese 单次对话内由厂商回调更新的播放状态。 */
@interface TSAIChatProviderPlaybackState : NSObject
/** @brief Whether the provider is playing a reply. @chinese 厂商是否正在播放回复，设备收音线程可直接读取。 */
@property (atomic, assign, getter=isPlaying) BOOL playing;
@end

@interface TSAIChatConfig ()

/**
 * @brief Check whether continuous device microphone input must pause for system playback.
 * @chinese 检查连续对话的设备拾音是否需要随系统播报暂停。
 *
 * @return
 * EN: YES for Opus input with system-default or phone-speaker playback and interruption disabled.
 * CN: 关闭打断且使用 Opus 拾音、系统默认或手机扬声器播放时返回 YES。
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

/** @brief Provider playback state shared by this session's config copies. @chinese 本会话的配置副本共享厂商播放状态。 */
@property (nonatomic, strong, nullable) TSAIChatProviderPlaybackState *providerPlaybackState;

/**
 * @brief Check the interrupt setting and the current playback owner's state.
 * @chinese 根据打断设置与当前播放器状态判断是否丢弃设备语音帧。
 * @return YES if the frame should be discarded. 应丢弃时返回 YES。
 */
- (BOOL)shouldDiscardDeviceChatAudio;

@end

NS_ASSUME_NONNULL_END
