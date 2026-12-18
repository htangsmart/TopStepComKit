//
//  TSRealtimeDanMuInterface.h
//  TopStepInterfaceKit
//

#import "TSKitBaseInterface.h"
#import "TSDanMuItem.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Receives the result of a realtime danmaku query.
 * @chinese 接收实时弹幕列表的查询结果。
 *
 * @param items
 * EN: All items in device order, an empty array if none are stored, or nil on failure.
 * CN: 成功时按设备原序返回完整列表，无记录时返回空数组，失败时为 nil。
 *
 * @param error
 * EN: The query or conversion error on failure, or nil on success.
 * CN: 查询或模型转换失败时的错误，成功时为 nil。
 */
typedef void (^TSDanMuListResultBlock)(NSArray<TSDanMuItem *> *_Nullable items,
                                      NSError *_Nullable error);

/**
 * @brief Manages realtime danmaku on the connected device.
 * @chinese 管理当前连接设备上的实时弹幕。
 *
 * @discussion
 * [EN]: Wait for the TopStep connection to be ready, then check isSupport.
 *       Check for error 2004 if the requested operation is unavailable.
 *       The UGREEN configuration controls the shared color.
 * [CN]: 等待 TopStep 业务连接就绪后检查 isSupport。单项操作不支持时返回错误码 2004。
 *       所有实时弹幕共用绿联配置中的颜色。
 */
@protocol TSRealtimeDanMuInterface <TSKitBaseInterface>

/**
 * @brief Fetch all stored danmaku in device order, including duplicates.
 * @chinese 查询设备保存的全部弹幕，保留原始顺序和重复项。
 *
 * @param completion
 * EN: Called once on the main thread with the complete list or an error.
 * CN: 在主线程回调一次，返回完整列表或错误。
 */
- (void)fetchDanMuItems:(TSDanMuListResultBlock)completion;

/**
 * @brief Delete one item by its position in the complete list.
 * @chinese 按最近一次完整查询结果中的位置删除单条弹幕。
 *
 * @param index
 * EN: Zero-based position in the latest complete list before filtering or sorting.
 * CN: 最近一次查询所得完整列表中的零基索引，取筛选或排序前的原始位置。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the deletion result.
 * CN: 可选回调，在主线程返回一次删除结果。
 *
 * @note
 * [EN]: The SDK currently accepts indices 0 through 127. Other values return error 3001.
 *       Check the index against the full list. Invalidate all indices when a write starts
 *       and fetch the list again before the next deletion.
 * [CN]: SDK 当前仅接受 0 至 127 的索引，超出范围时返回错误码 3001。
 *       调用前还需检查索引是否小于完整列表长度。写入开始即停用旧索引，重新查询后才能再次删除。
 */
- (void)deleteDanMuAtIndex:(NSInteger)index
               completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Register a handler called after the device enters its danmaku page.
 * @chinese 注册设备进入弹幕页面后的回调。
 *
 * @param block
 * EN: Called on the main thread after each entry. Pass nil to stop observing.
 * CN: 设备每次进入弹幕页后在主线程调用。传 nil 取消监听。
 *
 * @discussion
 * [EN]: There is one handler per instance. A new registration replaces it.
 *       Only the current owner should cancel it. The event does not fetch the list.
 * [CN]: 每个实例只保存一个回调，重复注册会替换原回调。仅当前持有者可取消。
 *       事件不自动查询列表，页面按需发起刷新。
 */
- (void)registerDeviceDidEnterDanMuPage:(void (^_Nullable)(void))block;

/**
 * @brief Append a batch of realtime danmaku in the supplied order.
 * @chinese 按传入顺序批量追加实时弹幕。
 *
 * @param items
 * EN: Items to append. An empty array succeeds without sending a request.
 * CN: 待追加的弹幕数组。传入空数组时直接返回成功，不向设备发包。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the batch result.
 * CN: 可选回调，在主线程返回一次整批添加结果。
 *
 * @note
 * [EN]: Invalid input rejects the batch before sending with error 3001.
 *       After a transmission failure, check the device before resending any items.
 * [CN]: 任一弹幕校验失败时拒绝整批发送，返回错误码 3001。
 *       传输中断时部分弹幕可能已写入，请先查询设备内容再决定是否补发。
 */
- (void)addDanMuItems:(NSArray<TSDanMuItem *> *)items
           completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Clear items by owner scope.
 * @chinese 按归属范围清除弹幕。
 *
 * @param scope
 * EN: Select all items, the current user's items, or friends' items.
 * CN: 清除范围，可选全部弹幕、我的弹幕或好友弹幕。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the clearing result.
 * CN: 可选回调，在主线程返回一次清除结果。
 *
 * @note
 * [EN]: An invalid scope returns error 3001 without sending a request.
 *       Use deleteDanMuAtIndex:completion: to remove one item by position.
 * [CN]: 清除范围无效时返回错误码 3001，不发送请求。
 *       按位置删除单条弹幕时，请使用 deleteDanMuAtIndex:completion:。
 */
- (void)clearDanMuWithScope:(TSDanMuClearScope)scope
                 completion:(nullable TSCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
