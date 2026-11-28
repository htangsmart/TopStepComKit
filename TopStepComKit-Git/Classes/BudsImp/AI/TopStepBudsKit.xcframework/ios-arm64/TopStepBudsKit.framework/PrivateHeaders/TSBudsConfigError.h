//
//  TSBudsConfigError.h
//  TopStepBudsKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Map an AIBuds or ABMate command result to a setting error
 * @chinese 将 AIBuds 或 ABMate 命令结果映射为设置错误
 *
 * @param underlyingError
 * EN: Original vendor error, preserved under NSUnderlyingErrorKey when supplied.
 * CN: 原始厂商错误，非 nil 时保留在 NSUnderlyingErrorKey 中。
 *
 * @param success
 * EN: Whether the SDK command completed successfully.
 * CN: SDK 命令是否成功完成。
 *
 * @return
 * EN: Error in the shared setting domain, or nil only when success is YES and underlyingError is nil.
 * CN: 共享设置错误域中的错误；仅 success 为 YES 且 underlyingError 为 nil 时返回 nil。
 */
FOUNDATION_EXTERN NSError * _Nullable TSBudsMappedSettingError(NSError * _Nullable underlyingError, BOOL success);

NS_ASSUME_NONNULL_END
