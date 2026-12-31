//
//  TSFitAIWatchFaceCoordinator+Private.h
//  TopStepFitKit
//
//  Created by Codex on 2026/8/11.
//

#import "TSFitAIWatchFaceCoordinator.h"
#import <TopStepInterfaceKit/TSFileTransferBatteryConfig.h>

#import <TopStepAIKit/TopStepAIKitCore.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <TopStepInterfaceKit/TSAIWatchFaceStore.h>

#import "TSFitAIWatchFaceImageProcessor.h"
#import "../../Core/AIWatchFace/Template/TSFitDialTemplateDownloader.h"
#import "../../Core/TSFitPeripheralDial/CustomDialTemplate/TSFitCustomDialTemplateResolver.h"
#import "../../Core/AIWatchFace/Transport/TSFitAIWatchFaceDeviceTransport.h"

@class TSFitDialTemplateResource;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Last proven device phase.
 * @chinese 依据真实设备交互确定当前可回复的阶段。
 */
typedef NS_ENUM(NSInteger, TSFitAIWatchFaceReplyPhase) {
    TSFitAIWatchFaceReplyPhaseUnknown,
    TSFitAIWatchFaceReplyPhaseText,
    TSFitAIWatchFaceReplyPhaseImage,
    TSFitAIWatchFaceReplyPhasePreview,
    TSFitAIWatchFaceReplyPhaseDial,
    TSFitAIWatchFaceReplyPhaseTransfer
};

/**
 * @brief Shared session state and dependencies for the AI watch face coordinator.
 * @chinese AI 表盘协调器各分类共用的会话状态与依赖。
 */
@interface TSFitAIWatchFaceCoordinator ()

/**
 * @brief Platform store.
 * @chinese 设备所属的观察存储。
 */
@property (nonatomic, weak, nullable) TSAIWatchFaceStore *watchFaceStore;

/**
 * @brief Original binding.
 * @chinese 接受语音时的绑定范围。
 */
@property (nonatomic, copy, nullable) NSString *scopeID;

/**
 * @brief Original link generation.
 * @chinese 本次请求所处连接代次。
 */
@property (nonatomic, copy, nullable) NSString *connectionID;

/**
 * @brief Image revision.
 * @chinese 本次图片版本，独立于会话。
 */
@property (nonatomic, copy, nullable) NSString *imageID;

/**
 * @brief Current session identity.
 * @chinese 与内部令牌分离的公开会话标识。
 */
@property (nonatomic, copy, nullable) NSString *sessionID;

/**
 * @brief Claim source.
 * @chinese 本轮唯一确认来源。
 */
@property (nonatomic, assign) TSAIWatchFaceSource confirmationSource;

/**
 * @brief Actual installation result.
 * @chinese 实际安装结果。
 */
@property (nonatomic, assign) TSAIWatchFaceInstallOutcome installOutcome;

/**
 * @brief Last measured percentage.
 * @chinese 当前实际安装进度。
 */
@property (nonatomic, strong, nullable) NSNumber *transferProgress;

/**
 * @brief Confirmed phase.
 * @chinese 最后已证实的设备阶段。
 */
@property (nonatomic, assign) TSFitAIWatchFaceReplyPhase replyPhase;

/**
 * @brief Clock deadline for the current session.
 * @chinese 整轮的单调时钟截止点。
 */
@property (nonatomic, assign) NSTimeInterval overallDeadlineUptime;

/**
 * @brief Clock deadline for the current stage.
 * @chinese 当前阶段的单调时钟截止点。
 */
@property (nonatomic, assign) NSTimeInterval stageDeadlineUptime;

/**
 * @brief Sequential timer revision.
 * @chinese 阶段计时器代次。
 */
@property (nonatomic, assign) NSUInteger stageGeneration;

/**
 * @brief Projected wait deadline.
 * @chinese 已发布的等待截止日期。
 */
@property (nonatomic, strong, nullable) NSDate *confirmationDeadline;

/**
 * @brief First install interruption awaiting completion.
 * @chinese 等待底层结果的首个中断原因。
 */
@property (nonatomic, strong, nullable) NSError *pendingInstallError;

/**
 * @brief Cancellation awaiting confirmation.
 * @chinese 已提交取消但尚未证实中止。
 */
@property (nonatomic, assign) BOOL installCancellationPending;

/**
 * @brief First failure stage.
 * @chinese 进入内部终态前保存的故障位置。
 */
@property (nonatomic, assign) TSAIWatchFaceStage failedStage;

/**
 * @brief Explicit preview rejection.
 * @chinese 等待阶段的明确表端拒绝。
 */
@property (nonatomic, assign) BOOL previewRejected;

/**
 * @brief Owning Context
 * @chinese 所属 Context，弱引用避免循环持有
 */
@property (nonatomic, weak, nullable) TSAIContext *boundContext;

