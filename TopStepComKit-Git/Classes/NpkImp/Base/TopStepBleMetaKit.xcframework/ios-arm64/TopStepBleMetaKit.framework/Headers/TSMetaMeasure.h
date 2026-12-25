//
//  TSMetaMeasure.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/7/30.
//

#import "TSBusinessBase.h"
#import "PbDataParam.pbobjc.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Measurement action type
 * @chinese 测量动作类型
 */
typedef NS_ENUM(NSInteger, TSMetaMeasureAction) {
    /// 停止测量 (Stop measurement)
    eTSMetaMeasureActionStop = 0,
    /// 开始测量 (Start measurement)
    eTSMetaMeasureActionStart = 1
};

/**
 * @brief Device-reported reason for stopping a real-time measurement.
 * @chinese 设备上报的实时测量停止原因，仅在停止动作中有效。
 */
typedef NS_ENUM(int32_t, TSMetaMeasureStopReason) {
    /// Normal end or omitted reason / 正常结束或未携带原因
    TSMetaMeasureStopReasonNormal = 0,
    /// Device not worn / 设备未佩戴
    TSMetaMeasureStopReasonNotWorn = 1
};

@interface TSMetaMeasure : TSBusinessBase

/**
 * @brief Start health measurement
 * @chinese 开始健康测量
 *
 * @param measureModel
 * [EN]: Measurement parameters including type, action, and duration
 * [CN]: 测量参数，包括类型、动作和持续时间
 *
 * @param completion
 * [EN]: Completion callback that indicates the success or failure of starting measurement
 * [CN]: 完成回调，指示开始测量的成功或失败
 *
 * @discussion
 * [EN]: Initiates a health measurement session based on the provided parameters.
 *     The device will start collecting health data according to the specified
 *     measurement type and duration. Only one measurement type can be active at a time.
 * [CN]: 根据提供的参数启动健康测量会话。
 *     设备将根据指定的测量类型和持续时间开始收集健康数据。
 *     一次只能激活一种测量类型。
 *
 * @note
 * [EN]: Supported measurement types include heart rate (1), blood oxygen (2), 
 *     blood pressure (3), and stress (4). Check device capabilities before starting.
 * [CN]: 支持的测量类型包括心率(1)、血氧(2)、血压(3)和压力(4)。
 *     开始前请检查设备功能。
 */
+ (void)startMeasureWithParam:(TSMetaRealtimeModel *)measureModel 
                   completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Stop health measurement
 * @chinese 停止健康测量
 *
 * @param measureModel
 * [EN]: Set the active measurement type and action to eTSMetaMeasureActionStop.
 * [CN]: 指定当前测量类型，并将 action 设为 eTSMetaMeasureActionStop。
 *
 * @param completion
 * [EN]: Completion callback that indicates the success or failure of stopping measurement
 * [CN]: 完成回调，指示停止测量的成功或失败
 *
 * @discussion
 * [EN]: Both start and stop commands send only type, action and duration.
 * [CN]: 开始和停止指令均只发送 type、action、duration，忽略设备上报专用的 reason。
 *
 * @note
 * [EN]: If no measurement is currently active, this method will return success.
 *     Stopping measurement does not affect auto monitor configurations.
 *     The measureModel.type should match the currently active measurement type.
 * [CN]: 如果当前没有活跃的测量，此方法将返回成功。
 *     停止测量不会影响自动监测配置。
 *     measureModel.type 应与当前活跃的测量类型匹配。
 */
