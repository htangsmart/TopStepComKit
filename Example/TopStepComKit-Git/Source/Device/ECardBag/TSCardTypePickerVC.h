#import "TSBaseVC.h"
#import "TSCardSession.h"

/**
 * @brief A bottom sheet for selecting the category and wire-compatible card type.
 * @chinese 在底部面板选择分类和当前设备可写的卡片类型。
 */
@interface TSCardTypePickerVC : TSBaseVC
/**
 * @brief Open the sheet with all available types.
 * @chinese 打开面板时列出当前设备全部候选类型。
 * @param session Current device session / 当前连接。
 * @return Type picker / 类型选择面板。
 */
- (instancetype)initWithSession:(TSCardSession *)session;
/**
 * @brief Deliver the explicit choice.
 * @chinese 返回用户明确选择的类型。
 * @discussion Runs after dismissal on the main thread. 面板关闭后在主线程回调。
 * @note Ignored when the connection changes. 切换连接时丢弃。
 */
@property (nonatomic, copy) void (^onSelectType)(TSECardType type);
@end
