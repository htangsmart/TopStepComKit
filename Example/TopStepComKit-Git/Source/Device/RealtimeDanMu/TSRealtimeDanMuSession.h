//
//  TSRealtimeDanMuSession.h
//  TopStepComKit_Example
//

#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Coordinates the device list, page listener and writes for one connection.
 * @chinese 协调一次连接内的设备列表、入页监听和写入操作。
 *
 * @note
 * [EN]: Use on the main thread. Each new connection needs a new session.
 * [CN]: 在主线程使用。每次重新连接都需要创建新会话。
 */
@interface TSRealtimeDanMuSession : NSObject

/**
 * @brief Ordered device items from the last successful read.
 * @chinese 最近一次成功读取的设备原序列表。
 *
 * @discussion
 * [EN]: Filtering preserves the original positions used for deletion.
 * [CN]: 按归属筛选时保留设备原序，单删依赖该顺序。
 *
 * @note
 * [EN]: Empty before a successful read or after invalidation. Do not edit the returned items.
 * [CN]: 尚未读取成功或列表已失效时返回空数组。请勿修改返回的条目。
 */
@property (nonatomic, copy, readonly) NSArray<TSDanMuItem *> *items;

/**
 * @brief Whether the session has a device list from a successful read.
 * @chinese 当前是否持有读取成功的设备列表。
 *
 * @discussion
 * [EN]: An empty list is a valid snapshot. A missing response is not.
 * [CN]: 读取成功的空列表是有效快照，尚未读到列表或读取失败时没有快照。
 *
 * @note
 * [EN]: Check canDeleteAtIndex: before deleting a specific item.
 * [CN]: 单删前还需调用 canDeleteAtIndex: 检查目标位置。
 */
@property (nonatomic, assign, readonly) BOOL hasSnapshot;

/**
 * @brief Version used to reject selections from an obsolete list.
 * @chinese 用于拒绝旧列表选择的版本号。
 *
 * @discussion
 * [EN]: Capture this value with the selected device index and supply both when confirming deletion.
 * [CN]: 选择时记录当前版本和设备原始索引，确认单删时一并传回。
 *
 * @note
 * [EN]: Starts at zero and is valid only within this session.
 * [CN]: 初始为 0，仅在当前会话内有效。
 */
@property (nonatomic, assign, readonly) NSUInteger version;

/**
 * @brief Whether the connection and SDK entry still match this session.
 * @chinese 当前连接和 SDK 入口是否仍与本会话匹配。
 *
 * @discussion
 * [EN]: Evaluates the connection check supplied when the session was created.
 * [CN]: 每次读取时执行创建会话时传入的连接校验。
 *
 * @note
 * [EN]: When false, discard selections and reacquire the current device entry.
 * [CN]: 返回 NO 时须丢弃旧选择并重新获取当前设备入口。
 */
@property (nonatomic, assign, readonly, getter=isCurrent) BOOL current;

/**
 * @brief Whether a new write may start.
 * @chinese 当前是否允许提交写操作。
 *
 * @discussion
 * [EN]: Checks page ownership, connection validity and outstanding write results.
 * [CN]: 检查页面归属、连接有效性，以及是否有正在执行或尚待确认的写入。
 *
 * @note
 * [EN]: An ordinary list request does not block writes. Check the specific operation before submitting.
 * [CN]: 普通列表查询不占用写入权限。提交前还须检查具体操作是否可用。
 */
@property (nonatomic, assign, readonly) BOOL canWrite;

/**
 * @brief Whether a draft batch may be sent.
 * @chinese 当前是否允许发送草稿。
 *
 * @discussion
 * [EN]: Appending does not require a previous device list.
 * [CN]: 首次读取尚未结束或普通读取失败时，仍可追加弹幕。
 *
 * @note
 * [EN]: The page must also validate the draft content.
 * [CN]: 页面仍须校验草稿内容。
 */
@property (nonatomic, assign, readonly) BOOL canSend;

/**
 * @brief Whether items may be cleared by scope.
 * @chinese 当前是否允许按范围清除弹幕。
 *
 * @discussion
 * [EN]: The device applies the selected scope without using local row indices.
 * [CN]: 设备按所选范围执行清除，无需本地列表索引。
 *
 * @note
 * [EN]: Confirm the scope before submitting the command.
 * [CN]: 提交指令前须确认清除范围。
 */
@property (nonatomic, assign, readonly) BOOL canClear;