+ (void)stopMeasureWithParam:(TSMetaRealtimeModel *)measureModel 
                  completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Register measurement data change notification
 * @chinese 注册测量数据变化通知
 *
 * @param observer 
 * EN: Callback block invoked when measurement data is received
 *     - realtimeData: Real-time measurement data from device, nil if error occurs
 *     - error: Error information if data reception fails, nil if successful
 * CN: 当收到测量数据时触发的回调块
 *     - realtimeData: 设备发送的实时测量数据，发生错误时为nil
 *     - error: 数据接收失败时的错误信息，成功时为nil
 *
 * @discussion
 * EN: This method registers a notification listener for real-time measurement data.
 *     After starting a measurement with startMeasureWithParam:completion:, the device will
 *     periodically send measurement data to the app. This observer will be called
 *     each time new measurement data is received.
 *     
 *     The observer will continue to receive data until:
 *     1. The measurement is stopped with stopMeasureWithParam:completion:
 *     2. The device disconnects
 *     3. The app is terminated
 * CN: 此方法注册实时测量数据的通知监听器。
 *     在调用startMeasureWithParam:completion:开始测量后，设备会定期向App发送测量数据。
 *     每次收到新的测量数据时，此观察者都会被调用。
 *     
 *     观察者将持续接收数据，直到：
 *     1. 调用stopMeasureWithParam:completion:停止测量
 *     2. 设备断开连接
 *     3. App被终止
 *
 * @note
 * EN: 1. Multiple observers can be registered simultaneously
 *     2. The observer callback will be called on the main thread
 *     3. It's recommended to register the observer before starting the measurement
 *     4. The measurement must be started first before data will be received
 *     5. The observer will receive data for all measurement types
 * CN: 1. 可以同时注册多个观察者
 *     2. 观察者回调将在主线程中调用
 *     3. 建议在开始测量之前注册观察者
 *     4. 必须先开始测量才能接收到数据
 *     5. 观察者将接收所有测量类型的数据
 */
+ (void)registerMeasurementDataDidChanged:(void (^ _Nullable)(TSMetaRealtimeData * _Nullable realtimeData, NSError * _Nullable error))observer;

/**
 * @brief Register the callback for real-time measurement end notifications.
 * @chinese 注册实时测量结束通知回调。
 *
 * @param didFinished
 * EN: The four measurement types share one callback on the main queue. Normal completion
 *     delivers YES and nil. Failure delivers NO and an error. Pass nil to remove only this listener.
 * CN: 四种测量共用一个主队列回调。正常结束返回 YES 和 nil，失败返回 NO 和错误。
 *     传 nil 仅注销结束监听，不影响实时数据监听。
 *
 * @discussion
 * [EN]: For stops (action = 0) of types 1–4, a missing or zero reason means normal completion.
 *       Reason 1 reports TSErrorDeviceNotWorn (2008). Other nonzero reasons report
 *       eTSErrorTaskExecutionFailed (5002). Successfully received empty notifications and
 *       legacy stops with type 0 and reason 0 also succeed. Non-stop actions and other
 *       invalid type combinations are ignored.
 * [CN]: 对于类型 1 至 4 的停止通知（action = 0），reason 缺省或为 0 表示正常结束。
 *       reason 为 1 返回设备未佩戴 TSErrorDeviceNotWorn（2008），其他非零原因返回
 *       eTSErrorTaskExecutionFailed（5002）。成功收到的空通知，以及 type 和 reason
 *       均为 0 的旧版停止通知，也按正常结束处理。忽略非停止动作及其他非法类型组合。
 *
 * @note
 * [EN]: Decoding failures and invalid wire types for type, action or reason in a stop
 *       report eTSErrorDataFormatError (4003). Errors delivered to this listener are preserved.
 *       A reported receive failure without an error yields eTSErrorTransmissionInterrupted (6002).
 *       Frames discarded before delivery do not trigger this callback.
 * [CN]: 解码失败或停止通知中 type、action、reason 的编码类型错误，返回数据格式错误（4003）。
 *       透传通知层交付的错误。通知层报告接收失败但未提供错误时，返回传输中断（6002）。
 *       在分派前已丢弃的帧不会触发本回调。
 */
+ (void)registerActivityMeasureDidFinished:(void (^ _Nullable)(BOOL success, NSError * _Nullable error))didFinished;

@end

NS_ASSUME_NONNULL_END
