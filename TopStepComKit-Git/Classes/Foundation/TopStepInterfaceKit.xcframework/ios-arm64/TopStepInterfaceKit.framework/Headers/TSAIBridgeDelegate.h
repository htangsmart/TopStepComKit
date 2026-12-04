//
//  TSAIBridgeDelegate.h
//  TopStepInterfaceKit
//

#import <TopStepInterfaceKit/TSDeviceAIDefines.h>

NS_ASSUME_NONNULL_BEGIN

@protocol TSAIBridgeInterface;
@class TSAIDeviceCoordination, TSDeviceAIWatchFaceImageRequest;

/**
 * @brief Receives device events asynchronously and in order on the originating bridge's serial callback queue.
 * @chinese 在原桥的串行回调队列上异步接收设备事件，宿主须强持有代理。
 */
@protocol TSAIBridgeDelegate <NSObject>

@required

#pragma mark - 设备 AI 交互的启动与结束

/**
 * @brief Offers a pending request with its ID before device audio is released.
 * @chinese 交付设备待启动请求与已登记的 ID，处理方用原桥接受或拒绝一次。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param coordination
 * EN: The immutable scene, initiator and audio configuration.
 * CN: 不可变的设备场景、发起方和音频配置。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didReceiveStartRequestWithCoordination:(TSAIDeviceCoordination *)coordination
                                 sessionID:(NSString *)sessionID;

/**
 * @brief Reports exactly one terminal outcome for an issued ID to its original delegate.
 * @chinese 向原代理交付已公布 ID 的唯一终态。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 *
 * @param reason
 * EN: The reason for ending the interaction.
 * CN: 交互的结束原因。
 *
 * @param error
 * EN: Nil for normal completion, otherwise the associated error when available.
 * CN: 正常完成时为空，异常结束时可携带相关错误。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didEndSessionWithID:(NSString *)sessionID
                 reason:(TSDeviceAIEndReason)reason
                  error:(nullable NSError *)error;

#pragma mark - 设备录音事件

/**
 * @brief Delivers new, frame-aligned device PCM in order after a successful start.
 * @chinese 启动成功后按顺序交付新增的整帧设备 PCM；系统采音路径不触发此回调。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param pcmData
 * EN: New samples matching the inputPCMFormat of this interaction.
 * CN: 采样格式与本次交互 inputPCMFormat 一致的新增音频。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didReceiveInputPCMData:(NSData *)pcmData
                 sessionID:(NSString *)sessionID;

/**
 * @brief Reports the end of this input turn after the last audio data when the device signals it.
 * @chinese 设备报告本轮输入结束时，在末段音频之后交付；处理方仍可返回答案。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didFinishAudioInputTurnForSessionID:(NSString *)sessionID;

@optional

#pragma mark - 场景专属事件

/**
 * @brief Delivers a device request to control recording or translation playback.
 * @chinese 交付设备发起的录音或翻译播放控制请求。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param control
 * EN: Action requested by the device for this scene.
 * CN: 设备在当前场景请求的操作。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didReceiveControlRequest:(TSDeviceAIControl)control
                   sessionID:(NSString *)sessionID;

/**
 * @brief Requests an image for the indicated revision of a watch-face preview.
 * @chinese 请求生成指定版本的表盘预览图，提交时使用原 ID 和同一版本。
 *
 * @param aiBridge
 * EN: The bridge that received the device event.
 * CN: 接收设备事件的原桥。
 *
 * @param request
 * EN: Prompt, dimensions and revision of the requested preview.
 * CN: 预览所需的提示词、尺寸与版本号。
 *
 * @param sessionID
 * EN: The interaction ID issued by this bridge.
 * CN: 由此桥分配的原交互 ID。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)aiBridge
    didReceiveWatchFacePreviewRequest:(TSDeviceAIWatchFaceImageRequest *)request
                            sessionID:(NSString *)sessionID;

@end

/** @brief Optional extension for devices which report languages with audio packets.
 * @chinese 翻译事件附带语言时可实现此扩展，语言回调先于对应 PCM。
 */
@protocol TSAIBridgeTranslationLanguageDelegate <TSAIBridgeDelegate>
/** @brief Receive the language pair selected by the device. @chinese 收到本段设备选定的语言对。
 * @param bridge Original device bridge / 原桥。 @param source Source language / 源语种。
 * @param target Target language / 目标语种。 @param sessionID Original session / 原交互。
 */
- (void)aiBridge:(id<TSAIBridgeInterface>)bridge didReceiveTranslationFrom:(NSString *)source
              to:(NSString *)target sessionID:(NSString *)sessionID;
@end

NS_ASSUME_NONNULL_END
