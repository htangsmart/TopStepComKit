//
//  TSNpkOpusFramingProfile.h
//  TopStepNewPlatformKit
//

#import <Foundation/Foundation.h>

#import "TSNpkOpusDecoder.h"

@class TSNpkBleConnectionInformation;
@class TSMetaOpusHead;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Opus packet boundaries for a ProtoTb connection
 * @chinese ProtoTb 连接的 Opus 包边界
 *
 * @discussion
 * [EN]: An advertised bitrate allows probing for multiple packets in a 0x06/0x12 payload.
 * [CN]: 头部声明了码率时，可检测一条 0x06/0x12 消息中是否包含多个 Opus 包。
 */
@interface TSNpkOpusFramingProfile : NSObject

/**
 * @brief Resolve a framing mode for an authenticated connection
 * @chinese 为已认证连接解析分帧模式
 * @param connectionInformation
 * EN: Authenticated NPK connection snapshot.
 * CN: 已认证的 NPK 连接快照。
 * @param header
 * EN: Opus header for this capture.
 * CN: 本次采集的 Opus 头。
 * @return
 * EN: Automatic with a positive bitrate, CompletePacket without one, or Unknown without a connection.
 * CN: 码率为正时返回 Automatic，缺失时返回 CompletePacket，无连接时返回 Unknown。
 */
+ (TSNpkOpusFramingMode)framingModeForConnectionInformation:(nullable TSNpkBleConnectionInformation *)connectionInformation
                                                opusHeader:(TSMetaOpusHead *)header;

/**
 * @brief Whether framing can be resolved once the Opus header arrives
 * @chinese 当前连接是否可在音频头到达后选择分帧方式
 * @param connectionInformation
 * EN: Authenticated NPK connection snapshot.
 * CN: 已认证的 NPK 连接快照。
 * @return
 * EN: YES when a connection snapshot is available.
 * CN: 有连接快照时返回 YES。
 */
+ (BOOL)hasKnownProfileForConnectionInformation:(nullable TSNpkBleConnectionInformation *)connectionInformation;

/** @brief This utility has no public instances. @chinese 此工具不创建公开实例。 */
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
