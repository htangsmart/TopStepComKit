//
//  TopStepComKit.h
//  TopStepComKit
//
//  Created by 磐石 on 2024/12/27.
//
//  文件说明:
//  TopStepComKit核心类，提供SDK的初始化、配置和所有功能接口的访问

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <TopStepToolKit/TSLogDelegate.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief TopStep SDK core class for smart device communication
 * @chinese TopStep SDK智能设备通信核心类
 *
 * @discussion
 * [EN]: Core class of TopStep SDK that provides comprehensive functionality for smart device communication,
 *       including Bluetooth connection, data synchronization, and various device features.
 * [CN]: TopStep SDK的核心类，提供智能设备通信的完整功能，
 *       包括蓝牙连接、数据同步和各种设备功能。
 *
 * @note
 * [EN]: This class follows the singleton pattern and should be accessed via sharedInstance.
 * [CN]: 此类遵循单例模式，应通过sharedInstance方法访问。
 */
@interface TopStepComKit : NSObject<NSCopying, NSMutableCopying, TSKitBaseInterface, TSComKitInterface, TSDeviceAIConnectionProviding>

#pragma mark - Singleton Instance

/**
 * @brief Get the shared instance of TopStepComKit
 * @chinese 获取TopStepComKit的共享实例
 *
 * @return
 * [EN]: The singleton instance of TopStepComKit
 * [CN]: TopStepComKit的单例实例
 */
+ (instancetype)sharedInstance;

#pragma mark - Core Properties

/**
 * @brief Receives SDK logs on a serial background queue. Defaults to nil.
 * @chinese 在专用后台串行队列接收 SDK 日志，默认值为 nil。
 * @discussion
 * [EN]: The app retains the recipient and may register it before initialization.
 *       With logging enabled, an implemented callback receives all qualifying
 *       messages exclusively. Clearing the delegate restores built-in output.
 * [CN]: App 持有接收对象，可在初始化前注册。开启日志后，达到最低级别的日志仅交付给
 *       实现回调的代理。移除代理后恢复内置输出。关闭日志会停止交付。
 * @note
 * [EN]: Replacing or clearing the recipient cancels pending deliveries to it.
 *       A delivery already in progress may finish.
 * [CN]: 更换代理或置 nil 会取消原代理的待交付日志，已开始的调用可执行完毕。
 */
@property (nonatomic, weak, nullable) id<TSLogDelegate> logDelegate;

/**
 * @brief SDK configuration options
 * @chinese SDK配置选项
 *
 * @discussion
 * [EN]: Contains all configuration parameters for SDK initialization.
 * [CN]: 包含SDK初始化的所有配置参数。
 *
 * @note
 * [EN]: Must be set before using any SDK features.
 * [CN]: 必须在使用任何SDK功能前设置。
 */
@property (nonatomic, strong, readonly) TSKitConfigOptions * _Nullable kitOption;

/**
 * @brief Currently connected peripheral device
 * @chinese 当前连接的外设设备
 *
 * @discussion
 * [EN]: Represents the currently connected Bluetooth device and its information.
 * [CN]: 表示当前连接的蓝牙设备及其信息。
 */
@property (nonatomic, strong, readonly) TSPeripheral * _Nullable connectedPeripheral;

#pragma mark - System Management Interfaces

/**
 * @brief Bluetooth connection interface
 * @chinese 蓝牙连接接口
 *
 * @discussion
 * [EN]: Manages Bluetooth device scanning, connection and communication.
 * [CN]: 管理蓝牙设备扫描、连接和通信。
 */
@property (nonatomic, strong, readonly) id<TSBleConnectInterface> _Nullable bleConnector;

#pragma mark - Device Feature Interfaces

/**
 * @brief Device finding interface
 * @chinese 设备查找接口
 *
 * @discussion
 * [EN]: Provides methods for finding and alerting connected devices.
 * [CN]: 提供查找和提醒已连接设备的方法。
 */
@property (nonatomic, strong, readonly) id<TSPeripheralFindInterface> _Nullable peripheralFind;