/**
 * @brief Device identity
 * @chinese 当前生命周期绑定的设备身份
 */
@property (nonatomic, copy, nullable) NSString *boundDeviceIdentifier;

/**
 * @brief Exact business request
 * @chinese 当前业务的精确请求
 */
@property (nonatomic, copy, nullable) TSAIStartRequest *currentRequest;

/**
 * @brief Complete recording
 * @chinese 最终完整 PCM
 */
@property (nonatomic, copy, nullable) NSData *completePCMData;

/**
 * @brief Terminal error
 * @chinese 本轮终态错误
 */
@property (nonatomic, strong, nullable) NSError *terminalError;

/**
 * @brief Non-cancellable build in progress
 * @chinese 不可取消的造包任务正在进行
 */
@property (nonatomic, assign) BOOL isDialBuildInProgress;

/**
 * @brief Release deferred ownership after native work settles
 * @chinese 原生任务收口后释放延迟保留的业务归属
 */
- (void)completePendingBusinessIfIdle;

/**
 * @brief Check whether the SDK business scope is active
 * @chinese 检查 SDK 业务作用域是否仍有效
 *
 * @return
 * EN: YES for the active Context and device.
 * CN: 当前 Context 和设备有效时返回 YES。
 */
- (BOOL)isBusinessScopeCurrent;

/**
 * @brief Session rules.
 * @chinese 预览和确认安装共用同一份电量配置。
 */
@property (nonatomic, copy, nullable) TSFileTransferBatteryConfig *batteryConfig;

/**
 * @brief Link captured at admission.
 * @chinese 绑定预览与确认安装的原始连接代次。
 */
@property (nonatomic, assign) NSUInteger batteryConnectionGeneration;

/**
 * @brief Mutable session-state snapshot
 * @chinese 可写会话状态快照
 */
@property (atomic, assign, readwrite) TSFitAIWatchFaceSessionState sessionState;

/**
 * @brief Serial state queue
 * @chinese 状态串行队列
 */
@property (nonatomic, strong) dispatch_queue_t stateQueue;

/**
 * @brief Whether event listening has started
 * @chinese 是否已开始事件监听
 */
@property (nonatomic, assign) BOOL isStarted;

/**
 * @brief Whether the underlying dial installation is still running
 * @chinese 底层表盘安装是否仍在进行
 */
@property (nonatomic, assign) BOOL isDialInstallationInProgress;

/**
 * @brief Raw Fit event source
 * @chinese Fit 原始事件源
 */
@property (nonatomic, strong) TSFitAIEventSource *eventSource;

/**
 * @brief Active AI Context provider
 * @chinese 当前 AI Context 提供器
 */
@property (nonatomic, copy) TSFitAIWatchFaceContextProvider contextProvider;

/**
 * @brief Device command transport
 * @chinese 设备命令传输器
 */
@property (nonatomic, strong) id<TSFitAIWatchFaceDeviceTransporting> transport;

/**
 * @brief Shared template resolver
 * @chinese 共享模板解析器
 */
@property (nonatomic, strong) TSFitCustomDialTemplateResolver *templateResolver;

/**
 * @brief Template and style downloader
 * @chinese 模板与样式下载器
 */
@property (nonatomic, strong) TSFitDialTemplateDownloader *downloader;

/**
 * @brief Image processor
 * @chinese 图片处理器
 */
@property (nonatomic, strong) TSFitAIWatchFaceImageProcessor *imageProcessor;

/**
 * @brief Dial installer
 * @chinese 表盘安装器
 */
@property (nonatomic, strong) id<TSPeripheralDialInterface> dialInstaller;

/**
 * @brief Connected screen provider
 * @chinese 当前屏幕提供器
 */
@property (nonatomic, copy) TSFitAIWatchFaceScreenProvider screenProvider;

/**
 * @brief Current state-machine session
 * @chinese 当前状态机会话
 */
@property (nonatomic, strong) TSFitAIWatchFaceSession *session;

/**
 * @brief Active speech facade
 * @chinese 当前语音门面
 */
@property (nonatomic, strong, nullable) id<TSAISpeechInterface> activeSpeech;

/**
 * @brief Active image-generation facade
 * @chinese 当前图片生成门面
 */
@property (nonatomic, strong, nullable) id<TSAIImageGenerationInterface> activeImageGeneration;

/**
 * @brief Current speech task identifier
 * @chinese 当前语音任务标识
 */
@property (nonatomic, copy, nullable) NSString *speechTaskIdentifier;

/**
 * @brief Current image task identifier
 * @chinese 当前图片任务标识
 */
@property (nonatomic, copy, nullable) NSString *imageTaskIdentifier;

/**
 * @brief Current template resolution task
 * @chinese 当前模板解析任务
 */
