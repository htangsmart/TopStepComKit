#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Business state.
 * @chinese 每个受理的会话最多确定一个终态。正常换图可以返回生成中。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceState) {
    /// 已就绪且无活动业务或终态摘要。未连接时查询为 nil。
    TSAIWatchFaceStateIdle = 0,
    /// 已开始接收本轮手表语音。只报告阶段，不返回原始录音。
    TSAIWatchFaceStateReceivingAudio = 1,
    /// 正在完成识别、发送识别结果或等待手表索图。自然停录并不结束本轮。
    TSAIWatchFaceStateRecognizing = 2,
    /// 正在生图、处理图片或传送预览。换图时旧 ID 立即失效。
    TSAIWatchFaceStateGenerating = 3,
    /// 预览已就绪。只有 canConfirm 为 YES 才开放 App 确认。
    TSAIWatchFaceStateWaitingForConfirmation = 4,
    /// 安装决定已生效，原图固定。可能正在排空通道、准备模板、造包或选位。
    TSAIWatchFaceStatePreparingDial = 5,
    /// 已有真实启动依据。等待传输、激活与必要的结果回写，100% 也不能提前成功。
    TSAIWatchFaceStateInstalling = 6,
    /// 用户在手表明确拒绝当前预览。正常结束，不报告业务错误。
    TSAIWatchFaceStateRejected = 7,
    /// 明确退出、已证实的请求替换或真实取消生效。App 关页不产生这个状态。
    TSAIWatchFaceStateCancelled = 8,
    /// 已满足平台规定的安装、激活和必要收尾条件。
    TSAIWatchFaceStateSucceeded = 9,
    /// 本轮业务失败。结合 failedStage、error 和 outcome 判断可否重试。
    TSAIWatchFaceStateFailed = 10,
};

/**
 * @brief Source of the installation decision.
 * @chinese 标明哪一端作出了安装决定。发起语音的一端可以与确认端不同。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceSource) {
    /// 尚未确认，例如正在生成、已拒绝或空闲。
    TSAIWatchFaceSourceNone = 0,
    /// 手表先确认，App 收起匹配的页面，不再发起安装。
    TSAIWatchFaceSourceWatch = 1,
    /// App 先确认。第二阶段手机独立提交图片时也使用此值。
    TSAIWatchFaceSourceApp = 2,
};

/**
 * @brief Known device installation outcome.
 * @chinese 与业务是否完成分开记录。结果无法核实时禁止默认重装。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceInstallOutcome) {
    /// 尚未开始安装或确定在写入前停止。已提交但去向不明时应使用 Unknown。
    TSAIWatchFaceInstallOutcomeNotStarted = 0,
    /// 已有真实启动依据，仍在等待设备结果。
    TSAIWatchFaceInstallOutcomeInProgress = 1,
    /// 已确认目标表盘安装生效。即使后续结果回写失败也保留。
    TSAIWatchFaceInstallOutcomeSucceeded = 2,
    /// 已明确安装失败，或启动后确认中止且未装成。用户真实取消时业务状态仍为 Cancelled。
    TSAIWatchFaceInstallOutcomeFailed = 3,
    /// 设备可能已收到文件或激活命令，但结果无法证明。重新核对前不要重装。
    TSAIWatchFaceInstallOutcomeUnknown = 4,
};

/**
 * @brief Stage of the first failure.
 * @chinese 仅随 Failed 给出最早导致业务失败的步骤。清理错误不覆盖原始故障。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceStage) {
    /// 当前没有业务故障。
    TSAIWatchFaceStageNone = 0,
    /// 手表采音或输入接收失败。
    TSAIWatchFaceStageAudio = 1,
    /// 识别、文本返回或等待索图失败。
    TSAIWatchFaceStageRecognition = 2,
    /// 图片生成失败，包括内容审核或服务拒绝。
    TSAIWatchFaceStageGeneration = 3,
    /// 预览加工、上传、就绪通知或进入等待窗口失败。
    TSAIWatchFaceStagePreview = 4,
    /// 等待用户确认超时或当前等待过程异常终止。
    TSAIWatchFaceStageConfirmation = 5,
    /// 制表准备、模板、样式、资源交接、造包或选位失败。
    TSAIWatchFaceStageBuild = 6,
    /// 安装提交、传输或激活失败。
    TSAIWatchFaceStageInstall = 7,
    /// 安装后的必要通道恢复或结果回写失败。检查 outcome，避免重复安装。
    TSAIWatchFaceStageResultSync = 8,
};

/**
 * @brief Reason for ending a subscription.
 * @chinese 仅限 SDK 主动作废。临时断连和正常业务结束不属于失效。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceInvalidationReason) {
    /// 当前手表被另一设备替换。清空旧图片并等待新设备就绪。
    TSAIWatchFaceInvalidationReasonDeviceChanged = 0,
    /// 同一设备重新建立绑定后，已确认的连接用户标识发生变化。宿主静默切号需自行注销。
    TSAIWatchFaceInvalidationReasonBindingUserChanged = 1,
    /// 当前 SDK 平台切换。重新获取 dial 并检查可选方法。
    TSAIWatchFaceInvalidationReasonPlatformChanged = 2,
    /// 设备解绑且未指定替换设备。停止使用旧订阅。
    TSAIWatchFaceInvalidationReasonUnbound = 3,
    /// SDK 重置或所属实例被清理。新实例就绪后重新注册。
    TSAIWatchFaceInvalidationReasonSDKReset = 4,
};

/**
 * @brief Error domain for AI watch faces.
 * @chinese 模块错误域。userInfo 至少含 NSLocalizedDescriptionKey，有安全的根因时附 NSUnderlyingErrorKey。
 */
