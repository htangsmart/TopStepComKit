#import "TSCardPageVC.h"
#import "TSCardSession.h"

/**
 * @brief Edit one card without changing its identity.
 * @chinese 编辑单张卡片，保留已有卡片的身份。
 */
@interface TSCardEditorVC : TSCardPageVC
/**
 * @brief Create or update one card in the same session as the list.
 * @chinese 使用列表所属的设备会话创建或更新一张卡。
 * @param session Original connection / 原连接。
 * @param type Explicit card type / 明确选择的类型。
 * @param existing Returned record, or nil for creation / 编辑时的设备记录，新建时为空。
 * @return Configured editor / 编辑页面。
 */
- (instancetype)initWithSession:(TSCardSession *)session type:(TSECardType)type existingCard:(TSECardModel *)existing;
/**
 * @brief Return to the list after writing or inspecting the device.
 * @chinese 写入成功或主动查询后返回列表。
 * @discussion The list reads again before showing details. 列表回读后才打开详情。
 * @note A nil card requests a list refresh only. 空卡片表示仅刷新列表。
 */
@property (nonatomic, copy) void (^onFinish)(TSECardModel *card, TSCardWriteResult result);
@end