/**
 * @brief Camera control interface
 * @chinese 相机控制接口
 *
 * @discussion
 * [EN]: Controls the phone camera from the device. Video recording support and preview streaming
 *       are queried independently; zoom range synchronization uses the active phone lens.
 * [CN]: 通过设备遥控手机相机；录像与预览分别查询支持情况，变焦范围同步使用手机当前镜头。
 *
 * @note
 * [EN]: Individual actions and range synchronization depend on the current provider contract.
 * [CN]: 具体动作与范围同步以当前平台协议支持情况为准。
 */
@property (nonatomic, strong, readonly) id<TSCameraInterface> _Nullable camera;

/**
 * @brief Contact management interface
 * @chinese 联系人管理接口
 *
 * @discussion
 * EN: Manages device contacts and phonebook.
 * CN: 管理设备联系人和电话簿。
 */
@property (nonatomic, strong, readonly) id<TSContactInterface> _Nullable contact;

/**
 * @brief Alarm clock management interface
 * @chinese 闹钟管理接口
 *
 * @discussion
 * EN: Manages device alarm settings.
 * CN: 管理设备闹钟设置。
 */
@property (nonatomic, strong, readonly) id<TSAlarmClockInterface> _Nullable alarmClock;

/**
 * @brief Smart glasses interface
 * @chinese 智能眼镜接口
 *
 * @discussion
 * [EN]: Provides methods for controlling and querying smart glasses features, including video preview, recording, photo capture, and storage management.
 * [CN]: 提供智能眼镜功能的控制和查询方法，包括视频预览、录音、拍照和存储管理等。
 */
@property (nonatomic, strong, readonly) id<TSGlassesInterface> _Nullable glasses;

#pragma mark - Settings & Preferences

/**
 * @brief Language management interface
 * @chinese 语言管理接口
 *
 * @discussion
 * EN: Manages device language settings.
 * CN: 管理设备语言设置。
 */
@property (nonatomic, strong, readonly) id<TSLanguageInterface> _Nullable language;

/**
 * @brief User information management interface
 * @chinese 用户信息管理接口
 *
 * @discussion
 * EN: Manages user profile and settings.
 * CN: 管理用户档案和设置。
 */
@property (nonatomic, strong, readonly) id<TSUserInfoInterface> _Nullable userInfo;

/**
 * @brief Message management interface
 * @chinese 消息管理接口
 *
 * @discussion
 * EN: Manages device notifications and messages.
 * CN: 管理设备通知和消息。
 */
@property (nonatomic, strong, readonly) id<TSMessageInterface> _Nullable message;

/**
 * @brief Firmware upgrade interface
 * @chinese 固件升级接口
 *
 * @discussion
 * EN: Manages firmware upgrade.
 * CN: 管理固件升级。
 */
@property (nonatomic, strong, readonly) id<TSFirmwareUpgradeInterface> _Nullable firmwareUpgrade;

/**
 * @brief Weather information interface
 * @chinese 天气信息接口
 *
 * @discussion
 * EN: Manages weather data synchronization.
 * CN: 管理天气数据同步。
 */
@property (nonatomic, strong, readonly) id<TSWeatherInterface> _Nullable weather;

/**
 * @brief Watch face management interface
 * @chinese 表盘管理接口
 *
 * @discussion
 * EN: Manages device watch faces.
 * CN: 管理设备表盘。
 */
@property (nonatomic, strong, readonly) id<TSPeripheralDialInterface> _Nullable dial;

/**
 * @brief Access to realtime danmaku operations for the current device.
 * @chinese 当前设备的实时弹幕操作入口。
 *
 * @discussion
 * [EN]: Append items, fetch the full list, delete by its original index or clear by scope.
 *       A device page entry event signals when to refresh. Set the shared color through ugreen.
 * [CN]: 支持追加、查询完整列表、按原始索引单删和按范围清除。
 *       收到设备进入弹幕页的通知后可主动刷新列表。全局颜色通过 ugreen 配置。
 *
 * @note
 * [EN]: The entry may be nil. Check isSupport before requesting an operation.
 * [CN]: 入口可能为 nil。调用前先确认入口存在且 isSupport 为 YES。
 */
