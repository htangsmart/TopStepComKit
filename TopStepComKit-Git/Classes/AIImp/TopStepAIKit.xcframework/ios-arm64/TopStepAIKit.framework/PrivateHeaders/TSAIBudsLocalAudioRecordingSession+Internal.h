#import <Foundation/Foundation.h>
#import "TSAIAudioRecordConfig.h"
#import "TSAIAudioRecordSessionResult.h"
#import "TSAudioRecordInterface.h"

@class TSAIAudioRecordInputReadiness, TSAIBudsRecordingTranscriptionController;
@protocol TSAINetworkStatusProvider;
@protocol TSAISystemAudioDriver;
@protocol AIBudsAIAudioRecordingServiceAPI;

NS_ASSUME_NONNULL_BEGIN

/** @brief Local capture with an optional cloud consumer @chinese 本地收音会话，云端仅作为可选的 PCM 消费者 */
@interface TSAIBudsLocalAudioRecordingSession : NSObject

/** @brief Whether an earlier cloud recording still owns its physical session
 * @chinese 之前的云端录音是否仍占用物理会话
 * @return EN: Whether the cloud recording is occupied. CN: 云端录音是否仍被占用。
 */
+ (BOOL)isCloudRecordingOccupied;

/**
 * @brief Retry an interrupted MltCloud stop once for the newly authorized provider.
 * @chinese 骆云重新鉴权后，通过原会话的服务重发被中断的停止请求。
 * @param service EN: Authorized MltCloud service. CN: 已鉴权的骆云录音服务。
 * @param provider EN: Provider for this connection. CN: 本次连接的 Provider。
 */
+ (void)resumeInterruptedStopWithService:(id<AIBudsAIAudioRecordingServiceAPI>)service
                               provider:(id)provider;

/** @brief Provider whose authorization last controlled this cloud recording.
 * @chinese 最近一次负责此云端录音启停的连接 Provider。
 */
@property (nonatomic, weak, nullable) id cloudProvider;

/** @brief Recording-scoped controller for recovery-enabled capture.
 * @chinese 开启恢复策略时本轮录音绑定的转写控制器。
 */
@property (nonatomic, strong, readonly, nullable) TSAIBudsRecordingTranscriptionController *transcriptionController;

/** @brief Whether local input is active @chinese 本地输入是否仍在收音 */
@property (nonatomic, assign, readonly) BOOL isCapturing;

/// 仅设备协同 Opus 会话使用，启动前设置，其他路由保持原有计时。
@property (nonatomic, strong, nullable) TSAIAudioRecordInputReadiness *inputReadiness;

/**
 * @brief Whether incoming PCM is currently dropped
 * @chinese 当前是否丢弃收到的 PCM（暂停态）
 *
 * @discussion
 * [EN]: Set on the main queue. While paused the input watchdog is kept alive and
 *       PCM is neither written locally nor sent to the cloud.
 * [CN]: 在主队列设置。暂停期间输入看门狗保持存活，PCM 既不写本地也不送云端。
 */
@property (nonatomic, assign) BOOL isPaused;

/** @brief Thread-safe expiry check for this recording's optional cloud service.
 * @chinese 当前录音可选云服务的跨队列过期判断，开始转写前设置。
 */
@property (nonatomic, copy, nullable) BOOL (^authorizationExpired)(void);

/** @brief Resolve the frozen owner's currently authorized cloud service
 * @chinese 动态解析冻结归属当前已鉴权的云服务；只用于显式开启的恢复策略
 */
@property (nonatomic, copy, nullable) id<AIBudsAIAudioRecordingServiceAPI> _Nullable (^serviceResolver)(void);

/** @brief Forward a real authorization change @chinese 转发真实鉴权状态变化 */
- (void)authorizationChanged;

/**
 * @brief Create an independent recording; call lifecycle methods on the main queue
 * @chinese 创建独立录音；生命周期方法在主队列调用
 * @param config EN: Frozen recording config. CN: 本次录音配置。
 * @param network EN: Shared network source. CN: 共用网络来源。
 * @param driver EN: Independent local input driver. CN: 独立本地输入驱动。
 * @param service EN: Authorized external-PCM service, or nil. CN: 已鉴权的外部 PCM 服务，允许为 nil。
 * @param audioHandler EN: Local PCM sink. CN: 本地 PCM 接收方。
 * @param resultHandler EN: Semantic result sink. CN: 语义结果接收方。
 * @param finishHandler EN: Local input completion. CN: 本地收音结束回调。
 * @return EN: Recording instance. CN: 录音实例。
 */
- (instancetype)initWithConfig:(TSAIAudioRecordConfig *)config
                       network:(nullable id<TSAINetworkStatusProvider>)network
                        driver:(id<TSAISystemAudioDriver>)driver
                       service:(nullable id<AIBudsAIAudioRecordingServiceAPI>)service
                  audioHandler:(nullable TSAudioRecordDataReceivedBlock)audioHandler
                 resultHandler:(nullable TSAIAudioRecordSessionResultHandler)resultHandler
                 finishHandler:(nullable TSAudioRecordFinishHandler)finishHandler;

/** @brief Start local input only @chinese 仅启动本地输入
 * @param error EN: Local input error. CN: 本地输入错误。
 * @return EN: Whether input started. CN: 本地输入是否启动成功。
 */
- (BOOL)startWithError:(NSError * _Nullable * _Nullable)error;
/** @brief Start optional transcription after local startup @chinese 本地启动后尝试转写，不影响收音 */
- (void)startTranscription;
/** @brief Append decoded device PCM @chinese 传入设备解码后的 PCM
 * @param data EN: 16 kHz mono Int16LE samples. CN: 16 kHz 单声道 Int16LE 数据。
 */
- (void)appendDevicePCM:(NSData *)data;
/** @brief Append App-captured PCM; ignored unless the config uses App input
 * @chinese 传入 App 采集的 PCM；仅当配置的音频提供方为 App 时生效
 * @param data EN: 16 kHz mono Int16LE samples. CN: 16 kHz 单声道 Int16LE 数据。
 */
- (void)appendExternalPCM:(NSData *)data;
/** @brief Stop and seal local input exactly once @chinese 一次性结束本地输入
 * @param reason EN: Capture stop reason. CN: 收音结束原因。
 * @param error EN: Local capture error, if any. CN: 本地收音错误，可为空。
 */
- (void)stopWithReason:(TSAudioRecordStopReason)reason error:(nullable NSError *)error;

@end
NS_ASSUME_NONNULL_END
