//
//  TSPeripheralConnectParam.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/2/20.
//

#import <Foundation/Foundation.h>
#import "TSComEnumDefines.h"
#import "TSUserInfoModel.h"
#import "TSAIVendor.h"
NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Default connection timeout in seconds. Current value: 10 seconds.
 * @chinese 默认连接超时时间，单位秒。当前值为 10 秒。
 */
FOUNDATION_EXPORT NSTimeInterval const TSDefaultPeripheralConnectTimeout;

/**
 * @brief Default maximum auto-reconnect attempts. Current value: 5.
 * @chinese 默认最大自动重连次数。当前值：5。
 */
FOUNDATION_EXPORT NSInteger const TSDefaultPeripheralMaxReconnectCount;

/**
 * @brief Optional settings for a device connection.
 * @chinese 设备连接的可选参数。
 */
@interface TSConnectExtraParam : NSObject

@end

/**
 * @brief Classic Bluetooth connection options.
 * @chinese 经典蓝牙连接选项。
 */
@interface TSFitConnectExtraParam : TSConnectExtraParam

/**
 * @brief Whether to also connect Classic Bluetooth when supported.
 * @chinese 支持时是否同时连接经典蓝牙。
 */
@property (nonatomic, assign) BOOL allowConnectWithBT;

@end

/**
 * @brief Optional user profile for authentication.
 * @chinese 鉴权时可提供的用户资料。
 */
@interface TSNpkConnectExtraParam : TSConnectExtraParam

/**
 * @brief User gender supplied for authentication.
 * @chinese 鉴权使用的用户性别。
 *
 * @note
 * [EN]: Defaults to Unknown. User information remains optional.
 * [CN]: 默认为 Unknown；鉴权用户资料仍为可选信息。
 */
@property (nonatomic, assign) TSUserGender gender;

/**
 * @brief User age supplied for authentication.
 * @chinese 鉴权使用的用户年龄。
 */
@property (nonatomic, assign) UInt8 age;

/**
 * @brief User height in centimeters.
 * @chinese 用户身高，单位为厘米。
 */
@property (nonatomic, assign) CGFloat height;

/**
 * @brief User weight in kilograms.
 * @chinese 用户体重，单位为千克。
 */
@property (nonatomic, assign) CGFloat weight;

/**
 * @brief User birthday supplied for authentication.
 * @chinese 鉴权使用的用户生日。
 *
 * @discussion
 * [EN]: A calendar date string, for example "1990/01/01".
 * [CN]: 日历日期字符串，例如 "1990/01/01"。
 *
 * @note
 * [EN]: Defaults to nil. Nil, an empty string, or "0" means the birthday is unspecified.
 * [CN]: 默认为 nil。nil、空字符串或「0」均表示未提供生日。
 */
@property (nonatomic, copy, nullable) NSString *birthday;

/**
 * @brief Last update time of the user profile.
 * @chinese 用户资料的上次更新时间。
 *
 * @discussion
 * [EN]: Seconds since 1970-01-01 00:00:00 UTC; fractional seconds are allowed.
 * [CN]: 自 1970-01-01 00:00:00 UTC 起的秒数，允许小数秒。
 *
 * @note
 * [EN]: Defaults to 0, which uses the current whole second when sending valid
 *       optional user information without changing this parameter object.
 * [CN]: 默认为 0；发送有效的可选用户资料时自动使用当前整秒，
 *       不修改本参数对象。
 */
@property (nonatomic, assign) NSTimeInterval updateTime;

@end

/**
 * @brief AI authorization options for the connected device.
 * @chinese 设备连接时的 AI 授权选项。
 */
@interface TSBudsConnectExtraParam : TSConnectExtraParam

/**
 * @brief StarBurst authentication SDK mode
 * @chinese StarBurst 鉴权模式
 *
 * @discussion
 * [EN]: Uses the vendor public values 1 through 5; no mode is inferred.
 * [CN]: 使用厂商公开的 1 至 5 枚举值，不根据设备名称推断。
 *
 * @note
 * [EN]: Defaults to nil; required with an explicit StarBurst product.
 * [CN]: 默认为 nil；显式配置 StarBurst 项目时必须提供。
 */
@property (nonatomic, copy, nullable) NSNumber *starBurstAuthSDK;

/**
 * @brief StarBurst authorization product identifier
 * @chinese StarBurst 授权项目标识
 *
 * @discussion
 * [EN]: Separate from the device firmware project number and chat prompt.
 * [CN]: 与设备固件项目号和对话 prompt 分离。
 *
 * @note
 * [EN]: Defaults to nil; explicit values must be nonempty.
 * [CN]: 默认为 nil；显式传入时不能为空。
 */
