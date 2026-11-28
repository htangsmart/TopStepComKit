//
//  TSSportModel.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/2/25.
//

#import "TSHealthValueModel.h"
#import "TSHRValueItem.h"
#import "TSSportItemModel.h"
#import "TSSportGPSItem.h"
#import "TSSportSummaryModel.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Sport activity model containing detailed metrics and measurements
 * @chinese 运动活动模型，包含详细的指标和测量数据
 *
 * @discussion
 * [EN]: This model represents a complete sport activity session, including:
 * - Basic activity information (type, duration, timestamps)
 * - Performance metrics (distance, steps, calories)
 * - Heart rate data (min, max, average, zones)
 * - Pace and speed measurements
 * - Detailed activity items and heart rate records
 *
 * [CN]: 此模型表示完整的运动活动会话，包括：
 * - 基本活动信息（类型、持续时间、时间戳）
 * - 性能指标（距离、步数、卡路里）
 * - 心率数据（最小值、最大值、平均值、区间）
 * - 配速和速度测量
 * - 详细的活动项目和心率记录
 */
@interface TSSportModel : TSHealthValueModel

/**
 * @brief Sport activity summary data
 * @chinese 运动活动总结数据
 *
 * @discussion
 * [EN]: Contains the summary information of the sport activity, including:
 * - Overall statistics and achievements
 * - Performance metrics summary
 * - Heart rate zone distribution
 *
 * [CN]: 包含运动活动的总结信息，包括：
 * - 整体统计和成就
 * - 性能指标总结
 * - 心率区间分布
 */
@property (nonatomic, strong) TSSportSummaryModel *summary;

/**
 * @brief Sport activity detail items
 * @chinese 运动活动详细数据项
 *
 * @discussion
 * [EN]: An array of TSSportItemModel objects containing detailed metrics and measurements
 * recorded during the sport activity. Each item represents a specific time point or segment
 * during the activity and includes:
 * - Basic metrics (distance, steps, calories, pace)
 * - Swimming metrics (style, laps, strokes, SWOLF)
 * - Jump rope metrics (counts, breaks, consecutive jumps)
 * - Elliptical metrics (counts, frequencies)
 * - Rowing metrics (counts, frequencies)
 *
 * [CN]: TSSportItemModel对象数组，包含运动活动期间记录的详细指标和测量值。
 * 每个项目代表活动期间的特定时间点或片段，包括：
 * - 基本指标（距离、步数、卡路里、配速）
 * - 游泳指标（泳姿、趟数、划水次数、SWOLF值）
 * - 跳绳指标（跳绳次数、中断次数、连续跳绳次数）
 * - 椭圆机指标（计数、频率）
 * - 划船机指标（计数、频率）
 */
@property (nonatomic, strong) NSArray<TSSportItemModel *> *sportItems;

/**
 * @brief Heart rate data array for sport activity
 * @chinese 运动活动的心率数据数组
 *
 * @discussion
 * [EN]: An array of TSHRValueItem objects containing heart rate measurements recorded during
 * the sport activity. Each item represents a heart rate data point at a specific time,
 * providing continuous heart rate monitoring throughout the activity.
 * The data includes:
 * - Timestamp of the measurement
 * - Heart rate value in BPM (Beats Per Minute)
 * - Current heart rate zone
 *
 * [CN]: TSHRValueItem对象数组，包含运动活动期间记录的心率测量值。
 * 每个项目代表特定时间点的心率数据，提供整个活动过程中的连续心率监测。
 * 数据包括：
 * - 测量时间戳
 * - 心率值（每分钟心跳次数）
 * - 当前心率区间
 */
@property (nonatomic, strong) NSArray<TSHRValueItem *> *heartRateItems;

/**
 * @brief Ordered GPS samples of this workout.
 * @chinese 按时间排列的运动轨迹点。
 *
 * @discussion
 * [EN]: Each element describes a device sample. Use its segment flag when drawing a track.
 * [CN]: 每个元素表示一个设备采样点，绘制轨迹时按点的分段标记断开。
 *
 * @note
 * [EN]: Defaults to an empty array, including for providers without a track.
 * [CN]: 默认返回空数组，适用于无轨迹的运动及未提供轨迹的设备。
 */
@property (nonatomic, copy) NSArray<TSSportGPSItem *> *gpsItems;

/**
 * @brief Designated-style initializer with summary only
 * @chinese 仅绑定运动会话汇总数据的初始化方法
 *
 * @param summary
 * EN: Session summary; `sportItems` and `heartRateItems` default to empty until set separately.
 * CN: 单次运动的汇总对象；`sportItems`、`heartRateItems` 需另行赋值，默认可为空。
 *
 * @return
 * EN: Initialized `TSSportModel` instance.
 * CN: 初始化后的 `TSSportModel` 实例。
 */
- (instancetype)initWithSummary:(TSSportSummaryModel *)summary;

/**
 * @brief Describe the workout summary, detail items, heart rate samples and ordered GPS track.
 * @chinese 输出运动摘要、运动明细、心率、轨迹点数及按顺序排列的 GPS 采样点。
 *
 * @return
 * EN: Human-readable description for logging.
 * CN: 便于日志阅读的多行描述字符串。
 */
- (NSString *)debugDescription;

@end

NS_ASSUME_NONNULL_END
