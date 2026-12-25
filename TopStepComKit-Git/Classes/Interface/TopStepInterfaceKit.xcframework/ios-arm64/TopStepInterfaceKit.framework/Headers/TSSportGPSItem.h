#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief A GPS sample belonging to a workout track.
 * @chinese 一次运动轨迹的 GPS 采样点。
 */
@interface TSSportGPSItem : NSObject

/**
 * @brief Sample timestamp.
 * @chinese 采样时间。
 *
 * @discussion
 * [EN]: Unix seconds, including the fractional part.
 * [CN]: Unix 时间戳，单位为秒，保留小数。
 *
 * @note
 * [EN]: Taken at the device sample time.
 * [CN]: 取设备采样时刻。
 */
@property (nonatomic, assign) NSTimeInterval timestamp;

/**
 * @brief Latitude in degrees.
 * @chinese 纬度。
 *
 * @discussion
 * [EN]: Latitude as reported by the provider.
 * [CN]: 供应商提供的原始纬度，单位为度。
 *
 * @note
 * [EN]: Valid range is −90 to 90.
 * [CN]: 取值范围为 -90 到 90。
 */
@property (nonatomic, assign) double latitude;

/**
 * @brief Longitude in degrees.
 * @chinese 经度。
 *
 * @discussion
 * [EN]: Longitude as reported by the provider.
 * [CN]: 供应商提供的原始经度，单位为度。
 *
 * @note
 * [EN]: Valid range is −180 to 180.
 * [CN]: 取值范围为 -180 到 180。
 */
@property (nonatomic, assign) double longitude;

/**
 * @brief Altitude in meters.
 * @chinese 海拔。
 *
 * @discussion
 * [EN]: Elevation at the sample position.
 * [CN]: 采样位置的海拔，单位为米。
 *
 * @note
 * [EN]: Fit uses zero for legacy rows without altitude.
 * [CN]: Fit 对缺失海拔的历史数据返回 0。
 */
@property (nonatomic, assign) double altitude;

/**
 * @brief Visible satellite count.
 * @chinese 卫星数。
 *
 * @discussion
 * [EN]: Satellite count for this sample.
 * [CN]: 此点采样时的卫星数量。
 *
 * @note
 * [EN]: Fit uses zero for legacy rows without a count.
 * [CN]: Fit 对缺失卫星数的历史数据返回 0。
 */
@property (nonatomic, assign) NSUInteger satellitesCount;

/**
 * @brief Start of a track segment.
 * @chinese 是否为轨迹分段起点。
 *
 * @discussion
 * [EN]: A true value starts a new segment.
 * [CN]: 为 YES 时，从该点开始新的一段轨迹。
 *
 * @note
 * [EN]: Historical points without a segment flag return NO.
 * [CN]: 历史数据缺少分段标记时为 NO。
 */
@property (nonatomic, assign) BOOL isStartingPoint;

/**
 * @brief Describe a GPS sample for debugging.
 * @chinese 输出单个 GPS 采样点的调试信息。
 *
 * @return
 * EN: A single line with the timestamp, coordinates, altitude, satellite count and segment start flag.
 * CN: 包含采样时间、经纬度、海拔、卫星数和分段起点标记的单行描述。
 */
- (NSString *)debugDescription;

@end

NS_ASSUME_NONNULL_END