/**
 * @brief Whether a write needs a new device read before further changes.
 * @chinese 是否需要先重新读取设备列表才能继续写入。
 *
 * @discussion
 * [EN]: An uncertain write or failed verification requires a fresh list to avoid duplicate submissions.
 * [CN]: 写入结果不确定或回读失败时，先刷新列表，避免重复提交。
 *
 * @note
 * [EN]: Initially false. Refreshing never resends the command.
 * [CN]: 初始为 NO。刷新只读取列表，不会重新发送原指令。
 */
@property (nonatomic, assign, readonly) BOOL requiresRefresh;

/**
 * @brief Whether the device list can be requested.
 * @chinese 当前是否允许请求设备列表。
 *
 * @discussion
 * [EN]: A refresh can supersede an ordinary read but cannot interrupt write verification.
 * [CN]: 刷新可取代普通查询，不能打断写后核对。
 *
 * @note
 * [EN]: False without an active page, a current connection or query support.
 * [CN]: 未订阅、会话失效或不支持查询时为 NO。
 */
@property (nonatomic, assign, readonly) BOOL canRefresh;

/**
 * @brief Whether a query, write or verification is in progress.
 * @chinese 是否正在查询、写入或核对结果。
 *
 * @discussion
 * [EN]: Combines read and write progress for the page.
 * [CN]: 汇总当前读写进度，供页面显示操作状态。
 *
 * @note
 * [EN]: Initially false. Check canSend, canClear or canDeleteAtIndex: for write eligibility.
 * [CN]: 初始为 NO。发送、范围清除和单删分别检查 canSend、canClear 和 canDeleteAtIndex:。
 */
@property (nonatomic, assign, readonly, getter=isBusy) BOOL busy;

/**
 * @brief Whether the command completed and the first verification read is in progress.
 * @chinese 写指令是否已完成且正在首次回读核对。
 *
 * @discussion
 * [EN]: The first verification read shares the write lock with the command.
 * [CN]: 首次回读核对与写指令共用同一个写锁。
 *
 * @note
 * [EN]: False before command completion and during a later manual refresh.
 * [CN]: 指令尚未完成或后续手动刷新时为 NO。
 */
@property (nonatomic, assign, readonly, getter=isVerifying) BOOL verifying;

/**
 * @brief Whether the last readback differed from the requested list.
 * @chinese 最近一次回读是否与预期列表不一致。
 *
 * @discussion
 * [EN]: Compares the count, order and six fields of each message.
 * [CN]: 核对条数、顺序和各条弹幕的六个字段。
 *
 * @note
 * [EN]: A failed read has an error and cannot establish a mismatch.
 * [CN]: 读取失败时通过 lastError 表示，无法判断是否存在差异。
 */
@property (nonatomic, assign, readonly) BOOL mismatch;

/**
 * @brief Latest operation error, if any.
 * @chinese 最近一次操作的错误，成功时为空。
 *
 * @discussion
 * [EN]: Preserves the SDK error for troubleshooting and recovery.
 * [CN]: 保留 SDK 返回的错误以便排查和恢复。
 *
 * @note
 * [EN]: Initially nil. A readback mismatch alone does not set this property.
 * [CN]: 初始为 nil。仅有回读差异时不设置错误。
 */
@property (nonatomic, strong, readonly, nullable) NSError *lastError;

/**
 * @brief Localized progress, verification result or recovery instructions.
 * @chinese 本地化的操作进度、核对结果或恢复提示。
 *
 * @discussion
 * [EN]: Use the summary for the page status and differences for field details.
 * [CN]: 用于页面状态提示。具体字段变化见 differences。
 *
 * @note
 * [EN]: Initially an empty string. Use the state flags for control flow.
 * [CN]: 初始为空字符串。业务判断应读取状态属性。
 */
@property (nonatomic, copy, readonly) NSString *message;

/**
 * @brief Differences between the submitted list and the device readback.
 * @chinese 提交列表与设备回读列表之间的差异。
 *
 * @discussion
 * [EN]: Each entry shows the expected and actual values in that order. Rows use one-based display numbers.
 * [CN]: 每条按预期值、设备实值的顺序展示，条目序号从 1 开始。
 *
 * @note
 * [EN]: Empty when there is no mismatch. Display only on screen because entries may include message text.
 * [CN]: 无差异时为空数组。内容可能包含弹幕原文，仅用于屏幕展示。
 */
@property (nonatomic, copy, readonly) NSArray<NSString *> *differences;

