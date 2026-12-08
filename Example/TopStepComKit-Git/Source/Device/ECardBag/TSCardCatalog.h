#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Card categories available to the browser.
 * @chinese 卡包中可浏览的分类，「全部」仅用于列表筛选。
 */
typedef NS_ENUM(NSInteger, TSCardGroup) { TSCardGroupAll, TSCardGroupWallet, TSCardGroupBusiness, TSCardGroupTitan };

/**
 * @brief Presentation and identity rules shared by all card screens.
 * @chinese 各页面共用的卡片分类、名称与身份规则。
 */
@interface TSCardCatalog : NSObject

/**
 * @brief Look up the localized category title.
 * @chinese 获取分类标题。
 * @param group The category / 卡片分类。
 * @return Its display title / 本地化标题。
 */
+ (NSString *)titleForGroup:(TSCardGroup)group;

/**
 * @brief Look up the localized type title.
 * @chinese 获取类型名称。
 * @param type The SDK card type / SDK 卡片类型。
 * @return Its display title / 本地化名称。
 */
+ (NSString *)titleForType:(TSECardType)type;

/**
 * @brief Resolve the title of a returned record.
 * @chinese 固定卡使用类型名，自定义卡使用设备回报的名称。
 * @param card The returned record / 设备回读记录。
 * @return A title including an unnamed fallback / 显示标题，支持未命名占位。
 */
+ (NSString *)titleForCard:(TSECardModel *)card;

/**
 * @brief Determine which list owns a type.
 * @chinese 确定消费该类型的分类。
 * @param type The SDK card type / 卡片类型。
 * @return Its category, or All for an unknown type / 所属分类，未知类型返回全部。
 */
+ (TSCardGroup)groupForType:(TSECardType)type;

/**
 * @brief Determine whether the name participates in identity.
 * @chinese 判断名称是否参与卡片身份识别。
 * @param type The SDK card type / 卡片类型。
 * @return Whether this is a custom type / 是否为自定义类型。
 */
+ (BOOL)isCustomType:(TSECardType)type;

/**
 * @brief Read the device-supplied name when available.
 * @chinese 从设备记录安全地读取可选名称。
 * @param card Device record / 设备记录。
 * @return The reported name / 设备回报的名称，可为空。
 */
+ (nullable NSString *)nameOfCard:(nullable TSECardModel *)card;

/**
 * @brief Find the matching device record.
 * @chinese 在设备回读列表中定位目标卡片。
 * @param card Target card / 目标卡片。
 * @param records Device records / 设备记录。
 * @return The matched record, if present / 匹配记录，可为空。
 */
+ (nullable TSECardModel *)recordMatching:(TSECardModel *)card inRecords:(NSArray<TSECardModel *> *)records;

/**
 * @brief Look up a draft identity before creating a model.
 * @chinese 根据草稿的类型和名称检查是否会覆盖已有卡片。
 * @param type Target type / 卡片类型。
 * @param name Custom name / 自定义名称。
 * @param records Device records / 设备记录。
 * @return The matched record, if present / 匹配记录，可为空。
 */
+ (nullable TSECardModel *)recordWithType:(TSECardType)type
                                     name:(nullable NSString *)name
                                inRecords:(NSArray<TSECardModel *> *)records;

/**
 * @brief List the known new-platform type mappings.
 * @chinese 获取新平台已知的候选类型，具体固件可只支持其中一部分。
 * @param group Category to enumerate / 目标分类。
 * @return Types in display order / 按展示顺序排列的类型。
 */
+ (NSArray<NSNumber *> *)candidateTypesForGroup:(TSCardGroup)group;

/**
 * @brief Look up a list symbol.
 * @chinese 获取列表使用的系统图标名。
 * @param type Card type / 卡片类型。
 * @return Symbol name / 系统图标名。
 */
+ (NSString *)symbolForType:(TSECardType)type;
@end

NS_ASSUME_NONNULL_END
