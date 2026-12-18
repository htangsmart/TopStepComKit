//
//  TSECardBagInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/5/20.
//

#import "TSKitBaseInterface.h"
#import "TSECardModel.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Indicates that this header declares the optional Titan QR code methods.
 * @chinese 表示此头文件声明了可选的 Titan 二维码方法。
 */
#define TS_ECARD_HAS_TITAN_QR_API 1

/**
 * @brief Indicates that this header declares the optional batch deletion method.
 * @chinese 表示此头文件声明了可选的批量删除方法。
 */
#define TS_ECARD_HAS_BATCH_DELETE_API 1

/**
 * @brief Indicates that this header declares the optional card deletion capability query.
 * @chinese 表示此头文件声明了可选的卡片删除能力查询方法。
 */
#define TS_ECARD_HAS_DELETION_CAPABILITY_API 1

/**
 * @brief Outcome of deleting cards in input order.
 * @chinese 按输入顺序删除卡片的结果。
 */
typedef NS_ENUM(NSInteger, TSECardDeletionOutcome) {
    /**
     * @brief All input entries were confirmed deleted.
     * @chinese 所有输入条目均已确认删除。
     */
    TSECardDeletionCompleted,
    /**
     * @brief Processing stopped before sending the current entry or after the device rejected it.
     * @chinese 在发送当前条目前停止，或因设备明确拒绝该条目而停止。
     */
    TSECardDeletionFailed,
    /**
     * @brief Deletion of the current entry could not be confirmed. Refresh the list before retrying.
     * @chinese 当前条目的删除结果无法确认，重试前请刷新列表。
     */
    TSECardDeletionUnconfirmed
};

/**
 * @brief Reports the final result of a batch deletion.
 * @chinese 返回批量删除的最终结果。
 *
 * @param confirmedCount
 * EN: Number of consecutive input entries confirmed deleted, counting from the first entry.
 * CN: 从输入列表首项起，连续确认已删除的条目数。
 *
 * @param outcome
 * EN: Whether the batch completed, stopped on failure, or stopped with an unconfirmed deletion.
 * CN: 批次全部完成、因失败停止，或因删除结果无法确认而停止。
 *
 * @param error
 * EN: The reason the batch stopped, or nil if all entries were confirmed deleted.
 * CN: 批次停止的原因。所有条目均确认删除时为 nil。
 */
typedef void (^TSECardDeletionCompletion)(NSUInteger confirmedCount, TSECardDeletionOutcome outcome, NSError * _Nullable error);

/**
 * @brief Card bag interface protocol
 * @chinese 电子卡包接口协议
 */
@protocol TSECardBagInterface <TSKitBaseInterface>

/**
 * @brief Check whether payment cards are supported.
 * @chinese 查询是否支持钱包卡片。
 *
 * @return
 * EN: YES if the current provider and connected device support payment cards, otherwise NO.
 * CN: 当前 Provider 和已连接设备均支持钱包卡片时返回 YES，否则返回 NO。
 */
- (BOOL)isSupportPaymentCard;

/**
 * @brief Check whether business cards are supported.
 * @chinese 查询是否支持社交名片。
 *
 * @return
 * EN: YES if the current provider and connected device support business cards, otherwise NO.
 * CN: 当前 Provider 和已连接设备均支持社交名片时返回 YES，否则返回 NO。
 */
- (BOOL)isSupportBusinessCard;


/**
 * @brief Get the maximum length of QR code content in UTF-8 bytes.
 * @chinese 获取二维码内容允许的最大 UTF-8 字节数。
 *
 * @return
 * EN: Maximum byte count for cardURL. A value of 0 indicates that the feature or limit is unavailable.
 * CN: cardURL 允许的最大字节数。返回 0 表示功能不支持或上限不可用。
 */
- (NSInteger)supportMaxCardURLByteCount;

/**
 * @brief Read the list of payment cards.
 * @chinese 读取钱包卡片列表。
 *
 * @param completion
 * EN: Receives the payment card list on success, which may be empty. A card’s cardURL may be nil. Receives nil and an error on failure.
 * CN: 成功时返回钱包卡片列表，列表可为空，卡片的 cardURL 可为 nil。失败时返回 nil 和错误信息。
 */
- (void)getAllPaymentCardsCompletion:(void (^)(NSArray<TSECardModel *> * _Nullable paymentCards, NSError * _Nullable error))completion;

/**
 * @brief Set one payment card.
 * @chinese 设置单张钱包卡片。
 *
 * @param paymentCard
 * EN: Payment card with nonempty QR code content within the limit returned by supportMaxCardURLByteCount.
 * CN: 要设置的钱包卡片。二维码内容须非空，UTF-8 字节数须在 supportMaxCardURLByteCount 返回的上限内。
 *
 * @param completion
 * EN: Receives YES on success, or NO and an error on failure.
 * CN: 成功时返回 YES，失败时返回 NO 和错误信息。
 */
- (void)setPaymentCard:(TSECardModel *)paymentCard
            completion:(void (^)(BOOL isSuccess, NSError * _Nullable error))completion;

