#import "TSHealthValueModel.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief History record of one game session.
 * @chinese 一局游戏的历史记录。
 */
@interface TSGameRecordModel : TSHealthValueModel

/**
 * @brief Session start time.
 * @chinese 本局开局时间。
 *
 * @discussion
 * [EN]: Seconds since 1970-01-01 00:00:00 UTC.
 * [CN]: 距 1970-01-01 00:00:00 UTC 的秒数。
 *
 * @note
 * [EN]: Multiple sessions may share this value.
 * [CN]: 多局可能具有相同的开始时间。
 */
@property (nonatomic, assign) NSTimeInterval startTime;

/**
 * @brief Device game type code.
 * @chinese 设备上报的游戏类型编码。
 *
 * @discussion
 * [EN]: Preserves the code reported for this session.
 * [CN]: 保留本局在设备上的原始类型值。
 *
 * @note
 * [EN]: Clients should accept unrecognized values.
 * [CN]: 接入方应允许尚未识别的类型值。
 */
@property (nonatomic, assign) NSInteger gameType;

/**
 * @brief Session duration in seconds.
 * @chinese 本局时长，单位为秒。
 *
 * @discussion
 * [EN]: Elapsed duration reported by the device.
 * [CN]: 使用设备记录的本局持续时长。
 *
 * @note
 * [EN]: startTime and duration use the same time unit.
 * [CN]: startTime 和 duration 的时间单位均为秒。
 */
@property (nonatomic, assign) NSInteger duration;

/**
 * @brief Score for this session.
 * @chinese 本局得分。
 *
 * @discussion
 * [EN]: The score belongs to this individual record.
 * [CN]: 该分数属于当前这局游戏。
 *
 * @note
 * [EN]: Zero is a valid score.
 * [CN]: 零分是有效结果。
 */
@property (nonatomic, assign) NSInteger score;

/**
 * @brief Level reported for this session.
 * @chinese 设备记录的本局等级或关卡。
 *
 * @discussion
 * [EN]: The meaning of the level depends on the game.
 * [CN]: 等级或关卡的业务含义由对应游戏定义。
 *
 * @note
 * [EN]: Preserve the original numbering.
 * [CN]: 保留原始编号。
 */
@property (nonatomic, assign) NSInteger level;

@end

NS_ASSUME_NONNULL_END
