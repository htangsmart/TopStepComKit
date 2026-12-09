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
 * @brief Maximum UTF-8 byte count accepted by QR code content.
 * @chinese 二维码内容允许的最大 UTF-8 字节数。
 */
FOUNDATION_EXPORT NSUInteger const TSMetaQRCodeContentMaxByteCount;

/** @brief Maximum custom name size in UTF-8 bytes. @chinese 自定义名称最大 UTF-8 字节数。 */
FOUNDATION_EXPORT NSUInteger const TSMetaQRCodeNameMaxByteCount;

/**
 * @brief Electronic card category used when requesting a QR code list.
 * @chinese 获取二维码列表时使用的电子卡片分类。
 */
typedef NS_ENUM(NSInteger, TSMetaECardCategory) {
    /** Payment cards. / 钱包卡片。 */
    TSMetaECardCategoryPayment = 0,
    /** Business cards. / 社交名片。 */
    TSMetaECardCategoryBusiness = 1,
    /** Titan QR codes. / Titan 二维码。 */
    TSMetaECardCategoryTitan = 2,
};

/**
 * @brief Electronic QR code card bag commands.
 * @chinese 电子二维码卡包指令封装。
 */
@interface TSMetaECardBag : TSBusinessBase

/**
 * @brief Gets QR code status entries for a card category.
 * @chinese 获取指定卡片分类的二维码状态列表。
 *
 * @param category Card category. / 卡片分类。
 * @param completion Completion containing the status list or an error. / 返回状态列表或错误的完成回调。
 */
+ (void)getQRCodeStatusListForCategory:(TSMetaECardCategory)category
                            completion:(void (^ _Nullable)(TSMetaQrCodeStatusList * _Nullable statusList,
                                                            NSError * _Nullable error))completion;

/**
 * @brief Sets one QR code card.
 * @chinese 设置单张二维码卡片。
 *
 * @param qrCode QR code setting data. Content must not exceed TSMetaQRCodeContentMaxByteCount. /
 *               二维码设置数据，内容不得超过 TSMetaQRCodeContentMaxByteCount。
 * @param completion Completion containing the operation result or an error. / 返回操作结果或错误的完成回调。
 */
+ (void)setQRCode:(TSMetaQrCodeSet *)qrCode
        completion:(TSMetaCompletionBlock _Nullable)completion;

/** @brief Query statuses on the original connection. @chinese 在指定连接上查询卡片状态。
 * @param category Card category. / 卡片分类。
 * @param context Original connection. / 原连接上下文。
 * @param completion Status list or error. / 状态列表或错误。 */
+ (void)getQRCodeStatusListForCategory:(TSMetaECardCategory)category context:(nullable TSBleWriteContext *)context
                            completion:(void (^ _Nullable)(TSMetaQrCodeStatusList * _Nullable, NSError * _Nullable))completion;

/** @brief Set one card on the original connection. @chinese 在指定连接上设置一张卡片。
 * @param qrCode Card payload. / 卡片数据。
 * @param context Original connection. / 原连接上下文。
 * @param completion Device acknowledgment. / 设备应答。 */
+ (void)setQRCode:(TSMetaQrCodeSet *)qrCode context:(nullable TSBleWriteContext *)context
       completion:(nullable TSMetaCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
