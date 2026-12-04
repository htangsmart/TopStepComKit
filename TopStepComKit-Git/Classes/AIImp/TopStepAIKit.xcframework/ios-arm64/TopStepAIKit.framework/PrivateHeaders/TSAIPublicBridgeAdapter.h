#import "TSAIDeviceAISessionBridge.h"
#import "TSAIDeviceAuthenticationBridge.h"
#import "TSAIDeviceAICapabilityProviding.h"
#import "TSAIDeviceCommandBridge.h"
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeIntegration.h>

NS_ASSUME_NONNULL_BEGIN
/** @brief Adapts one explicitly supplied device bridge to official providers.
 * @chinese 将宿主传入的原设备桥接入官方 Provider 和业务协调器。
 */
@interface TSAIPublicBridgeAdapter : NSObject <TSAIDeviceAISessionBridge, TSAIDeviceAICapabilityProviding,
    TSAIDeviceIdentityBridge, TSAIDeviceAuthenticationBridge, TSAIDeviceAIServiceReadinessBridge,
    TSAIDeviceQuestionAnswerBridge, TSAIAssistantDeviceBridge, TSAIDeviceVoiceTranslationBridge,
    TSAISpeechDeviceBridge, TSAITranslateDeviceBridge, TSAIDeviceCommandBridge,
    TSAIAudioRecordDeviceBridge, TSAIDevicePCMOutputBridge, TSAIDeviceChatPlaybackRouting,
    TSAIDeviceEarbudsBridge, TSAIBridgeTranslationLanguageDelegate, TSDeviceAIBridgeConnectionObserver>
/** @brief Original bridge. @chinese 当前激活的原设备桥。 */
@property (nonatomic, strong, readonly) id<TSAIBridgeInterface> deviceBridge;
/** @brief Build the adapter for one activation. @chinese 为一次激活创建适配器。
 * @param bridge Host-supplied bridge / 宿主原桥。 @return Adapter / 适配器。
 */
- (instancetype)initWithBridge:(id<TSAIBridgeInterface>)bridge;
/** @brief Enable device readiness after the owning Context is published. @chinese 在所属 Context 发布后才允许报告设备就绪。 @param published Current ownership / 是否为当前已发布 Context。 */
- (void)setContextPublished:(BOOL)published;
/** @brief Reevaluate hardware readiness after service authorization changes. @chinese 服务鉴权变化后复核设备握手时机。 */
- (void)updateServiceReadiness;
/** @brief Deliver an accepted official translation request to its device audio pipeline.
 * @chinese 将已由官方业务受理的翻译请求交给原设备音频处理流程。
 * @param request Active Context request / 当前 Context 受理的原请求。
 */
- (void)didActivateContextRequest:(TSAIStartRequest *)request;
/** @brief Forward original Chat turn. @chinese 写回原轮次的对话文字。
 * @param text Cumulative text / 累计文字。 @param type Stream type / 文字类型。
 * @param request Owning request / 设备请求。 @param final Final snapshot / 终稿。 @param roundIndex Original turn / 轮号。
 */
- (void)sendChatText:(NSString *)text type:(TSAIChatContentType)type request:(TSAIStartRequest *)request
               final:(BOOL)final roundIndex:(NSInteger)roundIndex;
@end
NS_ASSUME_NONNULL_END