@property (nonatomic, strong, readonly) id<TSRealtimeDanMuInterface> _Nullable realtimeDanMu;

/**
 * @brief Workout interface
 * @chinese 运动功能接口
 *
 * @discussion
 * EN: Manages workout capabilities on the connected device.
 * CN: 管理当前连接设备的运动能力。
 */
@property (nonatomic, strong, readonly) id<TSWorkoutInterface> _Nullable workout;

/**
 * @brief Public game installation interface.
 * @chinese 公版游戏推送接口。
 */
@property (nonatomic, strong, readonly, nullable) id<TSGamePushInterface> gamePush;

/**
 * @brief Companion workout interface
 * @chinese 互联运动接口
 *
 * @discussion
 * EN: Controls realtime workout sessions shared by the App and connected device.
 * CN: 管理 App 与当前连接设备共享的实时运动会话。
 */
@property (nonatomic, strong, readonly) id<TSCompanionWorkoutInterface> _Nullable companionWorkout;

/**
 * @brief Remote control interface
 * @chinese 远程控制接口
 *
 * @discussion
 * EN: Controls remote device operations.
 * CN: 控制远程设备操作。
 */
@property (nonatomic, strong, readonly) id<TSRemoteControlInterface> _Nullable remoteControl;

/**
 * @brief Unit management interface
 * @chinese 单位管理接口
 *
 * @discussion
 * EN: Manages measurement unit settings.
 * CN: 管理计量单位设置。
 */
@property (nonatomic, strong, readonly) id<TSUnitInterface> _Nullable unit;

/**
 * @brief Settings management interface
 * @chinese 设置管理接口
 *
 * @discussion
 * EN: Manages device general settings.
 * CN: 管理设备通用设置。
 */
@property (nonatomic, strong, readonly) id<TSSettingInterface> _Nullable setting;

/**
 * @brief Battery management interface
 * @chinese 电池管理接口
 *
 * @discussion
 * EN: Manages device battery information.
 * CN: 管理设备电池信息。
 */
@property (nonatomic, strong, readonly) id<TSBatteryInterface> _Nullable battery;

/**
 * @brief Time management interface
 * @chinese 时间管理接口
 *
 * @discussion
 * EN: Manages device time settings.
 * CN: 管理设备时间设置。
 */
@property (nonatomic, strong, readonly) id<TSTimeInterface> _Nullable time;

/**
 * @brief Reminder management interface
 * @chinese 提醒管理接口
 *
 * @discussion
 * EN: Manages device reminders.
 * CN: 管理设备提醒。
 */
@property (nonatomic, strong, readonly) id<TSRemindersInterface> _Nullable reminder;

/**
 * @brief Data synchronization interface
 * @chinese 数据同步接口
 *
 * @discussion
 * EN: Manages health data synchronization.
 * CN: 管理健康数据同步。
 */
@property (nonatomic, strong, readonly) id<TSDataSyncInterface> _Nullable dataSync;

/**
 * @brief Auto monitor management interface
 * @chinese 自动监测管理接口
 *
 * @discussion
 * EN: Manages automatic monitoring configurations for heart rate, blood pressure,
 *     blood oxygen, stress, and temperature.
 * CN: 管理心率、血压、血氧、压力和体温的自动监测配置。
 */
@property (nonatomic, strong, readonly) id<TSAutoMonitorInterface> _Nullable autoMonitor;

/**
 * @brief Heart rate measurement and monitoring interface
 * @chinese 心率测量和监测接口
 *
 * @discussion
 * [EN]: Provides methods for heart rate measurement, monitoring, and data synchronization.
 * Includes functionality for both real-time measurements and historical data analysis.
 * [CN]: 提供心率测量、监测和数据同步的方法。
 * 包括实时测量和历史数据分析的功能。
 */
@property (nonatomic, strong, readonly) id<TSHeartRateInterface> _Nullable heartRate;

/**
 * @brief Blood oxygen measurement and monitoring interface
 * @chinese 血氧测量和监测接口
 *
 * @discussion
 * [EN]: Provides methods for blood oxygen (SpO2) measurement, monitoring, and data synchronization.
 * Blood oxygen saturation is an important vital sign indicating how well oxygen is being transported throughout the body.
 * [CN]: 提供血氧(SpO2)测量、监测和数据同步的方法。
 * 血氧饱和度是一个重要的生命体征，表示氧气在体内运输的效率。
 */
