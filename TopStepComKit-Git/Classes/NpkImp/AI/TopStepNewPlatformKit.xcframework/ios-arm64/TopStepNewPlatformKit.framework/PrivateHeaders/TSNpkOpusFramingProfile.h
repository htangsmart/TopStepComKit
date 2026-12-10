//
//  TSNpkOpusFramingProfile.h
//  TopStepNewPlatformKit
//

#import <Foundation/Foundation.h>

#import "TSNpkOpusDecoder.h"

@class TSNpkBleConnectionInformation;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Opus packet boundaries for a ProtoTb connection
 * @chinese ProtoTb 连接的 Opus 包边界
 *
 * @discussion
 * [EN]: Each ProtoTb 0x06/0x12 message carries one complete Opus packet in its data field.
 * [CN]: ProtoTb 的每条 0x06/0x12 消息在 data 字段中携带一个完整 Opus 包。
 */
@interface TSNpkOpusFramingProfile : NSObject

/**
 * @brief Resolve a framing mode for an authenticated connection
 * @chinese 为已认证连接解析分帧模式
 * @param connectionInformation
 * EN: Authenticated NPK connection snapshot.
 * CN: 已认证的 NPK 连接快照。
 * @return
 * EN: CompletePacket for a connection, or Unknown if the snapshot is nil.
 * CN: 有连接快照时返回 CompletePacket，快照为空时返回 Unknown。
 */
+ (TSNpkOpusFramingMode)framingModeForConnectionInformation:(nullable TSNpkBleConnectionInformation *)connectionInformation;

/**
 * @brief Whether an authenticated connection has a verified framing profile
 * @chinese 已认证连接是否存在已核验分帧配置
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
