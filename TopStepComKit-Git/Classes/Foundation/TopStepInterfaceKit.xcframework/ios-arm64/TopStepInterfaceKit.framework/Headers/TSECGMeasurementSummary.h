#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// 心电实时测量最终结果；可选指标的 nil 表示设备未提供。
@interface TSECGMeasurementSummary : NSObject
@property (nonatomic, assign) UInt8 averageHeartRate;
@property (nonatomic, assign) UInt8 maximumHeartRate;
@property (nonatomic, assign) UInt8 minimumHeartRate;
@property (nonatomic, assign) UInt16 actualDurationInSeconds;
@property (nonatomic, assign) UInt8 normalHeartRatePercentage;
@property (nonatomic, assign) UInt8 fastHeartRatePercentage;
@property (nonatomic, assign) UInt8 slowHeartRatePercentage;
/// QTc 和 RMSSD 单位为毫秒。
@property (nonatomic, strong, nullable) NSNumber *qtc;
@property (nonatomic, strong, nullable) NSNumber *rmssd;
/// QRS 幅度单位为毫伏，时长单位为毫秒。
@property (nonatomic, strong, nullable) NSNumber *qrsAmplitude;
@property (nonatomic, strong, nullable) NSNumber *qrsDuration;
/// SDNN 和最近一次有效 RR 间期，单位均为毫秒。
@property (nonatomic, strong, nullable) NSNumber *sdnn;
@property (nonatomic, strong, nullable) NSNumber *hrv;
/// QRS 主波方向。1 向上，2 向下，0 或 nil 表示未知。
@property (nonatomic, strong, nullable) NSNumber *qrsDirection;
/// ST 段振幅，单位为毫伏。保留正负号，0 是有效值。
@property (nonatomic, strong, nullable) NSNumber *stAmplitude;
@end

NS_ASSUME_NONNULL_END