/**
 * @brief Read the list of business cards.
 * @chinese 读取社交名片列表。
 *
 * @param completion
 * EN: Receives the business card list on success, which may be empty. A card’s cardURL may be nil. Receives nil and an error on failure.
 * CN: 成功时返回社交名片列表，列表可为空，卡片的 cardURL 可为 nil。失败时返回 nil 和错误信息。
 */
- (void)getAllBusinessCardsCompletion:(void (^)(NSArray<TSECardModel *> * _Nullable businessCards, NSError * _Nullable error))completion;

/**
 * @brief Set one business card.
 * @chinese 设置单张社交名片。
 *
 * @param businessCard
 * EN: Business card with nonempty QR code content within the limit returned by supportMaxCardURLByteCount.
 * CN: 要设置的社交名片。二维码内容须非空，UTF-8 字节数须在 supportMaxCardURLByteCount 返回的上限内。
 *
 * @param completion
 * EN: Receives YES on success, or NO and an error on failure.
 * CN: 成功时返回 YES，失败时返回 NO 和错误信息。
 */
- (void)setBusinessCard:(TSECardModel *)businessCard
             completion:(void (^)(BOOL isSuccess, NSError * _Nullable error))completion;

@optional

/**
 * @brief Check whether the connected device supports deleting cards.
 * @chinese 查询当前连接的设备是否支持删除卡片。
 *
 * @discussion
 * [EN]: Query this capability when presenting deletion actions and after changing devices.
 *       Treat a missing query or deletion method as unsupported.
 * [CN]: 展示删除操作或切换设备时查询此能力。缺少能力查询方法或删除方法时，按不支持处理。
 *
 * @return
 * EN: YES if cards in at least one supported category can be deleted using deleteCards:completion:, otherwise NO.
 * CN: 至少一个已支持的卡片分类可以通过 deleteCards:completion: 删除时返回 YES，否则返回 NO。
 */
- (BOOL)isSupportCardDeletion;

/**
 * @brief Delete selected cards in order on the original connection.
 * @chinese 在原连接上按输入顺序删除所选卡片。
 *
 * @discussion
 * [EN]: Check isSupportCardDeletion before calling. Unsupported deletion can report eTSErrorNotSupport with zero confirmed entries. Processing stops at the first failure or unconfirmed deletion.
 * [CN]: 调用前请查询 isSupportCardDeletion。若不支持删除，回调可返回 eTSErrorNotSupport，已确认数为零。遇到首个失败或无法确认的条目时停止。
 *
 * @param cards
 * EN: Nonempty list of cards from supported categories. A fixed card is identified by type. A custom card also requires its original name, which may be empty. Duplicate identities are cleared once.
 * CN: 要删除的非空卡片列表，可跨已支持的分类。固定卡按类型定位，自定义卡还按原名称定位，原名称可为空。同一张卡片重复出现时只清除一次。
 *
 * @param completion
 * EN: Called once with the confirmed count, outcome, and error. If processing stops at a card, confirmedCount is its zero-based index and later entries are not sent. Invalid input can fail before any deletion.
 * CN: 回调一次，返回已确认条目数、批次结果和错误。若处理在某张卡片处停止，confirmedCount 即为该卡片从零计的下标，后续条目尚未发送。输入非法时可能在删除前返回失败。
 */
- (void)deleteCards:(NSArray<TSECardModel *> *)cards completion:(TSECardDeletionCompletion)completion;

/**
 * @brief Check whether the connected device supports Titan QR codes.
 * @chinese 查询已连接设备是否支持 Titan 二维码。
 *
 * @return
 * EN: YES if Titan QR code operations are available, otherwise NO. Check that the provider implements this optional method before calling it.
 * CN: 可读写 Titan 二维码时返回 YES，否则返回 NO。调用前请检查当前 Provider 是否实现此可选方法。
 */
- (BOOL)isSupportTitanQRCode;

/**
 * @brief Read Titan QR cards in the order reported by the device.
 * @chinese 按设备返回的顺序读取 Titan 二维码卡片。
 *
 * @param completion
 * EN: Receives the Titan QR card list on success, which may be empty. A card’s cardURL may be nil. Receives nil and an error on failure.
 * CN: 成功时返回Titan 二维码卡片列表，列表可为空，卡片的 cardURL 可为 nil。失败时返回 nil 和错误信息。
 */
- (void)getAllTitanQRCodesCompletion:(void (^)(NSArray<TSECardModel *> * _Nullable cards,
                                               NSError * _Nullable error))completion;

/**
 * @brief Set one Titan QR card and verify its identity and content by reading it back.
 * @chinese 设置单张 Titan 二维码卡片，并回读核对卡片身份和内容。
 *
 * @param card
 * EN: Card with an explicit Titan type and nonempty QR code content. A custom card can also carry a name.
 * CN: 要设置的卡片，须指定 Titan 类型并提供非空二维码内容。自定义卡可附带名称。
 *
 * @param completion
 * EN: Receives YES once the write is verified. Receives NO and an error if the write fails or its result cannot be verified.
 * CN: 回读确认后返回 YES。写入失败或结果无法确认时返回 NO 和错误信息。
 */
- (void)setTitanQRCode:(TSECardModel *)card completion:(TSCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
