#import "TSCardCatalog.h"

@class TSDeviceConnectionSnapshot;
NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Outcome of one write on the original connection.
 * @chinese 同一设备连接内的一次写入结果。
 */
typedef NS_ENUM(NSInteger, TSCardWriteResult) {
    TSCardWriteResultRejected,
    TSCardWriteResultAcknowledged,
    TSCardWriteResultVerified,
    TSCardWriteResultUnconfirmed
};

/**
 * @brief Device I/O and the latest list for one card session.
 * @chinese 管理单次设备连接的读写和最近读取的卡片。
 */
@interface TSCardSession : NSObject

/**
 * @brief Bind to the current ComKit device.
 * @chinese 绑定 ComKit 当前连接的设备。
 * @return A device-scoped session / 当前连接的会话。
 */
- (instancetype)init;

/**
 * @brief Bind a provider to its connection snapshot.
 * @chinese 将门面绑定到连接快照，每次回调重新核对连接。
 * @param bag Card facade / 当前设备卡包门面。
 * @param snapshot Starting connection / 会话开始时的快照。
 * @param currentSnapshot Latest-connection reader / 读取最新连接的函数。
 * @return A session for that connection / 与该连接关联的卡包会话。
 */
- (instancetype)initWithBag:(id<TSECardBagInterface>)bag
                   snapshot:(TSDeviceConnectionSnapshot *)snapshot
            currentSnapshot:(TSDeviceConnectionSnapshot * (^)(void))currentSnapshot;

/**
 * @brief Query categories with an available provider.
 * @chinese 查询当前门面可用的卡片分类。
 * @param bag Active facade / 当前门面。
 * @return Ordered category identifiers / 按展示顺序排列的分类。
 */
+ (NSArray<NSNumber *> *)groupsForBag:(nullable id<TSECardBagInterface>)bag;

/** @brief Enabled categories. @chinese 进入会话时可用的分类。 */
@property (nonatomic, copy, readonly) NSArray<NSNumber *> *groups;
/** @brief Display name. @chinese 已连接手表的显示名称。 */
@property (nonatomic, copy, readonly) NSString *deviceName;
/** @brief Whether to populate choices from returned slots. @chinese 是否仅展示设备回报的卡位。 */
@property (nonatomic, assign, readonly) BOOL usesReportedSlots;
/** @brief Whether the active provider supports custom names. @chinese 当前 Provider 是否支持具名卡。 */
@property (nonatomic, assign, readonly) BOOL supportsNames;
/** @brief Payload limit in UTF-8 bytes. @chinese 内容字节上限，0 表示不可写。 */
@property (nonatomic, assign, readonly) NSInteger contentLimit;
/** @brief Whether this is still the ready connection. @chinese 原连接是否仍然就绪。 */
@property (nonatomic, assign, readonly, getter=isCurrent) BOOL current;
/** @brief Whether a category refresh is in progress. @chinese 是否正在刷新。 */
@property (nonatomic, assign, readonly, getter=isReading) BOOL reading;

/**
 * @brief Refresh categories sequentially.
 * @chinese 顺序读取各分类，连接切换后丢弃旧回调。
 * @param completion Main-thread callback for a completed refresh / 有效会话刷新完成后在主线程回调。
 */
- (void)reloadWithCompletion:(void (^)(void))completion;

/**
 * @brief Retrieve the latest records.
 * @chinese 取得当前分类或全部分类的设备记录。
 * @param group The category or All / 分类或全部。
 * @return Records in device order / 分类内保持设备顺序的记录。
 */
- (NSArray<TSECardModel *> *)recordsForGroup:(TSCardGroup)group;

/**
 * @brief Check the last category read.
 * @chinese 判断该分类上一次读取是否失败。
 * @param group A device category / 实际设备分类。
 * @return Whether the read failed / 是否发生读取错误。
 */
- (BOOL)failedToReadGroup:(TSCardGroup)group;

/**
 * @brief List candidate types for this connection.
 * @chinese 获取当前连接可选择的卡片类型。
 * @param group A device category or All for the combined list / 设备分类，或全部可选分类。
 * @return Types in display order / 有序类型列表。
 */
- (NSArray<NSNumber *> *)typesForGroup:(TSCardGroup)group;

/**
 * @brief Write one card on the bound device.
 * @chinese 向绑定的设备写入一张卡片。
 * @param card The complete card to send / 要发送的卡片。
 * @param completion Main-thread outcome while the connection is current / 原连接仍有效时在主线程回调。
 */
- (void)saveCard:(TSECardModel *)card
      completion:(void (^)(TSCardWriteResult result, NSError *_Nullable error))completion;
/**
 * @brief Whether this session can delete cards on the connected device.
 * @chinese 当前会话是否可在已连接设备上删除卡片。
 *
 * @discussion
 * [EN]: Controls the edit action and is checked again before deleting the selection.
 * [CN]: 用于控制编辑入口，提交所选卡片前会再次检查。
 *
 * @note
 * [EN]: Returns NO for an inactive session or when the provider cannot confirm deletion support.
 * [CN]: 会话失效或 Provider 无法确认删除能力时返回 NO。
 */
@property (nonatomic, assign, readonly) BOOL supportsDeletion;

/** @brief Delete the selected device records in order, stopping at the first failure.
 * @chinese 一次提交所选卡片，按 SDK 批次回调移除已确认项。
 * @param cards Records from the current device list. / 当前设备列表中的记录。
 * @param didDelete Called for each confirmed card when the batch returns. / 收到批次结果时，依次返回每张已确认删除的卡片。
 * @param completion Final result and first unsuccessful card, if any. / 批次结果及首张失败卡片。 */
- (void)deleteCards:(NSArray<TSECardModel *> *)cards didDelete:(void (^)(TSECardModel *card))didDelete
         completion:(void (^)(TSCardWriteResult result, TSECardModel *_Nullable stoppedAt))completion;
@end

NS_ASSUME_NONNULL_END