@property (nonatomic, copy, nullable) NSString *starBurstProductId;

/**
 * @brief StarBurst authorization environment
 * @chinese StarBurst 授权环境
 *
 * @note
 * [EN]: Defaults to nil; nil leaves the environment unspecified.
 * [CN]: 默认为 nil；nil 表示未指定环境。
 */
@property (nonatomic, copy, nullable) NSString *starBurstPPEEnvironment;

/**
 * @brief MltCloud authorization channel
 * @chinese MltCloud 授权渠道
 *
 * @note
 * [EN]: Defaults to nil; explicit values must be nonempty.
 * [CN]: 默认为 nil；显式传入时不能为空。
 */
@property (nonatomic, copy, nullable) NSString *mltCloudChannelId;

/**
 * @brief MltCloud staging environment selection
 * @chinese MltCloud 测试环境选择
 *
 * @note
 * [EN]: Defaults to NO.
 * [CN]: 默认为 NO。
 */
@property (nonatomic, assign) BOOL mltCloudStagingEnvironment;

/**
 * @brief Validate explicitly supplied AI authorization parameters
 * @chinese 校验显式提供的 AI 授权参数
 *
 * @return
 * EN: An error for incomplete or invalid configuration; nil also permits BLE-only connections.
 * CN: 配置不完整或非法时返回错误；nil 也允许未配置 AI 的纯蓝牙连接。
 */
- (nullable NSError *)validateAIAuthenticationParameters;

/**
 * @brief AI license ID for device authentication.
 * @chinese 设备鉴权使用的 AI 授权 ID。
 *
 * @discussion
 * [EN]: Supply the license issued for this device when AI authorization is required. Otherwise this can be nil.
 * [CN]: 设备需要 AI 授权时传入为它签发的授权 ID，否则可传 nil。
 */
@property (nonatomic, copy, nullable) NSString *aiLicense;

/**
 * @brief AI service used for device authentication.
 * @chinese 设备鉴权使用的 AI 服务。
 *
 * @discussion
 * [EN]: Select the service associated with the device's AI license. Defaults to TSAIVendorUnknown.
 * [CN]: 根据设备的 AI 授权选择对应服务，默认为 TSAIVendorUnknown。
 */
@property (nonatomic, assign) TSAIVendor aiVendor;

@end

/**
 * @brief Peripheral connection parameters.
 * @chinese 外设连接参数。
 */
@interface TSPeripheralConnectParam : NSObject

/**
 * @brief User ID for device connection
 * @chinese 设备连接的用户ID
 *
 * @discussion
 * [EN]: Required. Identifies the app user that owns or logs in to the device.
 *       Must not be nil or empty.
 * [CN]: 必传。用于标识当前连接、绑定或登录设备的 App 用户。
 *       不能为空。
 *
 * @note
 * [EN]: Pass 1–32 UTF-8 bytes, inclusive. If the connection completion reports
 *       eTSBleErrorInvalidParam (9003), check the encoded length of the user ID.
 * [CN]: 请传入 UTF-8 编码长度为 1 至 32 字节（含边界）的用户 ID。
 *       若连接回调返回 eTSBleErrorInvalidParam（9003），请检查用户 ID 的编码长度。
 */
@property (nonatomic,strong,nonnull) NSString * userId;

/**
 * @brief auth code obtained from QR code scanning during device binding
 * @chinese 设备绑定时通过扫描二维码获得的随机码
 *
 * @discussion
 * [EN]: Required only when binding from QR-code scanning. It can be nil for
 *       search-based connection or already-bound login flows.
 * [CN]: 仅扫码绑定时必传。搜索连接或已绑定设备登录流程可为空。
 */
@property (nonatomic,strong) NSString * authCode;

/**
 * @brief Connection timeout in seconds
 * @chinese 连接超时时间（秒）
 *
 * @discussion
 * [EN]: Overrides defaultConnectTimeout for devices supporting per-request timeouts.
 * [CN]: 对支持单次配置的设备，本次连接使用指定秒数。
 * @note
 * [EN]: An unset or nonpositive value reads as zero and inherits the initialization value.
 * [CN]: 未设置或设为非正数时读取为 0，继承初始化配置。
 */
@property (nonatomic, assign) NSInteger connectTimeout;

/**
 * @brief Device binding confirmation timeout for this request, in whole seconds.
 * @chinese 本次请求等待设备确认绑定的秒数。
 * @discussion
 * [EN]: Overrides defaultPairingConfirmationTimeout when per-request confirmation is supported.
 * [CN]: 对支持单次配对配置的设备，本次绑定使用指定秒数。
 * @note
 * [EN]: An unset or nonpositive value reads as zero and inherits the initialization value.
 * [CN]: 未设置或设为非正数时读取为 0，继承初始化配置。
 */