@property (nonatomic, strong, readonly) id<TSBloodOxygenInterface> _Nullable bloodOxygen;

/**
 * @brief Blood pressure measurement and monitoring interface
 * @chinese 血压测量和监测接口
 *
 * @discussion
 * [EN]: Provides methods for blood pressure measurement, monitoring, and data synchronization.
 * Includes both systolic and diastolic pressure measurements, which are key indicators of cardiovascular health.
 * [CN]: 提供血压测量、监测和数据同步的方法。
 * 包括收缩压和舒张压测量，这是心血管健康的关键指标。
 */
@property (nonatomic, strong, readonly) id<TSBloodPressureInterface> _Nullable bloodPressure;

/**
 * @brief Stress level measurement and monitoring interface
 * @chinese 压力水平测量和监测接口
 *
 * @discussion
 * [EN]: Provides methods for stress level measurement, monitoring, and data synchronization.
 * Stress levels are typically derived from heart rate variability and other physiological indicators.
 * [CN]: 提供压力水平测量、监测和数据同步的方法。
 * 压力水平通常从心率变异性和其他生理指标中推导。
 */
@property (nonatomic, strong, readonly) id<TSStressInterface> _Nullable stress;

/**
 * @brief Heart rate variability (HRV) monitoring interface
 * @chinese 心率变异性（HRV）监测接口
 *
 * @discussion
 * [EN]: Provides methods for HRV automatic monitoring configuration and
 *       historical data synchronization. HRV reflects autonomic nervous system
 *       balance and is widely used as a recovery and stress indicator.
 * [CN]: 提供 HRV 自动监测配置和历史数据同步的方法。HRV 反映自主神经系统的
 *       平衡状态，被广泛用作恢复程度和压力的指标。
 */
@property (nonatomic, strong, readonly) id<TSHeartRateVarInterface> _Nullable heartRateVar;

/**
 * @brief Body temperature measurement and monitoring interface
 * @chinese 体温测量和监测接口
 *
 * @discussion
 * [EN]: Provides methods for body temperature measurement, monitoring, and data synchronization.
 * Temperature monitoring can help detect fever and other health conditions.
 * [CN]: 提供体温测量、监测和数据同步的方法。
 * 体温监测可以帮助检测发热和其他健康状况。
 */
@property (nonatomic, strong, readonly) id<TSTemperatureInterface> _Nullable temperature;

/**
 * @brief Electrocardiogram (ECG) measurement and analysis interface
 * @chinese 心电图(ECG)测量和分析接口
 *
 * @discussion
 * [EN]: Provides methods for ECG measurement, analysis, and data synchronization.
 * ECG data can help detect various heart conditions and arrhythmias.
 * [CN]: 提供心电图测量、分析和数据同步的方法。
 * 心电图数据可以帮助检测各种心脏状况和心律不齐。
 */
@property (nonatomic, strong, readonly) id<TSElectrocardioInterface> _Nullable electrocardio;

/**
 * @brief Sleep tracking and analysis interface
 * @chinese 睡眠跟踪和分析接口
 *
 * @discussion
 * [EN]: Provides methods for sleep tracking, analysis, and data synchronization.
 * Includes sleep stages, duration, and quality metrics to assess overall sleep health.
 * [CN]: 提供睡眠跟踪、分析和数据同步的方法。
 * 包括睡眠阶段、时长和质量指标，用于评估整体睡眠健康。
 */
@property (nonatomic, strong, readonly) id<TSSleepInterface> _Nullable sleep;

/**
 * @brief Sports and workout tracking interface
 * @chinese 运动和锻炼跟踪接口
 *
 * @discussion
 * [EN]: Provides methods for tracking various sports activities, workouts, and exercise data.
 * Includes real-time metrics and historical performance analysis.
 * [CN]: 提供跟踪各种运动活动、锻炼和运动数据的方法。
 * 包括实时指标和历史表现分析。
 */