FOUNDATION_EXPORT NSErrorDomain const TSAIWatchFaceErrorDomain;

/**
 * @brief Actionable AI watch face errors.
 * @chinese 命令错误只经 completion 返回。业务失败才写入快照。底层细节保留在脱敏的原始错误中。
 */
typedef NS_ENUM(NSInteger, TSAIWatchFaceErrorCode) {
    /// 原因无法进一步分类。展示可读说明，记录脱敏诊断编号。
    TSAIWatchFaceErrorUnknown = 1000,
    /// 设备、能力、授权或当前路径不可用。核对连接、权限和目标机型。
    TSAIWatchFaceErrorUnavailable = 1001,
    /// 安装资源正被其他业务占用。等待实际释放后再提交仍有效的图片。
    TSAIWatchFaceErrorBusy = 1002,
    /// 图片版本为空、已换图、已撤回或不属于该绑定。不要据新快照自动重试。
    TSAIWatchFaceErrorStaleImage = 1003,
    /// 同一有效图片已经被另一端或本端确认。继续观察原任务。
    TSAIWatchFaceErrorAlreadyConfirmed = 1004,
    /// 已超过有效业务期限。确认设备恢复后再开启新轮。
    TSAIWatchFaceErrorTimeout = 1005,
    /// 非预期断连。重连后核对结果，未知时避免重装。
    TSAIWatchFaceErrorDisconnected = 1006,
    /// 网络确实不可用。提示检查网络，恢复后由用户发起新请求。
    TSAIWatchFaceErrorNetworkUnavailable = 1012,
    /// 服务明确拒绝输入内容。引导调整描述或素材，不向用户展示原始审核信息。
    TSAIWatchFaceErrorContentRejected = 1013,
    /// 设备电量未满足传输条件。按实际设备策略提示充电。
    TSAIWatchFaceErrorInsufficientBattery = 1014,
    /// 设备明确报告空间不足。提醒检查可用表盘位置或存储。
    TSAIWatchFaceErrorInsufficientStorage = 1015,
    /// 输入为空、格式不受支持或参数不符合约束。图片版本失效单独使用 StaleImage。
    TSAIWatchFaceErrorInvalidInput = 1016,
};

NS_ASSUME_NONNULL_END
