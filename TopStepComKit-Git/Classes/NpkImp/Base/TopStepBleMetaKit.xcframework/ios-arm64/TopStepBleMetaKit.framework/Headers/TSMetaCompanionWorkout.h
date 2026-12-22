//
//  TSMetaCompanionWorkout.h
//  TopStepBleMetaKit
//

#import "TSBusinessBase.h"

NS_ASSUME_NONNULL_BEGIN

@class TSMetaPeripheralInfo;
@class TSBleWriteContext;

/**
 * @brief Workout state shared by status notifications, queries and controls.
 * @chinese 运动状态通知、查询和控制共用的协议模型。
 */
@interface TSMetaSportStatus : NSObject

/** @brief PB sport index, zero for outdoor cycling or an idle query. @chinese PB 运动编号，户外骑行和空闲查询均为零，按状态区分。 */
@property (nonatomic, assign) int32_t sportType;
/** @brief Maps to _SportStatus.linkId (field 2). @chinese 映射协议 linkId，App 发起时为 Unix 秒，本地运动或空闲为零。 */
@property (nonatomic, assign) int64_t workoutID;
/** @brief 0 stop/idle, 1 start, 2 pause, 3 resume/active. @chinese 0 停止或空闲，1 开始，2 暂停，3 恢复或进行中。 */
@property (nonatomic, assign) int32_t state;

@end

/**
 * @brief Device report in protocol units for one companion workout.
 * @chinese 设备上报的单次互联运动实时数据，保留协议单位。
 */
@interface TSMetaSportLinkData : NSObject

/** @brief PB sport index, zero for outdoor cycling. @chinese PB 运动编号，零表示户外骑行。 */
@property (nonatomic, assign) int32_t sportType;
/** @brief Maps to _SportLinkData.linkId (field 2). @chinese 映射协议 linkId，沿用 App 发起时的 Unix 秒。 */
@property (nonatomic, assign) int64_t workoutID;
/** @brief Total steps. @chinese 累计步数。 */
@property (nonatomic, assign) int32_t steps;
/** @brief Total small calories. @chinese 累计热量，单位为小卡。 */
@property (nonatomic, assign) int32_t calories;
/** @brief Current heart rate in beats per minute. @chinese 当前心率，单位为次每分钟。 */
@property (nonatomic, assign) int32_t heartRate;
/** @brief Elapsed workout time in seconds. @chinese 累计运动时长，单位为秒。 */
@property (nonatomic, assign) int32_t duration;
/** @brief Total distance in centimeters. @chinese 累计距离，单位为厘米。 */
@property (nonatomic, assign) int32_t distance;
/** @brief Average steps per minute. @chinese 平均步频，单位为步每分钟。 */
@property (nonatomic, assign) int32_t cadence;
/** @brief Seconds per kilometer, zero if unsupported. @chinese 配速，单位为秒每千米，不支持时为零。 */
@property (nonatomic, assign) int32_t pace;
/** @brief Meters per minute, zero if unsupported. @chinese 速度，单位为米每分钟，不支持时为零。 */
@property (nonatomic, assign) int32_t speed;

@end

/**
 * @brief Workout status and companion workout commands in group 0x05.
 * @chinese 0x05 指令组的运动状态和互联运动业务。
 */
@interface TSMetaCompanionWorkout : TSBusinessBase

/**
 * @brief Send a workout control event and verify the device result.
 * @chinese 发送运动控制事件并校验设备应答。
 * @param status Sport type, positive session ID and action. 运动类型、正数会话 ID 和控制动作。
 * @param completion Transport and device result. 传输和设备处理结果。
 * @return No return value. 无返回值。
 */
+ (void)sendStatus:(TSMetaSportStatus *)status completion:(TSMetaCompletionBlock)completion;

/**
 * @brief Send a control to the original connection.
 * @chinese 在原连接上发送控制，换表后不得改发到新设备。
 * @param status Workout action. 运动控制事件。
 * @param context Original connection, or nil to bind at enqueue. 原连接，传 nil 时在入队时绑定。
 * @param completion Device or transport result. 设备或传输结果。
 * @return No return value. 无返回值。
 */