@property (nonatomic, strong, readonly) id<TSSportInterface> _Nullable sport;

/**
 * @brief Daily activity tracking and management interface
 * @chinese 每日活动跟踪和管理接口
 *
 * @discussion
 * [EN]: Provides methods for tracking daily activities like steps, distance, calories, and active minutes.
 * Also manages activity goals and provides progress tracking.
 * [CN]: 提供跟踪每日活动的方法，如步数、距离、卡路里和活动分钟数。
 * 还管理活动目标并提供进度跟踪。
 */
@property (nonatomic, strong, readonly) id<TSDailyActivityInterface> _Nullable dailyActivity;

/**
 * @brief Electronic card bag interface
 * @chinese 电子卡包接口
 *
 * @discussion
 * [EN]: Provides methods for managing electronic cards, including wallet cards and business cards.
 * [CN]: 提供管理电子卡片的方法，包括钱包卡片和名片。
 */
@property (nonatomic, strong, readonly) id<TSECardBagInterface> _Nullable eCardBag;

/**
 * @brief World clock management interface
 * @chinese 世界时钟管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing world clocks, including setting, querying, and deleting world clock data.
 * [CN]: 提供管理世界时钟的方法，包括设置、查询和删除世界时钟数据。
 */
@property (nonatomic, strong, readonly) id<TSWorldClockInterface> _Nullable worldClock;

/**
 * @brief Female health management interface
 * @chinese 女性健康管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing female health settings, including fetching and pushing female health configuration,
 *       and monitoring configuration changes.
 * [CN]: 提供管理女性健康设置的方法，包括获取和推送女性健康配置、监听配置变化。
 */
@property (nonatomic, strong, readonly) id<TSFemaleHealthInterface> _Nullable femaleHealth;

/**
 * @brief Prayer management interface
 * @chinese 祈祷管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing prayer settings, including getting and setting prayer configuration,
 *       setting prayer times, and monitoring prayer configuration changes.
 * [CN]: 提供管理祈祷设置的方法，包括获取和设置祈祷配置、设置祈祷时间、监听祈祷配置变化。
 */
@property (nonatomic, strong, readonly) id<TSPrayersInterface> _Nullable prayer;

/**
 * @brief Peripheral log management interface
 * @chinese 外设日志管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing peripheral device logs, including fetching log lists,
 *       fetching individual logs, and deleting logs from the device.
 * [CN]: 提供管理外设设备日志的方法，包括获取日志列表、获取单个日志、从设备删除日志。
 */
@property (nonatomic, strong, readonly) id<TSPeripheralLogInterface> _Nullable peripheralLog;

/**
 * @brief Device media file management interface
 * @chinese 设备媒体文件管理接口
 *
 * @discussion
 * [EN]: Provides typed device media file listing, download, deletion, and list invalidation observation.
 * [CN]: 提供按类型管理设备媒体文件的列表、下载、删除和列表失效监听能力。
 */
@property (nonatomic, strong, readonly) id<TSMediaFileInterface> _Nullable mediaFile;

/**
 * @brief Music management interface
 * @chinese 音乐管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing music on the watch device, including fetching music list,
 *       pushing music to device, deleting music from device, and canceling music push operations.
 * [CN]: 提供管理手表设备音乐的方法，包括获取音乐列表、向设备推送音乐、从设备删除音乐、取消音乐推送操作。
 */
@property (nonatomic, strong, readonly) id<TSMusicInterface> _Nullable music;

/**
 * @brief Offline map management interface
 * @chinese 离线地图管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing offline maps on the watch device, including fetching the offline
 *       map list, deleting a map by name, downloading a map package by region, pushing a map package to
 *       the device, and downloading-and-pushing a map in one step.
 * [CN]: 提供管理手表设备离线地图的方法，包括获取离线地图列表、按名称删除地图、按区域下载地图包、
 *       向设备推送地图包、以及一步完成下载并推送地图。
 */
@property (nonatomic, strong, readonly) id<TSOfflineMapsInterface> _Nullable offlineMap;

