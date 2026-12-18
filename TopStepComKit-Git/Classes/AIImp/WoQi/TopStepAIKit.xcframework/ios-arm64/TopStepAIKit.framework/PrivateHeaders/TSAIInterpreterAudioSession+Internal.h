#import <Foundation/Foundation.h>
#import <AVFoundation/AVFoundation.h>

#import "TSAIAudioRouteConfiguration.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Task-owned duplex interpretation graph. @chinese 单任务独占的双工同传音频图。 */
@interface TSAIInterpreterAudioSession : NSObject

/** @brief Never modify the host audio session. Set before start. @chinese 启动前指定只读宿主会话。 */
@property (nonatomic, assign) BOOL appManaged;

/** @brief Bind the original route and device identity.
 * @chinese 绑定本轮明确路由及设备身份。
 * @param route Explicit endpoints / 明确的双端
 * @param taskId Outer task ID / 外层任务号
 * @param deviceIdentifier Bluetooth address / 蓝牙地址
 * @return One task session / 单任务会话
 */
- (instancetype)initWithRoute:(TSAIAudioRouteConfiguration *)route
                       taskId:(NSString *)taskId
             deviceIdentifier:(nullable NSString *)deviceIdentifier NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/** @brief Prepare only after ASR is ready. @chinese 识别就绪后准备静音输出及指定输入。
 * @param pcm 16 kHz input on capture thread / 采集线程的 16 kHz 输入
 * @param failure Terminal failure on main queue / 主队列运行期失败
 * @param completion Start result on main queue / 主队列启动结果
 */
- (void)startWithPCM:(void (^)(NSData *pcmData))pcm
             failure:(void (^)(NSError *error))failure
          completion:(void (^)(NSError * _Nullable error))completion;

/** @brief Check the current route generation. @chinese 检查当前路由代次是否仍通过。
 * @return Current verified state / 当前验证状态
 */
- (BOOL)isRouteVerified;

/** @brief Record user intent only. @chinese 仅记录用户开声意图。
 * @param value Audible when safe / 安全时是否开声
 */
- (void)setWantsAudible:(BOOL)value;

/** @brief Open or pause the task. @chinese 放行或暂停本场任务。
 * @param value Running flag / 运行标志
 */
- (void)setRunning:(BOOL)value;

/** @brief Submit a confirmed segment. @chinese 提交一段已确认的译音。
 * @param text Final translation / 定稿译文
 * @param voice Valid system voice / 已验系统音色
 * @param deadline Absolute uptime for first playback / 首帧最晚系统运行时间
 */
- (void)speakText:(NSString *)text voice:(AVSpeechSynthesisVoice *)voice deadline:(NSTimeInterval)deadline;

/** @brief Permanently close output synchronously. @chinese 同步永久封闭输出。 */
- (void)sealOutput;

/** @brief Close capture and release the graph. @chinese 关闭采集并释放音频图。
 * @param completion Main queue after teardown / 释放后的主队列回调
 */
- (void)stopWithCompletion:(nullable dispatch_block_t)completion;

@end

NS_ASSUME_NONNULL_END
