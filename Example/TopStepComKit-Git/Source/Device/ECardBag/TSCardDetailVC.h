#import "TSCardPageVC.h"

/**
 * @brief Present a device record and its available QR content.
 * @chinese 展示设备状态及可恢复的二维码原文。
 */
@interface TSCardDetailVC : TSCardPageVC
/**
 * @brief Present one card returned by the SDK.
 * @chinese 展示 SDK 实际返回的单张卡片。
 * @param card Returned record / 回读记录。
 * @param writable Whether editing is enabled / 当前设备是否允许写入。
 * @param feedback Optional write result / 写入后的提示，可为空。
 * @return Card details / 卡片详情页。
 */
- (instancetype)initWithCard:(TSECardModel *)card writable:(BOOL)writable feedback:(NSString *)feedback;
/**
 * @brief Open the editor.
 * @chinese 请求编辑当前卡片。
 * @discussion Invoked by the bottom action. 由底部按钮触发。
 * @note Never invoked in read-only mode. 只读时禁用。
 */
@property (nonatomic, copy) void (^onEdit)(void);
@end