/**
 * @brief EPO(GNSS ephemeris) management interface
 * @chinese EPO(GNSS 星历) 管理接口
 *
 * @discussion
 * [EN]: Provides methods for updating the device EPO ephemeris to speed up GPS positioning, including
 *       capability check, updating EPO from various sources(built-in/custom server, self-provided
 *       files/bin), canceling an in-progress update, and querying/clearing device EPO info.
 * [CN]: 提供更新设备 EPO 星历以加速 GPS 定位的方法，包括能力检查、从多种来源(内置/自定义服务器、
 *       自备文件/bin)更新 EPO、取消进行中的更新、以及查询/清除设备 EPO 信息。
 */
@property (nonatomic, strong, readonly) id<TSEpoInterface> _Nullable epo;

/**
 * @brief Application store management interface
 * @chinese 应用商店管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing applications on the watch device, including fetching installed applications,
 *       checking if an application is installed, and monitoring application list changes.
 * [CN]: 提供管理手表设备应用的方法，包括获取已安装应用列表、检查应用是否已安装、监听应用列表变化。
 */
@property (nonatomic, strong, readonly) id<TSAppStoreInterface> _Nullable appStore;

/**
 * @brief Device AI bridge of the initialized platform
 * @chinese 当前已初始化平台提供的设备 AI 桥
 *
 * @discussion
 * [EN]: The same connection exposes the same bridge through the platform's /AI product.
 * [CN]: 对同一平台实例的同一次连接，此属性与直接集成该平台 /AI 时取得的桥指向同一对象。
 *
 * @note
 * [EN]: May be nil during initialization or switching, or when /AI is unavailable.
 *       Obtain the bridge again when a new connection becomes ready.
 * [CN]: 初始化或切换期间、平台未提供 /AI 时可为空。新连接就绪后应重新取桥。
 */
@property (nonatomic, strong, readonly, nullable) id<TSAIBridgeInterface> aiBridge;

/**
 * @brief AI device management interface
 * @chinese AI设备管理接口
 *
 * @discussion
 * [EN]: Provides device-side AI controls and status management. Context-bound AI business capabilities
 *       are accessed through `[TSAIKit sharedInstance].activeContext` in TopStepAIKit.
 * [CN]: 提供设备侧 AI 控制与状态管理。绑定 Context 的 AI 业务能力请通过 TopStepAIKit 的
 *       `[TSAIKit sharedInstance].activeContext` 访问。
 */
@property (nonatomic, strong, readonly) id<TSAIManagerInterface> _Nullable aiDeviceManager;

/**
 * @brief AI daily health guidance interface
 * @chinese AI每日健康引导接口
 *
 * @discussion
 * [EN]: Generates daily lifestyle guidance from device health models. Other context-bound AI business
 *       capabilities are accessed through `[TSAIKit sharedInstance].activeContext` in TopStepAIKit.
 * [CN]: 基于设备健康模型生成每日健康建议。其他绑定 Context 的 AI 业务能力请通过 TopStepAIKit 的
 *       `[TSAIKit sharedInstance].activeContext` 访问。
 */
@property (nonatomic, strong, readonly) id<TSAIDailyGuidanceInterface> _Nullable aiDailyGuidance;

/**
 * @brief Request transfer management interface
 * @chinese 请求传输管理接口
 *
 * @discussion
 * [EN]: Provides methods for managing request and response transfers between the app and device,
 *       including registering request listeners and responding to requests.
 * [CN]: 提供管理应用与设备之间请求和响应传输的方法，包括注册请求监听和响应请求。
 */
@property (nonatomic, strong, readonly) id<TSRequestTransferInterface> _Nullable requestTransfer;

/**
 * @brief Peripheral lock management interface (screen lock & game lock).
 * @chinese 外设锁管理接口（屏幕锁与游戏锁）
 *
 * @discussion
 * [EN]: Provides methods for device screen lock and game lock: query/set screen lock (TSScreenLockModel),
 *       query/set game lock (TSGameLockModel). Use isSupportScreenLock / isSupportGameLock to check support.
 * [CN]: 提供设备屏幕锁与游戏锁的查询与设置：屏幕锁使用 TSScreenLockModel，游戏锁使用 TSGameLockModel；
 *       可通过 isSupportScreenLock / isSupportGameLock 检查是否支持。
 */