@property (nonatomic, strong, nullable) TSFitCustomDialTemplateResolutionTask *templateResolutionTask;

/**
 * @brief Current style download task
 * @chinese 当前样式下载任务
 */
@property (nonatomic, strong, nullable) NSURLSessionTask *styleDownloadTask;

/**
 * @brief Processed images retained through installation
 * @chinese 安装完成前持有的派生图片
 */
@property (nonatomic, strong, nullable) TSFitAIWatchFaceProcessedImages *processedImages;

/**
 * @brief Resolved template resource
 * @chinese 已解析的模板资源
 */
@property (nonatomic, strong, nullable) TSFitDialTemplateResource *templateResource;

/**
 * @brief Downloaded template file
 * @chinese 已下载模板文件
 */
@property (nonatomic, strong, nullable) NSURL *templateFileURL;

/**
 * @brief SDK-owned template resolution
 * @chinese SDK 持有的模板解析结果
 */
@property (nonatomic, strong, nullable) TSFitResolvedDialTemplate *templateResolution;

/**
 * @brief Downloaded first-style image file
 * @chinese 已下载首样式图片文件
 */
@property (nonatomic, strong, nullable) NSURL *styleImageFileURL;

/**
 * @brief Current stage timer
 * @chinese 当前阶段计时器
 */
@property (nonatomic, strong, nullable) dispatch_source_t stageTimer;

/**
 * @brief Complete-flow timer
 * @chinese 整轮计时器
 */
@property (nonatomic, strong, nullable) dispatch_source_t overallTimer;

/**
 * @brief Stage timeout interval
 * @chinese 阶段超时时间
 */
@property (nonatomic, assign) NSTimeInterval stageTimeout;

/**
 * @brief Complete-flow timeout interval
 * @chinese 整轮超时时间
 */
@property (nonatomic, assign) NSTimeInterval overallTimeout;

/**
 * @brief Execute work asynchronously on the state queue
 * @chinese 在状态队列异步执行任务
 *
 * @param block
 * EN: Work to execute.
 * CN: 待执行任务。
 */
- (void)executeStateBlock:(dispatch_block_t)block;

/**
 * @brief Check the current token and state
 * @chinese 检查当前令牌与状态
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 *
 * @param state
 * EN: Required state.
 * CN: 要求的状态。
 *
 * @return
 * EN: YES when both match.
 * CN: 两者均匹配时返回 YES。
 */
- (BOOL)isCurrentToken:(NSString *)token state:(TSFitAIWatchFaceSessionState)state;

/**
 * @brief Advance the state machine and restart the stage timer
 * @chinese 推进状态机并重启阶段计时器
 *
 * @param state
 * EN: Destination state.
 * CN: 目标状态。
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 *
 * @return
 * EN: YES on success.
 * CN: 成功时返回 YES。
 */
- (BOOL)transitionToState:(TSFitAIWatchFaceSessionState)state token:(NSString *)token;

/**
 * @brief Finish and reset a session
 * @chinese 结束并重置会话
 *
 * @param state
 * EN: Terminal state.
 * CN: 终态。
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 */
- (void)finishSessionWithState:(TSFitAIWatchFaceSessionState)state token:(NSString *)token;

/**
 * @brief Freeze the first error and use the last proven device phase.
 * @chinese 首次失败统一收口并按已知设备阶段回报。
 *
 * @param error
 * EN: Source error.
 * CN: 原始错误。
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 */
- (void)failWithError:(NSError *)error token:(NSString *)token;

/**
 * @brief Remove downloaded files held by this flow
 * @chinese 删除当前流程持有的下载文件
 */
- (void)removeDownloadedFiles;

@end

/**
 * @brief Internal watch-face observation.
 * @chinese 每轮状态发布和确认裁决。
 */
@interface TSFitAIWatchFaceCoordinator (Observation) <TSAIWatchFaceRouting>

/**
 * @brief Capture the current binding and start observing a voice request.
 * @chinese 记录当前绑定和连接代次，开始观察本轮语音请求。
 *
 * @return
 * EN: NO if the connection or install slot changed.
 * CN: 连接或占用变化时返回 NO。
 */
- (BOOL)beginObservation;

/**
 * @brief Get the current operation stage.
 * @chinese 确定当前实际业务阶段。
 *
 * @return
 * EN: The current public stage, or TSAIWatchFaceStageNone when no stage applies.
 * CN: 当前对外公布的阶段，没有对应阶段时返回 TSAIWatchFaceStageNone。
 */
- (TSAIWatchFaceStage)currentOperationStage;

/**
 * @brief Publish a state snapshot for the current binding.
 * @chinese 为当前绑定发布一次状态快照。
 *
 * @param state
 * EN: Visible state.
 * CN: 公开状态。
 *
 * @param error
 * EN: First error for a failed state, otherwise nil.
 * CN: 失败时的首个错误，其他状态传 nil。
 *
 * @return
 * EN: YES if the snapshot was accepted or the request has no shared observation scope.
 * CN: 快照被接受或本轮没有共享观察范围时返回 YES。
 */
