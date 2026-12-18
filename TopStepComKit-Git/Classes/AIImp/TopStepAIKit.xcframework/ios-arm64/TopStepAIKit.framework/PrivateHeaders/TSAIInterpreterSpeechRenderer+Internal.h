#import <AVFoundation/AVFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Single-consumer live speech clock. @chinese 单消费端的同传译音时钟。 */
@interface TSAIInterpreterSpeechRenderer : NSObject

/** @brief Supply PCM in the packet sizes requested by the converter. @chinese 按转换器要求的包数分批提供同传 PCM。
 * @param input Capture or speech buffer, nil to flush / 录音或译音缓冲，传空表示冲刷尾部
 * @param converter Stateful converter / 持续重采样的转换器
 * @param output Destination PCM / 目标 PCM 缓冲
 * @return Whether the input was consumed without an error / 是否成功交付所有输入帧
 */
+ (BOOL)convertPCM:(nullable AVAudioPCMBuffer *)input
         converter:(AVAudioConverter *)converter
            output:(AVAudioPCMBuffer *)output;

/** @brief Current route version. @chinese 当前路由代次。 */
@property (nonatomic, readonly) uint64_t routeEpoch;

/** @brief Both ports verified. @chinese 原配对已复核。 */
@property (nonatomic, readonly, getter=isRouteVerified) BOOL routeVerified;

/** @brief Input delivery allowed. @chinese 允许转发原输入。 */
@property (nonatomic, readonly) BOOL acceptsInput;

/** @brief Output permanently closed. @chinese 输出已永久封闭。 */
@property (nonatomic, readonly, getter=isSealed) BOOL sealed;

/** @brief Record user intent. @chinese 更新用户意图。
 * @param value User wants sound / 请求开声
 */
- (void)setWantsAudible:(BOOL)value;

/** @brief Update task gate. @chinese 更新任务门控。
 * @param value Task is active / 任务处于运行中
 */
- (void)setRunning:(BOOL)value;

/** @brief Immediately invalidate both endpoint checks. @chinese 原子作废两端校验结果。 */
- (void)invalidateRoute;

/** @brief Conditionally apply current endpoint checks. @chinese 仅对未失效的代次发布验路结果。
 * @param epoch Observed route generation / 读取端口前的代次
 * @param input Input verified / 输入有效
 * @param output Output verified / 输出有效
 * @return Whether accepted / 是否采纳
 */
- (BOOL)confirmEpoch:(uint64_t)epoch input:(BOOL)input output:(BOOL)output;

/** @brief Make a mono, 16 kHz Float32 render block. @chinese 生成单声道 16 kHz 浮点渲染回调。
 * @return A block tied to the current graph / 绑定当前图的回调
 */
- (AVAudioSourceNodeRenderBlock)makeRenderBlock;

/** @brief Retire the current render graph. @chinese 作废当前渲染图。 */
- (void)retireGraph;

/** @brief Invalidate pending audio after an output failure. @chinese 输出图故障时丢弃旧图尚未消费的译音。 */
- (void)discardFailedOutput;

/** @brief Enqueue translated text. @chinese 译文排入有界队列。
 * @param text Final translation / 定稿译文
 * @param voice System voice / 系统音色
 * @param deadline Latest start uptime / 最晚首帧时间
 */
- (void)speakText:(NSString *)text voice:(AVSpeechSynthesisVoice *)voice deadline:(NSTimeInterval)deadline;

/** @brief Immediately forbid further output. @chinese 立即永久禁止本轮出声。 */
- (void)seal;

@end

NS_ASSUME_NONNULL_END
