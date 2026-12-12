//
//  TSECardModel+Npk.h
//  TopStepNewPlatformKit
//
//  Created by Codex on 2026/8/6.
//

#import <TopStepBleMetaKit/TopStepBleMetaKit.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Conversion between unified card models and NPK QR code models.
 * @chinese 统一卡片模型与 NPK 二维码模型之间的转换。
 */
@interface TSECardModel (Npk)

/**
 * @brief Build the NPK QR code identity used to clear one card.
 * @chinese 构造清除单张卡片所需的 NPK 二维码标识。
 *
 * @param card
 * EN: Card to identify. Fixed cards use only the type. Custom cards use the type and original cardName, with nil treated as an empty name.
 * CN: 目标卡片。固定卡使用类型，自定义卡使用类型和原始 cardName，nil 按空名称处理。
 *
 * @return
 * EN: A payload with the mapped type, empty content, and a zero hash, or nil if the type has no NPK mapping.
 * CN: 包含协议类型、空内容和零哈希的数据。卡片类型没有对应的 NPK 映射时返回 nil。
 */
+ (nullable TSMetaQrCodeSet *)npkQRCodeIdentityForCard:(TSECardModel *)card;

/**
 * @brief Encode one card as an NPK QR code setting.
 * @chinese 将单张卡片编码为 NPK 二维码设置数据。
 *
 * @param card
 * EN: Card containing a supported type and QR code text in cardURL. For custom cards, cardName identifies the entry.
 * CN: 要编码的卡片。cardType 须有协议映射，cardURL 提供二维码原文，自定义卡通过 cardName 区分条目。
 *
 * @return
 * EN: The payload with the original text and its UTF-8 CRC32, or nil if the type is unsupported or the text has no UTF-8 bytes.
 * CN: 包含二维码原文及其 UTF-8 字节 CRC32 的设置数据。类型不支持或内容没有可编码的 UTF-8 字节时返回 nil。
 */
+ (nullable TSMetaQrCodeSet *)npkQRCodeSetWithCard:(TSECardModel *)card;

/**
 * @brief Convert QR code statuses to cards and look up their content.
 * @chinese 将二维码状态转换为卡片模型，并查询对应内容。
 *
 * @param statuses
 * EN: Status entries in the order reported by the device.
 * CN: 设备按原顺序返回的二维码状态条目。
 *
 * @param category
 * EN: Card category to include. Unknown types and entries from other categories are skipped.
 * CN: 要转换的卡片分类。跳过未知类型及其他分类的条目。
 *
 * @param lookup
 * EN: Receives the unified card type, device-reported custom name, and status hash. The name is nil for fixed and unnamed cards. Return the matching content or nil.
 * CN: 按统一卡片类型、设备返回的自定义名称和状态哈希查询内容。固定卡和未具名卡的名称为 nil。查询时返回匹配的内容或 nil。
 *
 * @return
 * EN: Matching cards in device order. Cards without matching content are included with cardURL set to nil.
 * CN: 按设备顺序排列的匹配卡片。未查到匹配内容的卡片仍包含在列表中，其 cardURL 为 nil。
 */
+ (NSArray<TSECardModel *> *)cardModelsWithNpkStatuses:(NSArray<TSMetaQrCodeStatus *> *)statuses
                                              category:(TSMetaECardCategory)category
                                         contentLookup:(NSString * _Nullable (^)(TSECardType type, NSString * _Nullable name, int32_t hashValue))lookup;

/**
 * @brief Convert payment or business card statuses using a cache keyed by card type.
 * @chinese 使用按卡片类型索引的缓存，将钱包或社交名片状态转换为卡片模型。
 *
 * @param statuses
 * EN: Status entries in the order reported by the device.
 * CN: 设备按原顺序返回的二维码状态条目。
 *
 * @param cachedContents
 * EN: QR code content keyed by unified card type. Only entries without a custom name can use this cache.
 * CN: 按统一卡片类型索引的二维码内容。只有未携带自定义名称的条目可以使用此缓存。
 *
 * @param cachedHashValues
 * EN: Cached hashes keyed by unified card type. The cached hash must match the device status hash to reuse content.
 * CN: 按统一卡片类型索引的缓存哈希。缓存哈希与设备状态哈希一致时才可复用内容。
 *
 * @param paymentCards
 * EN: Pass YES for payment cards or NO for business cards.
 * CN: 传 YES 转换钱包卡片，传 NO 转换社交名片。
 *
 * @return
 * EN: Recognized cards in the selected category, in device order. A card with no eligible cached content has a nil cardURL.
 * CN: 所选分类中可识别的卡片，顺序与设备一致。没有可用缓存内容时，卡片的 cardURL 为 nil。
 */
+ (NSArray<TSECardModel *> *)cardModelsWithNpkStatuses:(NSArray<TSMetaQrCodeStatus *> *)statuses
                                        cachedContents:(NSDictionary<NSNumber *, NSString *> *)cachedContents
                                      cachedHashValues:(NSDictionary<NSNumber *, NSNumber *> *)cachedHashValues
                                          paymentCards:(BOOL)paymentCards;

@end

NS_ASSUME_NONNULL_END