+ (void)sendStatus:(TSMetaSportStatus *)status context:(nullable TSBleWriteContext *)context
        completion:(TSMetaCompletionBlock)completion;

/**
 * @brief Query the current local or app workout.
 * @chinese 查询当前本地或 App 发起的运动。
 * @param completion Current status (all zeros if idle) or error. 当前状态（空闲时全零）或错误。
 * @return No return value. 无返回值。
 */
+ (void)queryStatusWithCompletion:(void (^)(TSMetaSportStatus * _Nullable status, NSError * _Nullable error))completion;

/**
 * @brief Query status on the original connection.
 * @chinese 在原连接上查询当前运动状态。
 * @param context Original connection, or nil to bind at enqueue. 原连接，传 nil 时在入队时绑定。
 * @param completion Status or error. 运动状态或错误。
 * @return No return value. 无返回值。
 */
+ (void)queryStatusWithContext:(nullable TSBleWriteContext *)context
                    completion:(void (^)(TSMetaSportStatus * _Nullable status, NSError * _Nullable error))completion;

/**
 * @brief Query ordered live display item IDs for a sport.
 * @chinese 按运动类型查询有序的实时显示项 ID 列表。
 * @param sportType Zero-based PB sport index. 从零开始的 PB 运动编号。
 * @param completion Up to 48 bytes of IDs or an error. 最多 48 字节的 ID 列表或错误。
 * @return No return value. 无返回值。
 */
+ (void)fetchDisplayConfigsForSportType:(int32_t)sportType
                            completion:(void (^)(NSData * _Nullable configs, NSError * _Nullable error))completion;

/**
 * @brief Read live display items on the original connection.
 * @chinese 在原连接上获取实时显示项。
 * @param sportType Zero-based PB sport index. 从零开始的 PB 运动编号。
 * @param context Original connection, or nil to bind at enqueue. 原连接，传 nil 时在入队时绑定。
 * @param completion Ordered display IDs or error. 有序显示项 ID 或错误。
 * @return No return value. 无返回值。
 */
+ (void)fetchDisplayConfigsForSportType:(int32_t)sportType context:(nullable TSBleWriteContext *)context
                            completion:(void (^)(NSData * _Nullable configs, NSError * _Nullable error))completion;

/**
 * @brief Read the maximum duration of a companion workout.
 * @chinese 读取设备互联运动的最长时长。
 * @param info Device information from the connected device. 当前设备信息。
 * @return Maximum minutes, defaulting to 360. 最大分钟数，默认 360。
 */
+ (NSInteger)sportLinkMaxMinutesForPeripheralInfo:(nullable TSMetaPeripheralInfo *)info;

/**
 * @brief Observe local and app workout state changes.
 * @chinese 监听本地和 App 发起的运动状态变化。
 * @param completion State change or decoding error. 状态变化或解码错误。
 * @return Independent subscription token. 独立的订阅标识。
 */
+ (NSString *)observeStatus:(void (^)(TSMetaSportStatus * _Nullable status, NSError * _Nullable error))completion;

/**
 * @brief Observe device-originated companion workout reports.
 * @chinese 监听设备主动上报的互联运动实时数据。
 * @param completion Live report or decoding error. 实时数据或解码错误。
 * @return Independent subscription token. 独立的订阅标识。
 */
+ (NSString *)observeReport:(void (^)(TSMetaSportLinkData * _Nullable report, NSError * _Nullable error))completion;

/**
 * @brief Remove one status or report subscription.
 * @chinese 注销指定的状态或实时数据订阅。
 * @param identifier Token returned by the registration method. 注册时返回的订阅标识。
 * @return No return value. 无返回值。
 */
+ (void)removeObserverWithIdentifier:(NSString *)identifier;

@end

NS_ASSUME_NONNULL_END
