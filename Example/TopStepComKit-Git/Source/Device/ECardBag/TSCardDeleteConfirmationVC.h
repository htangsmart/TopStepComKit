#import "TSBaseVC.h"

@class TSECardModel;
NS_ASSUME_NONNULL_BEGIN

/** @brief Review the selected device cards before deletion. @chinese 删除前核对已选卡片的底部面板。 */
@interface TSCardDeleteConfirmationVC : TSBaseVC

/** @brief Present the exact selection awaiting confirmation. @chinese 展示待确认的全部卡片。
 * @param cards Selected cards in device order. / 按设备顺序排列的已选卡片。
 * @param confirm Invoked once only after explicit confirmation. / 用户明确确认后调用一次。
 * @return Confirmation sheet. / 删除确认面板。 */
- (instancetype)initWithCards:(NSArray<TSECardModel *> *)cards confirm:(dispatch_block_t)confirm;
@end

NS_ASSUME_NONNULL_END
