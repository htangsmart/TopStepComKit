#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>
#import "TSAIStartRequest.h"

NS_ASSUME_NONNULL_BEGIN

/** @brief Explicit start origin, rejecting the unset value @chinese 未设置时无效，仅接受两种显式来源 */
typedef NS_ENUM(NSInteger, TSAIStartOriginPolicy) {
    /** @brief Reject missing origin @chinese 来源未指定，必须拒绝 */
    TSAIStartOriginPolicyInvalid = 0,
    /** @brief Never consume a pending device request @chinese 仅 App 发起，不能领取待处理设备请求 */
    TSAIStartOriginPolicyAppInitiatedOnly = 1,
    /** @brief Accept only the original request @chinese 只领取身份匹配的原始设备请求 */
    TSAIStartOriginPolicyMatchingDeviceRequest = 2,
};

/** @brief TSAIClaimStage @chinese 请求的领取阶段 */
typedef NS_ENUM(NSInteger, TSAIClaimStage) {
    TSAIClaimStageUnknown = 0,
    TSAIClaimStagePending = 1,
    TSAIClaimStagePreparing = 2,
    TSAIClaimStageClaimed = 3,
    TSAIClaimStageActive = 4,
    TSAIClaimStageRollingBack = 5,
    TSAIClaimStageRolledBack = 6,
    TSAIClaimStageDraining = 7,
    TSAIClaimStageEnded = 8,
};

/** @brief TSAITerminalSource @chinese 首个确定的终止来源 */
typedef NS_ENUM(NSInteger, TSAITerminalSource) {
    TSAITerminalSourceUnknown = 0,
    TSAITerminalSourceRejected = 1,
    TSAITerminalSourceExpired = 2,
    TSAITerminalSourceUser = 3,
    TSAITerminalSourceDevice = 4,
    TSAITerminalSourceService = 5,
    TSAITerminalSourceFailure = 6,
    TSAITerminalSourceSuperseded = 7,
    TSAITerminalSourceDisconnect = 8,
};

/** @brief TSAIStopOwner @chinese 实际停止责任 */
typedef NS_ENUM(NSInteger, TSAIStopOwner) {
    TSAIStopOwnerUnknown = 0,
    TSAIStopOwnerNone = 1,
    TSAIStopOwnerOrchestrator = 2,
    TSAIStopOwnerDevice = 3,
    TSAIStopOwnerAlreadyStopping = 4,
    TSAIStopOwnerEnded = 5,
};

/** @brief TSAIFileDisposition @chinese 文件证据 */
typedef NS_ENUM(NSInteger, TSAIFileDisposition) {
    TSAIFileDispositionUnknown = 0,
    TSAIFileDispositionNotApplicable = 1,
    TSAIFileDispositionOpen = 2,
    TSAIFileDispositionSealed = 3,
    TSAIFileDispositionVerified = 4,
    TSAIFileDispositionIsolated = 5,
    TSAIFileDispositionFailed = 6,
};

// 可通过录音事务订阅接收已确认的暂停和继续事件。
#define TSAI_HAS_RECORDING_PAUSE_EVENTS 1

/** @brief TSAIBusinessSignal @chinese 受限业务事件 */
typedef NS_ENUM(NSInteger, TSAIBusinessSignal) {
    TSAIBusinessSignalInvalid = 0,
    TSAIBusinessSignalRequest = 1,
    TSAIBusinessSignalInput = 2,
    TSAIBusinessSignalTurnEnd = 3,
    TSAIBusinessSignalLanguage = 4,
    TSAIBusinessSignalStopIntent = 5,
    TSAIBusinessSignalInterruption = 6,
    TSAIBusinessSignalInvalidation = 7,
    TSAIBusinessSignalEnded = 8,
    TSAIBusinessSignalMediaOutput = 9,
    /** @brief Recording paused after confirmation. @chinese 原录音已确认暂停，操作仍处于活动阶段。 */
    TSAIBusinessSignalRecordingPaused = 10,
    /** @brief Recording resumed after confirmation. @chinese 原录音已确认继续，操作仍处于活动阶段。 */
    TSAIBusinessSignalRecordingResumed = 11,
};