@property (nonatomic, strong, readonly) id<TSPeripheralLockInterface> _Nullable peripheralLock;

/**
 * @brief Huashengda customer-specific features interface
 * @chinese 华盛达客户定制能力接口
 *
 * @discussion
 * [EN]: ICE labels, parental mode (basic, FitCloud) / parental control (advanced, NPK), classroom mode,
 *       task & reward, habits, usage statistics, game records and ranking trends. Implemented by the NPK
 *       (new platform) and FitCloud SDKs; other SDK types report every feature as unsupported.
 *       Check the per-feature isSupportXxx methods before use (NPK: device ability bits 28–34;
 *       FitCloud: firmware flags). Alarm type (bit 27) is a public feature: see alarmClock.isSupportAlarmType.
 * [CN]: ICE 标签、家长模式（基础版 FitCloud / 进阶版 NPK）、课堂模式、任务&奖励、习惯、使用统计、游戏记录与排名趋势。
 *       由 NPK（新平台）与 FitCloud 实现，其他 SDK 类型各能力均返回不支持；使用前请检查各能力的 isSupportXxx
 *       （NPK：设备能力位 28–34；FitCloud：固件标志位）。闹钟类型（bit27）为公版能力，见 alarmClock.isSupportAlarmType。
 */
@property (nonatomic, strong, readonly) id<TSHuashengdaInterface> _Nullable huashengda;

/**
 * @brief Access to UGREEN features, including the shared danmaku color.
 * @chinese 绿联功能入口，可用于读写实时弹幕的全局颜色。
 *
 * @discussion
 * [EN]: Use fetchConfig: to read the latest UGREEN settings. To change the shared color,
 *       edit only danMuColorIndex and write the full configuration with setConfig:completion:.
 * [CN]: 先调用 fetchConfig: 获取最新的绿联定制配置。更改全局颜色时仅修改 danMuColorIndex，
 *       保留桌搭模式、按键三击功能、常亮页面和播放器主题，再调用 setConfig:completion: 整包写入。
 *
 * @note
 * [EN]: The entry may be nil. Check isSupportConfig before reading or writing settings.
 * [CN]: 入口可能为 nil。读写配置前先确认入口存在且 isSupportConfig 为 YES。
 */
@property (nonatomic, strong, readonly) id<TSUgreenInterface> _Nullable ugreen;

#pragma mark - Buds (TWS Earbuds) Interfaces

/**
 * @brief Active Noise Cancellation (ANC) interface
 * @chinese 主动降噪(ANC)接口
 *
 * @discussion
 * [EN]: Provides methods for managing active noise cancellation modes on TWS earbuds.
 * [CN]: 提供管理 TWS 耳机主动降噪模式的方法。
 */
@property (nonatomic, strong, readonly) id<TSANCInterface> _Nullable anc;

/**
 * @brief Equalizer (EQ) interface
 * @chinese 均衡器(EQ)接口
 *
 * @discussion
 * [EN]: Provides methods for managing equalizer presets and custom EQ settings on TWS earbuds.
 * [CN]: 提供管理 TWS 耳机均衡器预设与自定义 EQ 设置的方法。
 */
@property (nonatomic, strong, readonly) id<TSEqualizerInterface> _Nullable equalizer;

/**
 * @brief Storage management interface
 * @chinese 存储管理接口
 *
 * @discussion
 * [EN]: Provides methods for querying and managing storage space on TWS earbuds.
 * [CN]: 提供查询与管理 TWS 耳机存储空间的方法。
 */
@property (nonatomic, strong, readonly) id<TSStorageInterface> _Nullable storage;

/**
 * @brief Video recording interface
 * @chinese 视频录制接口
 *
 * @discussion
 * [EN]: Provides methods for managing video recording features on TWS earbuds / camera-enabled devices.
 * [CN]: 提供管理 TWS 耳机或带摄像头设备视频录制功能的方法。
 */
@property (nonatomic, strong, readonly) id<TSVideoRecordInterface> _Nullable videoRecord;

