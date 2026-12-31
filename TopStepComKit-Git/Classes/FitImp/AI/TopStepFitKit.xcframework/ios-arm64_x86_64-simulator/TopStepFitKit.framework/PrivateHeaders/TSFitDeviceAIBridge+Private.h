#import "TSFitDeviceAIBridge.h"
#import "TSFitAISceneTransport.h"
@class TSFitAIWatchFaceProcessedImages, TSFitPeripheralDial, TSPeripheral;

/** @brief Tests for a native translation scene. @chinese 判断是否为固件翻译场景。
 * @param scene Device scene / 设备场景。 @return Whether the scene handles translation / 是否处理翻译。
 */
static inline BOOL TSFitIsTranslation(TSAIDeviceAIScene scene) {
    return scene == TSAIDeviceAISceneTranslation || scene == TSAIDeviceAISceneTranslationSelf || scene == TSAIDeviceAISceneTranslationPeer;
}

/** @brief Native state scoped to one Fit interaction. @chinese 单次交互的原生命令与音频状态。 */
@interface TSFitBridgeInteraction : NSObject
@property (nonatomic, copy) NSString *sessionID;
/** @brief Claim fixed by the original action. @chinese 首次原生动作绑定的原认领。 */
@property (nonatomic, copy) NSUUID *claimID;
/** @brief Await physical release. @chinese 命令已提交，仍等待本轮原生终态。 */
@property (nonatomic, assign) BOOL awaitingRelease;
@property (nonatomic, strong) TSAIDeviceCoordination *coordination;
@property (nonatomic, assign) BOOL startInFlight;
@property (nonatomic, assign) BOOL started;
@property (nonatomic, assign) BOOL closing;
@property (nonatomic, assign) BOOL closeSent;
@property (nonatomic, assign) BOOL nativeEnded;
@property (nonatomic, assign) BOOL deliveryUncertain;
@property (nonatomic, assign) BOOL inputFinished;
/** @brief The device acknowledged the final answer text. @chinese 设备已确认收到本轮最终答案。 */
@property (nonatomic, assign) BOOL finalAnswerAcknowledged;
/** @brief Next device question to offer after this round releases playback. @chinese 等本轮释放播报后交付的下一次设备提问。 */
@property (nonatomic, copy) dispatch_block_t pendingQuestionStart;
/**
 * @brief FitCloud delivered the final audio for this translation utterance.
 * @chinese FitCloud 已交付本轮翻译的真实语音终包。
 */
@property (nonatomic, assign) BOOL translationVoiceCompleted;
/** @brief FitCloud completed this watch-face Opus input. @chinese FitCloud 已自然结束本轮表盘 Opus 采音。 */
@property (nonatomic, assign) BOOL watchFaceVoiceCompleted;
/** @brief Resolves an invalid-state cancel on final audio or device exit. @chinese 收到本轮真实终包或设备退出时，结清状态无效的取消。 */
@property (nonatomic, copy) dispatch_block_t watchFaceVoiceEndHandler;
/** @brief A settled invalid-state cancel still awaiting evidence of exit. @chinese 取消已返回状态无效，关闭超时后仅隔离原轮，等待明确退出。 */
@property (nonatomic, strong) NSError *expiredWatchFaceCancelError;
/** @brief Original device start to deliver after this round closes. @chinese 待本轮释放后交付的原始设备开启请求。 */
@property (nonatomic, copy) dispatch_block_t pendingWatchFaceStart;
/** @brief Text currently submitted for this round. @chinese 本轮已提交给设备的有效识别文本。 */
@property (nonatomic, copy) NSString *watchFaceTranscript;
/** @brief Alternate prompts received before earlier rounds existed. @chinese 首轮中设备单独提供过的提示词，退役时一并登记。 */
@property (nonatomic, strong) NSMutableSet<NSString *> *watchFaceAlternatePrompts;
/** @brief The watch acknowledged the transcript. @chinese 设备已确认收到本轮文字。 */
@property (nonatomic, assign) BOOL watchFaceTranscriptAcknowledged;
/** @brief Latest attributable request pending the text receipt. @chinese 等待文字回执期间收到的最新可归属索图。 */
@property (nonatomic, copy) dispatch_block_t pendingWatchFaceImageRequest;
@property (nonatomic, assign) NSUInteger inputBytes;
@property (nonatomic, assign) NSUInteger writesInFlight;
@property (nonatomic, assign) BOOL pcmOpen;
/** @brief Estimated time the device will finish playing submitted PCM. @chinese 预计设备播完已提交 PCM 的单调时钟时间。 */
@property (nonatomic, assign) NSTimeInterval pcmPlaybackEndUptime;
/** @brief Completion of the current playback drain. @chinese 本次正在等待设备播完的回执。 */
@property (nonatomic, copy) TSDeviceAICompletionBlock pcmDrainCompletion;
/** @brief Interrupt the outstanding playback drain. @chinese 中断仍在等待的播放收尾。 */
- (void)interruptPCMDrain;
/** @brief Time budget for the confirmed audio remaining on the device. @chinese 为已提交、尚未播完的音频计算收尾超时。
 * @param uptime Current monotonic time / 当前单调时钟。 @return Timeout in seconds / 等待秒数。
 */