@property (nonatomic, assign) NSInteger pairingConfirmationTimeout;

/**
 * @brief Maximum auto-reconnect attempts after an unexpected disconnection
 * @chinese 异常断开后的最大自动重连次数
 *
 * @discussion
 * [EN]: After an established connection drops unexpectedly, the SDK retries up to this many times.
 *       User-initiated disconnects and permanent errors do not trigger reconnection.
 *       If 0 or negative, the SDK uses TSDefaultPeripheralMaxReconnectCount (5).
 * [CN]: 已建立的连接异常断开后，SDK 最多重连的次数。
 *       用户主动断开与永久性错误不会触发重连。
 *       为0或负数时，SDK 使用 TSDefaultPeripheralMaxReconnectCount（5）。
 *
 * @note
 * [EN]: Default is TSDefaultPeripheralMaxReconnectCount (5).
 * [CN]: 默认值为 TSDefaultPeripheralMaxReconnectCount（5）。
 */
@property (nonatomic,assign) NSInteger maxReconnectCount;

/**
 * @brief Whether the SDK automatically sets the device time after connection
 * @chinese 连接成功后 SDK 是否自动设置设备时间
 *
 * @note
 * [EN]: Defaults to NO. Set to YES explicitly to enable automatic time setting.
 * [CN]: 默认为 NO。调用方需显式设置为 YES 才会自动设置时间。
 */
@property (nonatomic, assign) BOOL shouldAutoSetTime;

/**
 * @brief Whether the SDK automatically sets the device language after connection
 * @chinese 连接成功后 SDK 是否自动设置设备语言
 *
 * @note
 * [EN]: Defaults to NO. Set to YES explicitly to enable automatic language setting.
 * [CN]: 默认为 NO。调用方需显式设置为 YES 才会自动设置语言。
 */
@property (nonatomic, assign) BOOL shouldAutoSetLanguage;


/**
 * @brief Optional settings for the target device.
 * @chinese 目标设备的可选连接设置。
 *
 * @discussion
 * [EN]: Supply the extra parameters required by the device, such as user information for authentication.
 * [CN]: 按设备需要传入补充参数，例如鉴权所需的用户资料。
 */
@property (nonatomic,strong,nullable) TSConnectExtraParam * extraParam;


/**
 * @brief Create connection parameters for a user.
 * @chinese 使用用户 ID 创建连接参数。
 *
 * @param userId
 * EN: Required user ID, 1–32 bytes in UTF-8.
 * CN: 必填的用户 ID，UTF-8 编码长度为 1 至 32 字节。
 *
 * @return
 * EN: Connection parameters that can be configured before connecting.
 * CN: 连接前可继续设置的参数对象。
 */
+ (instancetype)paramWithUserId:(NSString *)userId;

/**
 * @brief Create connection parameters with a binding code.
 * @chinese 使用用户 ID 和绑定码创建连接参数。
 *
 * @param userId
 * EN: Required user ID, 1–32 bytes in UTF-8.
 * CN: 必填的用户 ID，UTF-8 编码长度为 1 至 32 字节。
 *
 * @param authCode
 * EN: Binding code for QR-code binding, or nil when optional.
 * CN: 扫码绑定时使用的绑定码，选填时可传 nil。
 *
 * @return
 * EN: The connection parameters.
 * CN: 创建的连接参数对象。
 */
+ (instancetype)paramWithUserId:(NSString *)userId authCode:(nullable NSString *)authCode;

/**
 * @brief Create connection parameters with platform-specific options.
 * @chinese 使用平台补充选项创建连接参数。
 *
 * @param userId
 * EN: Required user ID, 1–32 bytes in UTF-8.
 * CN: 必填的用户 ID，UTF-8 编码长度为 1 至 32 字节。
 *
 * @param authCode
 * EN: Binding code for QR-code binding, or nil when optional.
 * CN: 扫码绑定时使用的绑定码，选填时可传 nil。
 *
 * @param extraParam
 * EN: Optional parameters for the target platform.
 * CN: 目标平台的可选补充参数。
 *
 * @return
 * EN: The connection parameters.
 * CN: 创建的连接参数对象。
 */
+ (instancetype)paramWithUserId:(NSString *)userId
                       authCode:(nullable NSString *)authCode
                     extraParam:(nullable TSConnectExtraParam *)extraParam;

@end

NS_ASSUME_NONNULL_END