/**
 * @brief Ordinary device audio recording interface for the Buds provider.
 * @chinese Buds Provider 的普通设备录音接口。
 *
 * @discussion
 * [EN]: Records audio on the device independently of AI recording.
 * [CN]: 在设备端保存普通录音，与 AI 录音独立。
 *
 * @note
 * [EN]: Nil for other providers; check isSupport after the device is ready.
 * [CN]: 其他 Provider 返回 nil；设备就绪后通过 isSupport 检查能力。
 */
@property (nonatomic, strong, readonly, nullable) id<TSDeviceAudioRecordInterface> deviceAudioRecord;

/**
 * @brief Full device work-state observation for Buds.
 * @chinese Buds 的完整设备工作状态能力。
 * @discussion
 * [EN]: Supplies connection-scoped observations independently of AI sessions.
 * [CN]: 提供属于当前连接的状态观测，独立于 AI 会话。
 * @note
 * [EN]: Nil outside Buds; query refresh support separately from cached reads.
 * [CN]: 非 Buds 返回 nil；主动刷新能力与缓存读取分别判断。
 */
@property (nonatomic, strong, readonly, nullable) id<TSWorkStateInterface> workState;

/**
 * @brief Audio work-mode control for directly connected Buds devices.
 * @chinese Buds 直连设备的音频工作模式控制。
 *
 * @discussion
 * [EN]: Reads, sets and observes normal/game mode independently of AI sessions.
 * [CN]: 独立于 AI 会话读取、设置和监听普通/游戏模式。
 *
 * @note
 * [EN]: Nil outside Buds; cached Unknown does not imply unsupported capability.
 * [CN]: 非 Buds 返回 nil；缓存模式未知不表示能力不支持。
 */
@property (nonatomic, strong, readonly, nullable) id<TSWorkModeInterface> workMode;

/**
 * @brief Buds device-family configuration entry.
 * @chinese Buds 设备族配置入口。
 *
 * @discussion
 * [EN]: Aggregates physical mappings and supported camera configuration; work mode has its own entry.
 * [CN]: 聚合物理操作映射及可用的相机配置，各项能力独立判断；工作模式使用独立入口。
 *
 * @note
 * [EN]: Nil outside Buds. Uses the Provider instance pool; reacquire after clear or device changes.
 * [CN]: 非 Buds 返回 nil；由 Provider 实例池管理，清理或切换设备后须重新获取。
 */
@property (nonatomic, strong, readonly, nullable) id<TSBudsConfigInterface> budsConfig;

/**
 * @brief Volume control interface
 * @chinese 音量控制接口
 *
 * @discussion
 * [EN]: Provides methods for querying and adjusting volume on TWS earbuds.
 * [CN]: 提供查询与调节 TWS 耳机音量的方法。
 */
@property (nonatomic, strong, readonly) id<TSVolumeInterface> _Nullable volume;

/**
 * @brief Wear detection interface
 * @chinese 佩戴检测接口
 *
 * @discussion
 * [EN]: Provides methods for managing in-ear wear detection on TWS earbuds.
 * [CN]: 提供管理 TWS 耳机入耳佩戴检测的方法。
 */
@property (nonatomic, strong, readonly) id<TSWearDetectionInterface> _Nullable wearDetection;



#pragma mark - Initialization Methods

/**
 * @brief Initialize SDK with configuration options
 * @chinese 使用配置选项初始化SDK
 *
 * @param options
 * [EN]: Configuration options for SDK initialization, cannot be nil
 * [CN]: SDK初始化的配置选项，不能为空
 *
 * @param completion
 * [EN]: Completion callback with success status and error information, cannot be nil
 * [CN]: 完成回调，包含成功状态和错误信息，不能为空
 *
 * @discussion
 * [EN]: This method must be called before using any SDK features.
 *       It will validate the license and setup all necessary components.
 * [CN]: 必须在使用任何SDK功能前调用此方法。
 *       它将验证证书并设置所有必要的组件。
 */
- (void)initSDKWithConfigOptions:(TSKitConfigOptions *)options
                      completion:(TSCompletionBlock)completion;

@end

NS_ASSUME_NONNULL_END