- (NSTimeInterval)pcmDrainTimeoutAtUptime:(NSTimeInterval)uptime;
@property (nonatomic, assign) BOOL questionSubmitted;
@property (nonatomic, assign) BOOL questionAcknowledged;
@property (nonatomic, assign) BOOL questionConfirmed;
@property (nonatomic, copy) TSDeviceAICompletionBlock questionCompletion;
@property (nonatomic, copy) TSDeviceAICompletionBlock closeCompletion;
@property (nonatomic, assign) TSDeviceAIRejectionReason rejectionReason;
@property (nonatomic, assign) NSUInteger revision;
@property (nonatomic, assign) CGSize previewSize;
@property (nonatomic, strong) TSFitAIWatchFaceProcessedImages *images;
@property (nonatomic, strong) TSFitPeripheralDial *dial;
/** @brief Original device at confirmation. @chinese 确认预览时的原设备。 */
@property (nonatomic, strong) TSPeripheral *dialPeripheral;
/** @brief Original transfer generation. @chinese 确认预览时的传输连接代次。 */
@property (nonatomic, assign) NSUInteger dialGeneration;
/** @brief Cancel only the outstanding template or style download.
 * @chinese 只撤销本轮仍在准备的模板或样式，造包开始后由完成回调清理。
 */
@property (nonatomic, copy) dispatch_block_t cancelWatchFacePreparation;
@property (nonatomic, assign) BOOL installing;
@property (nonatomic, assign) BOOL previewAcknowledged;
@property (nonatomic, strong) NSNumber *earlyConfirmation;
@property (nonatomic, assign) BOOL receivingConfirmation;
@property (nonatomic, assign) BOOL installationCanCancel;
@property (nonatomic, strong) NSError *terminalError;
@property (nonatomic, strong) NSMutableData *translationPendingPCM;
@property (nonatomic, copy) NSString *languageSource;
@property (nonatomic, copy) NSString *languageTarget;
@end

@interface TSFitDeviceAIBridge ()
@property (nonatomic, assign) NSUInteger generation;
@property (nonatomic, copy) NSString *identifier;
/** @brief Interaction visible to a synchronous route query. @chinese 同步查询输出路由时可见的本次交互。 */
@property (atomic, strong) TSFitBridgeInteraction *interaction;
/** @brief Question with no outstanding FitCloud voice session, retained through local close.
 * @chinese 已收到 Opus 终包或仅需握手的问答，保留至本轮本地收尾完成。
 */
@property (nonatomic, strong) TSFitBridgeInteraction *questionWithReleasedNativeInput;
/** @brief Failed or exited watch-face round awaiting local release. @chinese 已回写识别失败或设备已退出、正在等本地释放的表盘轮次。 */
@property (nonatomic, strong) TSFitBridgeInteraction *endingWatchFace;
@property (nonatomic, assign) BOOL physicallyFenced;
/** @brief Provider owns playback for this claim. @chinese 本次认领由服务方管理播报。 */
@property (atomic, assign) BOOL providerManagedPlayback;
@property (nonatomic, assign) NSUInteger pendingNativeAudioBytes;
@property (nonatomic, assign) BOOL nativeAudioOverflowed;
- (void)onTransportQueue:(dispatch_block_t)block;
- (void)enqueueDeviceEvent:(dispatch_block_t)block;
- (void)retireNativeInteraction:(TSFitBridgeInteraction *)interaction;
- (void)endNativeInteraction:(TSFitBridgeInteraction *)interaction reason:(TSDeviceAIEndReason)reason error:(NSError *)error;
- (void)closeIfPossible:(TSFitBridgeInteraction *)interaction;
@end

@interface TSFitDeviceAIBridge (Events) <TSFitAIEventListener>
/** @brief Match the current A2DP output against the connected device.
 * @chinese 匹配当前 A2DP 输出与已连接手表。
 * @return YES for an exact hardware address match. / 地址完全匹配时返回 YES。
 */
- (BOOL)hasCurrentA2DPOutput;
@end
@interface TSFitDeviceAIBridge (Media)
- (void)writeMediaAction:(TSDeviceAIBridgeAction)action arguments:(NSDictionary *)arguments
             interaction:(TSFitBridgeInteraction *)interaction completion:(TSDeviceAICompletionBlock)completion;
- (void)settleQuestionForInteraction:(TSFitBridgeInteraction *)interaction;
@end
@interface TSFitDeviceAIBridge (WatchFace)
/** @brief Create the dial for one confirmed preview.
 * @chinese 为一次已确认的预览创建独立表盘实例。
 * @return Dial used to build and install the watch face. / 用于造包及安装的表盘实例。
 */
- (TSFitPeripheralDial *)watchFaceDial;
- (void)submitImageData:(NSData *)data revision:(NSUInteger)revision interaction:(TSFitBridgeInteraction *)interaction
             completion:(TSDeviceAICompletionBlock)completion;
- (void)confirmWatchFace:(BOOL)confirmed interaction:(TSFitBridgeInteraction *)interaction;
@end
