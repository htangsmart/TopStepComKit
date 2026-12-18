#import "TSCardPageVC.h"

/** @brief Native wallet summary. @chinese 首页卡包数量与分类摘要。 */
@interface TSCardOverviewView : UIView
/**
 * @brief Render a count with a localized caption and category names.
 * @chinese 显示数量、数量含义以及可用分类。
 * @param count Display count or dash / 可见数量或未知占位。
 * @param caption Count description / 数量含义。
 * @param categories Available categories / 可用分类文字。
 * @return Summary card / 首页摘要卡。
 */
- (instancetype)initWithCount:(NSString *)count caption:(NSString *)caption categories:(NSString *)categories;
@end

/** @brief Tappable device record. @chinese 显示卡片身份和本机内容状态的可点击列表行。 */
@interface TSCardRowControl : UIControl
/**
 * @brief The SDK record backing this row.
 * @chinese 当前行对应的设备记录。
 * @discussion Used when opening details. 用于详情导航。
 * @note The list includes records with readable QR content. 列表中的记录具有可读取的二维码原文。
 */
@property (nonatomic, strong, readonly) TSECardModel *card;
/**
 * @brief Render one selectable card row.
 * @chinese 渲染一行可选择的卡片。
 * @param card Device record / 设备记录。
 * @return Configured row / 卡片列表行。
 */
- (instancetype)initWithCard:(TSECardModel *)card;

/** @brief Show a selection indicator in this row. @chinese 切换本行的勾选样式。
 * @param editing Whether selection mode is active. / 是否正在多选。
 * @param checked Whether this record is selected. / 此卡片是否已选。 */
- (void)showEditing:(BOOL)editing checked:(BOOL)checked;
@end
