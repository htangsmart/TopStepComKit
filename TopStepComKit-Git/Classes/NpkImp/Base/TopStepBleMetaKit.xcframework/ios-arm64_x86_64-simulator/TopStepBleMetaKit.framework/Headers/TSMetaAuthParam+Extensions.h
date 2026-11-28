//
//  TSMetaAuthParam+Extensions.h
//  TopStepBleMetaKit
//
//  Created by 磐石 on 2025/7/28.
//

#import "PbConnectParam.pbobjc.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Extensions for TSBleConnectParam class
 * @chinese TSBleConnectParam 类的扩展
 *
 * @discussion
 * [EN]: This category provides additional methods and functionality for TSBleConnectParam
 * [CN]: 此分类为 TSBleConnectParam 提供额外的方法和功能
 */
@interface TSMetaAuthParam (Extensions)


+ (BOOL)validateParam:(TSMetaAuthParam *)param;

/**
 * @brief Validate the user identifier before connecting or sending an authentication request.
 * @chinese 连接或发送鉴权请求前，按协议的 UTF-8 字节上限校验用户标识。
 *
 * @param userId
 * EN: User identifier. Its UTF-8 encoding must be 1–32 bytes, inclusive.
 * CN: 用户标识。UTF-8 编码长度必须为 1 至 32 字节（含边界）。
 *
 * @return
 * EN: nil for a valid identifier, otherwise eTSBleErrorInvalidParam (9003).
 * CN: 合法时返回 nil，校验失败时返回 eTSBleErrorInvalidParam（9003）。
 */
+ (nullable NSError *)validationErrorForUserId:(nullable NSString *)userId;

/**
 * @brief Get detailed debug description for debugging
 * @chinese 获取详细的调试描述信息
 *
 * @return 
 * EN: Detailed debug description string
 * CN: 详细的调试描述字符串
 */
- (NSString *)debugDescription;


@end

NS_ASSUME_NONNULL_END 
