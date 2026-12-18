//
//  TSUgreenInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2026/10/14.
//

#import <Foundation/Foundation.h>
#import "TSKitBaseInterface.h"
#import "TSUgreenDefines.h"
#import "TSUgreenConfigModel.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Receives the result of a UGREEN configuration query.
 * @chinese 接收绿联设备配置的查询结果。
 *
 * @param config
 * EN: The complete device configuration on success, or nil on failure.
 * CN: 成功时返回设备的完整配置，失败时为 nil。
 *
 * @param error
 * EN: The reason the configuration could not be read, or nil on success.
 * CN: 读取配置失败时的错误，成功时为 nil。
 */
typedef void (^TSUgreenConfigResultBlock)(TSUgreenConfigModel *_Nullable config,
                                         NSError *_Nullable error);

/**
 * @brief Provides access to UGREEN device settings.
 * @chinese 提供绿联设备的定制配置功能。
 *
 * @discussion
 * [EN]: Check isSupportConfig before reading or writing settings. Unsupported requests
 *       return error 2004 without contacting the device.
 * [CN]: 读写配置前请检查 isSupportConfig。不支持时返回错误码 2004，不向设备发送请求。
 */
@protocol TSUgreenInterface <TSKitBaseInterface>

#pragma mark - Capabilities 能力

/**
 * @brief Check whether the current device supports UGREEN configuration.
 * @chinese 检查当前设备是否支持绿联配置读写。
 *
 * @return
 * EN: YES if the device supports fetchConfig: and setConfig:completion:, otherwise NO.
 * CN: 设备支持 fetchConfig: 和 setConfig:completion: 时返回 YES，否则返回 NO。
 */
- (BOOL)isSupportConfig;

#pragma mark - Device Configuration 设备配置

/**
 * @brief Read the complete UGREEN configuration, including the shared danmaku color.
 * @chinese 读取绿联设备的完整配置，包含实时弹幕全局颜色索引。
 *
 * @param completion
 * EN: Called once on the main thread with the configuration or an error.
 * CN: 在主线程回调一次，返回完整配置或错误。
 *
 * @note
 * [EN]: If the read fails, stop editing until the current settings can be retrieved.
 * [CN]: 读取失败时应停止本次修改，避免用默认值覆盖设备配置。
 */
- (void)fetchConfig:(TSUgreenConfigResultBlock)completion;

/**
 * @brief Write all UGREEN configuration fields to the device.
 * @chinese 将绿联配置的全部字段写入设备。
 *
 * @param config
 * EN: The latest configuration returned by fetchConfig: with the desired edits applied.
 * CN: 通过 fetchConfig: 读取最新配置后，仅修改目标字段所得的完整配置。
 *
 * @param completion
 * EN: Called once on the main thread with the write result and any error.
 * CN: 在主线程回调一次，返回写入结果和失败时的错误。
 *
 * @discussion
 * [EN]: Serialize the entire read, edit, write and verification sequence per device.
 *       All fields are written. Preserve danMuColorIndex when editing other settings.
 *       Invalid settings return error 3001 before any request is sent.
 * [CN]: 同一设备的读取、修改、整包写入和回读需按顺序完成，再开始下一次保存。
 *       修改其他设置时需保留 danMuColorIndex 的当前值。配置无效时返回错误码 3001，不发送请求。
 */
- (void)setConfig:(TSUgreenConfigModel *)config completion:(TSCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