/** @brief Immutable operation issued by the owning service @chinese 由服务在进入异步边界前签发，使用时必须核对签发记录和原对象身份 */
@protocol TSAITransaction <NSObject>
/** @brief operationID @chinese 业务操作号，不可复用 */
@property (nonatomic, copy, readonly) NSUUID *operationID;
/** @brief accountEpoch @chinese 账号或游客代次 */
@property (nonatomic, copy, readonly) NSUUID *accountEpoch;
/** @brief contextID @chinese 原上下文 */
@property (nonatomic, copy, readonly) NSUUID *contextID;
/** @brief providerEpoch @chinese 服务代次 */
@property (nonatomic, copy, readonly) NSUUID *providerEpoch;
/** @brief connectionID @chinese 仅设备路径需要 */
@property (nonatomic, copy, readonly, nullable) NSUUID *connectionID;
/** @brief bridgeID @chinese 原桥 */
@property (nonatomic, copy, readonly, nullable) NSUUID *bridgeID;
/** @brief claimID @chinese 原认领 */
@property (nonatomic, copy, readonly, nullable) NSUUID *claimID;
/** @brief requestTransactionID @chinese 原请求不可复用的事务代次 */
@property (nonatomic, copy, readonly, nullable) NSUUID *requestTransactionID;
/** @brief requestIdentifier @chinese 原始请求号 */
@property (nonatomic, copy, readonly, nullable) NSString *requestIdentifier;
/** @brief requestToken @chinese 仅设备对话必需 */
@property (nonatomic, copy, readonly, nullable) NSString *requestToken;
/** @brief sourceRequest @chinese 精确录音原对象 */
@property (nonatomic, strong, readonly, nullable) TSAIStartRequest *sourceRequest;
/** @brief coordination @chinese 原方向和场景 */
@property (nonatomic, copy, readonly, nullable) TSAIDeviceCoordination *coordination;
/** @brief Monotonic deadline in seconds @chinese 单调时钟绝对截止秒，到达或超过时过期 */
@property (nonatomic, assign, readonly) NSTimeInterval deadline;
@end

/** @brief TSAITransactionReport @chinese 区分回执、停意图、终态和物理释放 */
@protocol TSAITransactionReport <NSObject>
/** @brief operation @chinese 原操作 */
@property (nonatomic, strong, readonly) id<TSAITransaction> operation;
/** @brief stage @chinese 领取阶段 */
@property (nonatomic, assign, readonly) TSAIClaimStage stage;
/** @brief signal @chinese 业务事件 */
@property (nonatomic, assign, readonly) TSAIBusinessSignal signal;
/** @brief source @chinese 终止来源 */
@property (nonatomic, assign, readonly) TSAITerminalSource source;
/** @brief stopOwner @chinese 唯一停止责任 */
@property (nonatomic, assign, readonly) TSAIStopOwner stopOwner;
/** @brief taskID @chinese 业务标识，仅关联 */
@property (nonatomic, copy, readonly, nullable) NSString *taskID;
/** @brief sessionID @chinese 原会话 */
@property (nonatomic, copy, readonly, nullable) NSString *sessionID;
/** @brief reservationID @chinese 原预约 */
@property (nonatomic, copy, readonly, nullable) NSUUID *reservationID;
/** @brief revision @chinese 本操作事件序号 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief canCancelRequest @chinese 待请求仍可取消 */
@property (nonatomic, assign, readonly) BOOL canCancelRequest;
/** @brief coordinationRetained @chinese 占用仍保留 */
@property (nonatomic, assign, readonly) BOOL coordinationRetained;
/** @brief releaseEvidence @chinese 独立释放证据 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence releaseEvidence;
/** @brief error @chinese 原始错误 */
@property (nonatomic, copy, readonly, nullable) NSError *error;
@end

/** @brief TSAIDrainReport @chinese 每个任务独立清退一次 */
@protocol TSAIDrainReport <TSAITransactionReport>
/** @brief submitted @chinese 已经提交 */
@property (nonatomic, assign, readonly) BOOL submitted;
/** @brief ended @chinese 已得终态 */
@property (nonatomic, assign, readonly) BOOL ended;
/** @brief inputClosed @chinese 输入关闭 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence inputClosed;
/** @brief playbackDrained @chinese 输出排空 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence playbackDrained;
/** @brief audioReleased @chinese 仲裁释放 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence audioReleased;
/** @brief writesDrained @chinese 写入排空 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence writesDrained;
/** @brief fileState @chinese 原文件状态 */
@property (nonatomic, assign, readonly) TSAIFileDisposition fileState;
/** @brief handoffDrained @chinese 宿主通道交接 */
@property (nonatomic, assign, readonly) TSDeviceAIEvidence handoffDrained;
/** @brief timedOut @chinese 等待超时 */
@property (nonatomic, assign, readonly) BOOL timedOut;
/** @brief unresolved @chinese 未决原因 */
@property (nonatomic, copy, readonly) NSArray<NSString *> *unresolved;
@end

/** @brief TSAITransactionReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAITransactionReply)(id<TSAITransactionReport> _Nullable value, NSError * _Nullable error);
/** @brief TSAIDrainReply @chinese 成功返回原请求的结果，失败返回对应错误 */
typedef void (^TSAIDrainReply)(id<TSAIDrainReport> _Nullable value, NSError * _Nullable error);

NS_ASSUME_NONNULL_END
