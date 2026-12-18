#import "TSBaseVC.h"
#import "TSCardCatalog.h"

/**
 * @brief Shared scrolling page with an action anchored above the keyboard.
 * @chinese 列表、详情与编辑页共用的滚动布局，底部操作避让键盘。
 */
@interface TSCardPageVC : TSBaseVC
/** @brief Stack for page content. @chinese 页面内容按阅读顺序排列。 */
@property (nonatomic, strong, readonly) UIStackView *contentStack;
/** @brief Scroll container shared by browsing and selection. @chinese 浏览和选择共用的滚动容器。 */
@property (nonatomic, strong, readonly) UIScrollView *scrollView;
/** @brief Bottom action button. @chinese 跟随安全区和键盘的主操作按钮。 */
@property (nonatomic, strong, readonly) UIButton *primaryButton;

/**
 * @brief Wallet accent color.
 * @chinese 卡包主色。
 * @return The shared green accent / 共用的绿色。
 */
+ (UIColor *)accentColor;

/** @brief Destructive action color. @chinese 卡包删除操作的颜色。
 * @return A red with sufficient contrast for white text. / 适合白色按钮文字的红色。 */
+ (UIColor *)destructiveColor;

/**
 * @brief Make a multiline Dynamic Type label.
 * @chinese 创建支持动态字体的多行标签。
 * @param text Visible text / 显示文字。
 * @param style Dynamic font style / 系统字体样式。
 * @return A configured label / 配置好的标签。
 */
+ (UILabel *)labelWithText:(NSString *)text style:(UIFontTextStyle)style;

/**
 * @brief Create a category-colored type icon.
 * @chinese 按类型创建带分类颜色的图标。
 * @param type SDK card type / SDK 卡片类型。
 * @return A sized icon tile / 固定尺寸的图标视图。
 */
+ (UIView *)tileForType:(TSECardType)type;

/**
 * @brief Configure the bottom action.
 * @chinese 更新底部操作，替换已有点击处理。
 * @param title Button title / 按钮标题。
 * @param action Selector on this controller / 当前控制器上的选择器。
 */
- (void)setPrimaryTitle:(NSString *)title action:(SEL)action;

/**
 * @brief Remove the previous rendering.
 * @chinese 刷新时清空滚动内容，保留底部操作区。
 */
- (void)resetContent;
@end
