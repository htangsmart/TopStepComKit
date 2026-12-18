//
//  TSMetaECardBag.h
//  TopStepBleMetaKit
//
//  Created by Codex on 2026/8/6.
//

#import "TSBusinessBase.h"
#import "PbSettingParam.pbobjc.h"

@class TSBleWriteContext;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Maximum QR code content length in UTF-8 bytes (511).
 * @chinese 二维码内容的 UTF-8 字节数上限（511）。
 */
FOUNDATION_EXPORT NSUInteger const TSMetaQRCodeContentMaxByteCount;

/**
 * @brief Maximum custom QR code name length in UTF-8 bytes (31).
 * @chinese 自定义二维码名称的 UTF-8 字节数上限（31）。
 */
FOUNDATION_EXPORT NSUInteger const TSMetaQRCodeNameMaxByteCount;

/**
 * @brief Electronic card category used when requesting a QR code list.
 * @chinese 获取二维码列表时使用的电子卡片分类。
 */
typedef NS_ENUM(NSInteger, TSMetaECardCategory) {
    /**
     * @brief Payment cards.
     * @chinese 钱包卡片。
     */
    TSMetaECardCategoryPayment = 0,
    /**
     * @brief Business cards.
     * @chinese 社交名片。
     */
    TSMetaECardCategoryBusiness = 1,
    /**
     * @brief Titan QR codes.
     * @chinese Titan 二维码。
     */
    TSMetaECardCategoryTitan = 2,
};

/**
 * @brief Electronic QR code card bag commands.
 * @chinese 电子二维码卡包指令封装。
 */
@interface TSMetaECardBag : TSBusinessBase

/**
 * @brief Read QR code statuses for one category on the current connection.
 * @chinese 在当前连接上读取指定分类的二维码状态列表。
 *
 * @param category
 * EN: Payment cards, business cards, or Titan QR codes.
 * CN: 钱包卡片、社交名片或 Titan 二维码。
 *
 * @param completion
 * EN: Optional callback. Receives the decoded status list on success, including an empty list if there are no entries. Receives nil and an error on failure.
 * CN: 可选回调。成功时返回解析后的状态列表，无条目时列表为空。失败时返回 nil 和错误信息。
 */
+ (void)getQRCodeStatusListForCategory:(TSMetaECardCategory)category
                            completion:(void (^ _Nullable)(TSMetaQrCodeStatusList * _Nullable statusList,
                                                            NSError * _Nullable error))completion;

/**
 * @brief Set one QR code on the current connection.
 * @chinese 在当前连接上设置单张二维码卡片。
 *
 * @param qrCode
 * EN: Payload with nonempty content of at most 511 UTF-8 bytes. Custom names may be empty and can use up to 31 UTF-8 bytes. Fixed cards ignore the name.
 * CN: 二维码设置数据。内容须非空，最多 511 个 UTF-8 字节。自定义名称可为空，最多 31 个 UTF-8 字节。固定卡忽略名称。
 *
 * @param completion
 * EN: Optional callback. Receives YES on device acknowledgment, or NO and an error if the request fails.
 * CN: 可选回调。设备应答成功时返回 YES，请求失败时返回 NO 和错误信息。
 */
+ (void)setQRCode:(TSMetaQrCodeSet *)qrCode
        completion:(TSMetaCompletionBlock _Nullable)completion;

/**
 * @brief Read QR code statuses for one category using a connection context.
 * @chinese 使用连接上下文读取指定分类的二维码状态列表。
 *
 * @param category
 * EN: Payment cards, business cards, or Titan QR codes.
 * CN: 钱包卡片、社交名片或 Titan 二维码。
 *
 * @param context
 * EN: Context that binds the request to the original connection. Pass nil to use the current connection.
 * CN: 用于将请求绑定到原连接的上下文。传 nil 时使用当前连接。
 *
 * @param completion
 * EN: Optional callback. Receives the decoded status list on success, including an empty list if there are no entries. Receives nil and an error on failure.
 * CN: 可选回调。成功时返回解析后的状态列表，无条目时列表为空。失败时返回 nil 和错误信息。
 */
+ (void)getQRCodeStatusListForCategory:(TSMetaECardCategory)category context:(nullable TSBleWriteContext *)context
                            completion:(void (^ _Nullable)(TSMetaQrCodeStatusList * _Nullable, NSError * _Nullable))completion;

/**
 * @brief Set one QR code using a connection context.
 * @chinese 使用连接上下文设置单张二维码卡片。
 *
 * @param qrCode
 * EN: Payload with nonempty content of at most 511 UTF-8 bytes. Custom names may be empty and can use up to 31 UTF-8 bytes. Fixed cards ignore the name.
 * CN: 二维码设置数据。内容须非空，最多 511 个 UTF-8 字节。自定义名称可为空，最多 31 个 UTF-8 字节。固定卡忽略名称。
 *
 * @param context
 * EN: Context that binds the request to the original connection. Pass nil to use the current connection.
 * CN: 用于将请求绑定到原连接的上下文。传 nil 时使用当前连接。
 *
 * @param completion
 * EN: Optional callback. Receives YES on device acknowledgment, or NO and an error if the request fails.
 * CN: 可选回调。设备应答成功时返回 YES，请求失败时返回 NO 和错误信息。
 */
+ (void)setQRCode:(TSMetaQrCodeSet *)qrCode context:(nullable TSBleWriteContext *)context
       completion:(nullable TSMetaCompletionBlock)completion;

/**
 * @brief Send a request to clear one QR code on the original connection.
 * @chinese 在原连接上发送单张二维码卡片的清除请求。
 *
 * @param qrCode
 * EN: Payload with empty content and a zero hash. Identify a fixed card by type and a custom card by type and original name.
 * CN: 清除数据，内容须为空且哈希须为零。固定卡按类型定位，自定义卡按类型和原始名称定位。
 *
 * @param context
 * EN: Context that binds the clear request to the original connection.
 * CN: 用于将清除请求绑定到原连接的上下文。
 *
 * @param completion
 * EN: Optional callback. Receives YES when the device acknowledges the request, or NO and an error on failure. Read the category again to verify deletion.
 * CN: 可选回调。设备应答成功时返回 YES，失败时返回 NO 和错误信息。需再次读取对应分类以确认删除结果。
 */
+ (void)clearQRCode:(TSMetaQrCodeSet *)qrCode context:(TSBleWriteContext *)context
         completion:(nullable TSMetaCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
