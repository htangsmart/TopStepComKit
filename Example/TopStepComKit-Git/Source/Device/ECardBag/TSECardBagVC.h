#import "TSCardPageVC.h"

/**
 * @brief Browse and manage the electronic cards on the connected device.
 * @chinese 浏览和管理当前手表的钱包、名片和 Titan 二维码。
 */
@interface TSECardBagVC : TSCardPageVC
/** @brief Open a specific category. @chinese 从已有入口直接打开指定分类。
 * @param group 初始分类。 @return 卡包首页。 */
- (instancetype)initWithGroup:(TSCardGroup)group;
@end
