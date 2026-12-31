//
//  TSBudsAIDeviceBridge.h
//  TopStepBudsKit
//

#import <Foundation/Foundation.h>
#import <TopStepAIKit/TSAIDeviceBridge.h>
#import <TopStepAIKit/TSAIDeviceAuthenticationBridge.h>
#import <TopStepAIKit/TSAIDeviceAISessionBridge.h>
#import <TopStepAIKit/TSAIDeviceAICapabilityProviding.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Verified PCM format produced by the native decoder.
 * @chinese 已核实的原生解码 PCM 格式。
 */
typedef NS_ENUM(NSInteger, TSBudsAIChatPCMFormat) {
    /** @brief No verified format; Opus input is unavailable @chinese 格式未核实，不开放 Opus 输入 */
    TSBudsAIChatPCMFormatUnknown = 0,
    /** @brief Signed 16-bit little-endian mono PCM at 16 kHz @chinese 16 kHz 单声道有符号 16 位小端 PCM */
    TSBudsAIChatPCMFormatSigned16LittleEndianMono16kHz,
};

/**
 * @brief Bridge the current Buds Core connection into an AI Context
 * @chinese 将当前 Buds Core 连接桥接到 AI Context
 *
 * @discussion
 * [EN]: Owns subscriptions and native service authentication, never the Bluetooth delegate.
 *       Chat admission uses the reported channel, initiator and verified PCM format.
 *       App-initiated on-site recording uses device PCM and delivers transcripts through AIKit.
 *       App-initiated interpretation uses the same microphone and delivers original and translated text.
 *       A current device-origin Opus request may prove input for glasses or Provider-managed playback;
 *       glasses use the current system output for Opus chat.
 *       App-origin chat still uses the reported device channel.
 * [CN]: 持有订阅与原生设备服务认证，不选择 AI 厂商、不接管蓝牙 delegate。
 *       按已报告通道、发起方和已验证 PCM 格式判断对话准入。
 *       App 发起的现场录音使用设备 PCM，转写结果由 AIKit 回调到 App。
 *       App 发起的同传复用现场麦克风，原文和译文由 AIKit 回调到 App。
 *       眼镜或 Provider 管理播放时，当前设备 Opus 请求可证明本次输入；眼镜使用系统当前输出播放。
 *       App 发起聊天仍使用设备上报的通道。
 *
 * @note
 * [EN]: Activation requires a ready Core device. A new connection requires a new activation.
 * [CN]: 激活要求 Core 设备已就绪；连接变化后必须重新激活。
 */
@interface TSBudsAIDeviceBridge : NSObject <TSAIDeviceIdentityBridge, TSAIDeviceAuthenticationBridge,
    TSAIDeviceAIServiceReadinessBridge, TSAIAudioRecordDeviceBridge, TSAIInterpreterDeviceBridge,
    TSAIAssistantDeviceBridge, TSAIDeviceAISessionBridge, TSAIDeviceAICapabilityProviding, TSAIDeviceChatPlaybackRouting>

/**
 * @brief Create a bridge with a verified native PCM contract
 * @chinese 使用已验证的原生 PCM 契约创建桥
 *
 * @discussion
 * [EN]: The bridge uses the selected format without detecting or converting PCM. Verify termination and
 *       tail-packet isolation on the target firmware. Local sequence numbers cannot distinguish stale
 *       packets that lack a firmware request identifier.
 * [CN]: 本设置只指定输入格式，不检测或转换 PCM。调用方须核实目标固件的终止行为与尾包隔离，
 *       本地序号无法识别未携带固件请求标识的旧包。
 *
 * @param format
 * EN: Format confirmed by SDK documentation or device testing. The default init uses Signed16LittleEndianMono16kHz.
 * CN: 经 SDK 文档或设备实测确认的格式，普通 init 默认使用 16 kHz 单声道 s16le。
 *
 * @return
 * EN: A bridge with the selected input format fixed for its lifetime.
 * CN: 初始化后输入格式保持不变的设备桥。
 */
- (instancetype)initWithChatPCMFormat:(TSBudsAIChatPCMFormat)format;
@end

NS_ASSUME_NONNULL_END
