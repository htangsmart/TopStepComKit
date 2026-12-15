//
//  TSRealtimeDanMuLogView.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Rolling history of user actions and device verification results.
 * @chinese 用户操作和设备核对结果的滚动记录。
 *
 * @discussion
 * [EN]: Logs the command and the readback separately when the watch supports queries.
 * [CN]: 设备支持查询时，分别记录写指令及回读核对结果。
 */
@interface TSRealtimeDanMuLogView : UIView

/**
 * @brief Height required by the current content in points.
 * @chinese 当前内容所需高度，单位为点。
 *
 * @discussion
 * [EN]: Includes the heading, the scrollable record area and spacing.
 * [CN]: 包含标题、可滚动记录区及间距。
 *
 * @note
 * [EN]: The height stays fixed as the number of records changes.
 * [CN]: 记录条数变化时高度保持不变。
 */
@property (nonatomic, assign, readonly) CGFloat preferredHeight;

/**
 * @brief Appends one call record.
 * @chinese 追加一条调用记录。
 *
 * @param success
 * EN: Whether the operation completed without a reported error or mismatch.
 * CN: 操作是否完成且未报告错误或差异。
 *
 * @param action
 * EN: User action to record.
 * CN: 需要记录的用户操作。
 *
 * @param detail
 * EN: Verification status or error description.
 * CN: 核对状态或错误描述。
 */
- (void)appendSuccess:(BOOL)success action:(NSString *)action detail:(NSString *)detail;

/**
 * @brief Clears all records.
 * @chinese 清空全部记录。
 */
- (void)clearRecords;

@end

NS_ASSUME_NONNULL_END