- (BOOL)publishState:(TSAIWatchFaceState)state error:(nullable NSError *)error;

/**
 * @brief Check the original binding and connection generation.
 * @chinese 校验原始绑定与连接代次。
 *
 * @return
 * EN: YES if the binding and generation still match or no connection ID was captured.
 * CN: 原绑定与连接代次仍匹配或未记录连接标识时返回 YES。
 */
- (BOOL)isWatchFaceConnectionCurrent;

/**
 * @brief Check the image, session token and state together.
 * @chinese 同时校验图片、会话令牌和当前状态。
 *
 * @param imageID
 * EN: Image version.
 * CN: 图片版本。
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 *
 * @param state
 * EN: Expected state.
 * CN: 目标状态。
 *
 * @return
 * EN: YES if the image, token and state all match.
 * CN: 图片、令牌和状态均匹配时返回 YES。
 */
- (BOOL)isCurrentImageID:(nullable NSString *)imageID token:(NSString *)token state:(TSFitAIWatchFaceSessionState)state;

/**
 * @brief Check whether the current device allows regeneration in this session.
 * @chinese 检查当前设备是否允许同轮重新生成图片。
 *
 * @return
 * EN: YES when the device matches a verified rule.
 * CN: 设备匹配已验证的规则时返回 YES。
 */
- (BOOL)matchesVerifiedRegenerationRule;

/**
 * @brief Consume an actual watch response.
 * @chinese 在本轮等待期间消费手表回复。
 *
 * @param confirmed
 * EN: Actual device confirmation.
 * CN: 表端确认结果。
 */
- (void)handleWatchConfirmation:(BOOL)confirmed;

/**
 * @brief Classify a raw bridge event.
 * @chinese 按真实会话阶段处理语音结束。
 *
 * @param reason
 * EN: Original interruption reason, or nil for an exit request.
 * CN: 原始中断原因，退出请求传 nil。
 *
 * @return
 * EN: YES if the coordinator handled the event and the bridge should skip its default termination logic.
 * CN: 协调器已处理该事件、设备桥应跳过默认结束逻辑时返回 YES。
 */
- (BOOL)consumeVoiceEndWithReason:(nullable NSNumber *)reason;

/**
 * @brief Monotonic time.
 * @chinese 与阶段计时同源的单调秒数。
 *
 * @return
 * EN: Uptime.
 * CN: 运行秒数。
 */
- (NSTimeInterval)monotonicTime;

/**
 * @brief Calendar date.
 * @chinese 当前墙钟日期。
 *
 * @return
 * EN: Current date.
 * CN: 当前日期。
 */
- (NSDate *)wallDate;

/**
 * @brief Earliest monotonic deadline.
 * @chinese 实际单调截止点。
 *
 * @return
 * EN: The earliest active session or stage deadline in uptime seconds, or zero if neither is set.
 * CN: 整轮与阶段截止点中较早的有效运行秒数，均未设置时返回零。
 */
- (NSTimeInterval)effectiveDeadline;

/**
 * @brief Project the effective deadline.
 * @chinese 投影实际等待截止日期。
 *
 * @return
 * EN: The confirmation deadline as a date, or nil without an active timed wait.
 * CN: 确认截止日期，未处于限时等待状态时返回 nil。
 */
- (nullable NSDate *)projectedConfirmationDeadline;

/**
 * @brief Refresh on a time adjustment.
 * @chinese 时间调整后按原单调期限刷新。
 */
- (void)refreshConfirmationDeadlineIfNeeded;

/**
 * @brief Expire the exact wait.
 * @chinese 检查对应阶段是否已到期。
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 *
 * @param imageID
 * EN: Image version.
 * CN: 图片版本。
 *
 * @param generation
 * EN: Stage generation.
 * CN: 阶段代次。
 *
 * @return
 * EN: YES when this exact wait expired and was marked as failed.
 * CN: 对应的等待已超时且已标记为失败时返回 YES。
 */
- (BOOL)expireWaitingImageIfNeededForToken:(NSString *)token imageID:(NSString *)imageID
                           stageGeneration:(NSUInteger)generation;
@end

/**
 * @brief Resolve templates, build watch faces and manage installation.
 * @chinese 负责解析模板、构建表盘与管理安装流程。
 */
@interface TSFitAIWatchFaceCoordinator (Dial)

/**
 * @brief Resolve and install the confirmed watch face
 * @chinese 解析并安装已确认的表盘
 *
 * @param token
 * EN: Session token.
 * CN: 会话令牌。
 */
- (void)resolveAndInstallDialForToken:(NSString *)token;

@end

NS_ASSUME_NONNULL_END