/**
 * @brief Bind the device list to one ready connection.
 * @chinese 将设备列表绑定到一次已就绪的连接。
 *
 * @param interface
 * EN: Supported realtime danmaku entry for this device.
 * CN: 当前设备支持的实时弹幕入口。
 *
 * @param isCurrent
 * EN: Checks the original device, connection generation and entry before each operation.
 * CN: 每次操作前核对原设备、连接代次和接口实例的回调。
 *
 * @return
 * EN: A session with no active page.
 * CN: 尚未绑定页面的会话。
 */
- (instancetype)initWithInterface:(id<TSRealtimeDanMuInterface>)interface
                        isCurrent:(BOOL (^)(void))isCurrent NS_DESIGNATED_INITIALIZER;

/**
 * @brief Use the initializer that takes a device entry.
 * @chinese 需使用接收设备入口的初始化方法。
 *
 * @return
 * EN: Unavailable. Use initWithInterface:isCurrent: to create a session.
 * CN: 此方法不可用，请通过 initWithInterface:isCurrent: 创建会话。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Replace the active page and resume pending results or request a fresh list.
 * @chinese 接替当前页面的监听，恢复待处理结果或请求最新列表。
 *
 * @param owner
 * EN: Page that owns the subscription, held weakly.
 * CN: 持有订阅的页面，会话仅保留弱引用。
 *
 * @param onChange
 * EN: Runs on the main thread for each state change until ownership ends.
 * CN: 在主线程随状态变化多次触发，直至当前页面解除订阅或被接替。
 */
- (void)attachOwner:(id)owner onChange:(dispatch_block_t)onChange;

/**
 * @brief Stop listening only if the requesting page still owns the subscription.
 * @chinese 仅在调用页面仍持有订阅时取消监听。
 *
 * @param owner
 * EN: Page leaving the screen.
 * CN: 即将退出的页面。
 */
- (void)detachOwner:(id)owner;

/**
 * @brief Deliver unreported write and verification results to the active page.
 * @chinese 将未展示的写入和核对结果交给当前页面。
 *
 * @param handler
 * EN: Runs synchronously on the main thread once per available result, in command order.
 *     Receives success, action and a description. No call is made when no result is pending.
 * CN: 在主线程按指令顺序同步回调，每个结果仅交付一次，依次传入成功标记、操作名称及说明。
 *     没有待展示结果时不回调。
 */
- (void)consumeWriteResults:(void (^)(BOOL success, NSString *action, NSString *detail))handler;

/**
 * @brief Request a full list unless a write already includes a verification read.
 * @chinese 请求完整列表，写入期间的刷新合并到写后核对。
 */
- (void)refresh;

/**
 * @brief Return original device indices for a display filter.
 * @chinese 返回筛选条件对应的设备原始索引。
 *
 * @param scope
 * EN: All items, my items or friends' items.
 * CN: 全部、我的或好友。
 *
 * @return
 * EN: Zero-based indices in device order.
 * CN: 按设备顺序排列的从零开始的索引。
 */
- (NSArray<NSNumber *> *)indicesForScope:(TSDanMuClearScope)scope;

/**
 * @brief Check whether a device item can be deleted individually.
 * @chinese 判断设备记录是否允许单删。
 *
 * @param index
 * EN: Zero-based index in the full list.
 * CN: 完整列表中从零开始的索引。
 *
 * @return
 * EN: YES for a valid index when deletion is available.
 * CN: 支持单删且索引有效时返回 YES。
 */
- (BOOL)canDeleteAtIndex:(NSInteger)index;

/**
 * @brief Append a validated batch and verify the resulting list when supported.
 * @chinese 追加已校验的批次，支持查询时回读核对。
 *
 * @param items
 * EN: Items in submission order.
 * CN: 按提交顺序排列的弹幕。
 */
- (void)addItems:(NSArray<TSDanMuItem *> *)items;

/**
 * @brief Delete one item only if the selection is still current.
 * @chinese 仅在选择仍有效时删除一条设备弹幕。
 *
 * @param index
 * EN: Zero-based index in the full list.
 * CN: 完整列表中从零开始的索引。
 *
 * @param version
 * EN: List version at selection time.
 * CN: 选择时的列表版本。
 */
- (void)deleteAtIndex:(NSInteger)index version:(NSUInteger)version;

/**
 * @brief Clear device items in the selected scope.
 * @chinese 按所选范围清除设备弹幕。
 *
 * @param scope
 * EN: Scope to remove from the device.
 * CN: 要从设备清除的范围。
 */
- (void)clearScope:(TSDanMuClearScope)scope;

@end

NS_ASSUME_NONNULL_END
