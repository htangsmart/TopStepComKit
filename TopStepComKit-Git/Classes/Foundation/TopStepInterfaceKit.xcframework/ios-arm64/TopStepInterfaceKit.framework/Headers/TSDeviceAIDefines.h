//
//  TSDeviceAIDefines.h
//  TopStepInterfaceKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Lifetime of a bridge for one device connection.
 * @chinese 单次设备连接对应的桥状态。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIBridgeState) {
    TSDeviceAIBridgeStateWaitingForDevice = 0,
    TSDeviceAIBridgeStateReady = 1,
    TSDeviceAIBridgeStateRetiring = 2,
    TSDeviceAIBridgeStateRetired = 3,
};

/**
 * @brief Device support for an operation under the supplied coordination.
 * @chinese 设备在给定场景及路由下对操作的支持情况。
 */
typedef NS_ENUM(NSInteger, TSDeviceAISupport) {
    TSDeviceAISupportUnknown = 0,
    TSDeviceAISupportUnsupported = 1,
    TSDeviceAISupportSupported = 2,
};

/**
 * @brief Content stream addressed by a cumulative text snapshot.
 * @chinese 累计文本快照所属的文字流。
 */
typedef NS_ENUM(NSInteger, TSDeviceAITextKind) {
    TSDeviceAITextKindOriginal = 0,
    TSDeviceAITextKindTranslated = 1,
    TSDeviceAITextKindChatQuestion = 2,
    TSDeviceAITextKindChatAnswer = 3,
};

/**
 * @brief Control requested by a device during an active interaction.
 * @chinese 设备在交互期间发起的控制请求。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIControl) {
    TSDeviceAIControlPauseRecording = 0,
    TSDeviceAIControlResumeRecording = 1,
    TSDeviceAIControlPlayTranslation = 2,
    TSDeviceAIControlStopTranslation = 3,
};

/**
 * @brief Device operations available for capability queries.
 * @chinese 可按设备能力查询的操作。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIOperation) {
    TSDeviceAIOperationUnknown = 0,
    TSDeviceAIOperationStart = 1,
    TSDeviceAIOperationAccept = 2,
    TSDeviceAIOperationQuestionText = 3,
    TSDeviceAIOperationAnswerSnapshot = 4,
    TSDeviceAIOperationServiceReady = 5,
    TSDeviceAIOperationProcessingFailure = 6,
    TSDeviceAIOperationChatText = 7,
    TSDeviceAIOperationTranslationText = 8,
    TSDeviceAIOperationRecordingFinishInput = 9,
    TSDeviceAIOperationRecordingPauseResume = 10,
    TSDeviceAIOperationRecordingTranscript = 11,
    TSDeviceAIOperationPCMOutput = 12,
    TSDeviceAIOperationWatchFaceTranscript = 13,
    TSDeviceAIOperationWatchFaceImage = 14,
};

/**
 * @brief Reason for rejecting a pending device request.
 * @chinese 拒绝待受理设备请求的原因。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIRejectionReason) {
    TSDeviceAIRejectionReasonUnknown = 0,
    TSDeviceAIRejectionReasonUserDeclined = 1,
    TSDeviceAIRejectionReasonUnsupported = 2,
    TSDeviceAIRejectionReasonBusy = 3,
    TSDeviceAIRejectionReasonServiceUnavailable = 4,
    TSDeviceAIRejectionReasonAuthenticationFailed = 5,
    TSDeviceAIRejectionReasonTimeout = 6,
};

/**
 * @brief Terminal outcome of an admitted device interaction.
 * @chinese 已受理设备交互的结束原因。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIEndReason) {
    TSDeviceAIEndReasonUnknown = 0,
    TSDeviceAIEndReasonCompleted = 1,
    TSDeviceAIEndReasonCancelled = 2,
    TSDeviceAIEndReasonFailed = 3,
    TSDeviceAIEndReasonDeviceExited = 4,
    TSDeviceAIEndReasonDisconnected = 5,
    TSDeviceAIEndReasonTimedOut = 6,
    TSDeviceAIEndReasonPlatformChanged = 7,
    TSDeviceAIEndReasonDelegateChanged = 8,
    TSDeviceAIEndReasonRejected = 9,
};

/**
 * @brief AI processing stage to report to the device.
 * @chinese 需要向设备报告的 AI 处理阶段。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIProcessingStage) {
    TSDeviceAIProcessingStageRecognition = 0,
    TSDeviceAIProcessingStageAnswer = 1,
    TSDeviceAIProcessingStageTranslation = 2,
    TSDeviceAIProcessingStageWatchFace = 3,
};

/**
 * @brief Processing failure that can be represented to the device.
 * @chinese 可反馈给设备的标准化处理错误。
 */
typedef NS_ENUM(NSInteger, TSDeviceAIProcessingFailure) {
    TSDeviceAIProcessingFailureUnknown = 0,
    TSDeviceAIProcessingFailureNoSpeech = 1,
    TSDeviceAIProcessingFailureNetworkUnavailable = 2,
    TSDeviceAIProcessingFailureServiceUnavailable = 3,
    TSDeviceAIProcessingFailureInvalidContent = 4,
};

/**
 * @brief Delivers the result of one bridge command.
 * @chinese 回报一次设备桥调用的执行结果。
 *
 * @param error
 * EN: Nil on success. Otherwise inspect the device error domain and code.
 * CN: 成功时为空；失败时按设备错误域和错误码处理。
 */
typedef void (^TSDeviceAICompletionBlock)(NSError * _Nullable error);

/**
 * @brief Delivers the final result of an App-initiated start command.
 * @chinese 回报 App 主动启动设备交互的最终结果。
 *
 * @param sessionID
 * EN: The ID returned synchronously at admission, or nil on failure.
 * CN: 成功时为受理时同步返回的同一 ID，失败时为空。
 *
 * @param error
 * EN: Nil on successful start, otherwise the reason for failure.
 * CN: 启动成功时为空，失败时给出原因。
 */
typedef void (^TSDeviceAIStartCompletionBlock)(NSString * _Nullable sessionID, NSError * _Nullable error);

NS_ASSUME_NONNULL_END
