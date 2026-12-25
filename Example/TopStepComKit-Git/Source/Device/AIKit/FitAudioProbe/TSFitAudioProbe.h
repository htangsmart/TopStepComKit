//
//  TSFitAudioProbe.h
//  TopStepComKit-Git
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Main-thread acknowledgement. @chinese 主线程命令回执。 */
typedef void (^TSFitProbeCompletion)(BOOL success, NSString * _Nullable detail);

/** @brief Minimal FitCloudKit operations for the Demo. @chinese 验证页需要的原生命令。 */
@protocol TSFitAudioTransport <NSObject>

/** @brief Link ready. @chinese 当前 FIT 设备已就绪。 */
@property (nonatomic, assign, readonly) BOOL ready;
/** @brief PCM playback capability. @chinese 设备支持 PCM 播放。 */
@property (nonatomic, assign, readonly) BOOL playbackSupported;
/** @brief Link generation. @chinese 设备连接代次。 */
@property (nonatomic, assign, readonly) NSUInteger connectionGeneration;

/** @brief Request device Opus. @chinese 启动 AIAsking 设备拾音。
 * @param completion Start acknowledgement / 启动回执。
 */
- (void)startAsking:(TSFitProbeCompletion)completion;
/** @brief Release AIAsking. @chinese 取消采集并释放通道。
 * @param completion Cancellation acknowledgement / 取消回执。
 */
- (void)cancelAsking:(TSFitProbeCompletion)completion;
/** @brief Request PCM playback. @chinese 启动独立播放。
 * @param completion Start acknowledgement / 启动回执。
 */
- (void)startPlayback:(TSFitProbeCompletion)completion;
/** @brief Queue audio. @chinese 追加播放数据。
 * @param pcm Mono 16 kHz signed PCM16LE / 单声道采样数据。
 * @param completion Queue acknowledgement / 入队回执。
 */
- (void)appendPCM:(NSData *)pcm completion:(TSFitProbeCompletion)completion;
/** @brief Drain playback. @chinese 等待设备播放结束。
 * @param completion End acknowledgement / 播放结束回执。
 */
- (void)finishPlayback:(TSFitProbeCompletion)completion;
/** @brief Discard pending playback. @chinese 取消播放。
 * @param completion Cancellation acknowledgement / 取消回执。
 */
- (void)cancelPlayback:(TSFitProbeCompletion)completion;

@optional
/** @brief Bound the listener lifetime. @chinese 按需注册和注销事件监听。
 * @param observing Enable delivery / 是否接收事件。
 */
- (void)setObserving:(BOOL)observing;
@end

/** @brief Main-thread BLE audio verification session. @chinese 仅在主线程驱动的 Demo 验证会话。 */
@interface TSFitAudioProbe : NSObject

/** @brief Inject a device transport. @chinese 注入原生设备或测试替身。
 * @param transport Device operations / 设备命令实现。
 * @return Probe instance / 验证会话。
 */
- (instancetype)initWithTransport:(id<TSFitAudioTransport>)transport NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

/** @brief Pending or active operation. @chinese 包括等待启动与取消回执的操作。 */
@property (nonatomic, assign, readonly) BOOL busy;
/** @brief Current connection readiness. @chinese 设备就绪状态。 */
@property (nonatomic, assign, readonly) BOOL ready;
/** @brief Current playback capability. @chinese 设备播放能力。 */
@property (nonatomic, assign, readonly) BOOL playbackSupported;
/** @brief Replay on release. @chinese 松手后是否自动回放。 */
@property (nonatomic, assign) BOOL autoReplay;
/** @brief Released audio. @chinese 松手封存的本轮 PCM。 */
@property (nonatomic, copy, readonly) NSData *capturedPCM;
/** @brief Collected byte count. @chinese 当前已采集字节数。 */
@property (nonatomic, assign, readonly) NSUInteger capturedBytes;
/** @brief Input event generation. @chinese 跨线程上行事件的轮次。 */
@property (atomic, assign, readonly) NSUInteger captureGeneration;
/** @brief Current phase. @chinese 验证状态。 */
@property (nonatomic, copy, readonly) NSString *statusText;
/** @brief Status and optional log line. @chinese 状态更新及可选日志。 */
@property (nonatomic, copy, nullable) void (^onUpdate)(NSString * _Nullable event);

/** @brief Play independent input. @chinese 独立播放外部样本。
 * @param pcm Mono 16 kHz PCM16LE / 无头单声道采样数据。
 */
- (void)playSample:(NSData *)pcm;
/** @brief Start on touch down. @chinese 按下启动拾音。 */
- (void)beginCapture;
/** @brief Freeze and release. @chinese 松手封存并释放采集。 */
- (void)releaseCapture;
/** @brief Append an increment. @chinese 接收去重后的增量。
 * @param pcm Decoded samples / 解码后的采样数据。
 */
- (void)receivePCM:(NSData *)pcm;
/** @brief Wait for final samples on a normal stop. @chinese 正常停止后等待设备交付尾帧。 */
- (void)captureFinishing;
/** @brief Device ended normally. @chinese 设备自然结束上行。 */
- (void)captureEnded;
/** @brief Device interrupted the session. @chinese 设备中断本轮采集。
 * @param reason Description / 设备中断原因。
 */
- (void)captureInterrupted:(NSString *)reason;
/** @brief Replay the snapshot. @chinese 重播已封存的内容。 */
- (void)replay;
/** @brief Suppress replay and stop. @chinese 停止且禁止自动回放。 */
- (void)stop;
/** @brief Invalidate stale operations. @chinese 连接改变时清理旧轮次。 */
- (void)connectionChanged;
/** @brief Drop cached PCM on leaving. @chinese 退出页面时清除内存中的音频。 */
- (void)discardAudio;
/** @brief Log a diagnostic event. @chinese 记录诊断事件。
 * @param event Non-sensitive text / 不含敏感信息的文本。
 */
- (void)recordEvent:(NSString *)event;
@end

/** @brief Demo-only device binding. @chinese 仅在 Demo 中绑定原生设备。 */
@interface TSFitAudioProbe (Native)
/** @brief Reuse the cancellation lock across screens. @chinese 跨页面保留待取消命令的互斥。
 * @return Shared device probe / 共享设备验证会话。
 */
+ (nullable TSFitAudioProbe *)sharedProbe;
@end

NS_ASSUME_NONNULL_END
