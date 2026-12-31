#import <Foundation/Foundation.h>
#import "TSAIDeviceCommandRequest.h"

@class TSAIChatIntent;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Maps public WoQi command payloads to neutral requests
 * @chinese 将 WoQi 公开指令载荷转换为中立请求
 */
@interface TSAIWoQiCommandMapper : NSObject

/** @brief Map a general command to a host intent.
 *  @chinese 将沃奇通用回调中的命令标识与槽位转换为宿主意图。
 *  @param payload Original SDK envelope / 厂商原始字典。
 *  @return Recognized intent or nil / 可交付的意图或空。 */
+ (nullable TSAIChatIntent *)hostIntentForGeneralCommand:(nullable id)payload;

/**
 * @brief Create a request for one actual callback receipt
 * @chinese 为一次实际收到的回调创建请求
 * @param type
 * EN: Mapped command type.
 * CN: 映射后的类型。
 * @param parameters
 * EN: Vendor payload, if any.
 * CN: 可空的厂商载荷。
 * @param taskIdentifier
 * EN: Active source task.
 * CN: 活动来源任务。
 * @param deviceIdentifier
 * EN: Current device identity.
 * CN: 当前设备身份。
 * @return
 * EN: Request including visible parsing failures.
 * CN: 含可观察解析失败的请求。
 */
+ (TSAIDeviceCommandRequest *)requestWithType:(TSAIDeviceCommandType)type
                                   parameters:(nullable id)parameters
                               taskIdentifier:(NSString *)taskIdentifier
                             deviceIdentifier:(NSString *)deviceIdentifier;

@end

NS_ASSUME_NONNULL_END
