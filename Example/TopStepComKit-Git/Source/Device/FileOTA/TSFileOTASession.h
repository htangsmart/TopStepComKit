//  TSFileOTASession.h

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// @brief Main-thread update with the session as object. @chinese 主线程通知，通知对象为升级会话。
FOUNDATION_EXPORT NSNotificationName const TSFileOTASessionDidChangeNotification;

/// @brief Firmware workflow stage. @chinese 固件升级阶段。
typedef NS_ENUM(NSInteger, TSFileOTAPhase) {
    TSFileOTAPhaseIdle,
    TSFileOTAPhaseReady,
    TSFileOTAPhaseChecking,
    TSFileOTAPhaseTransferring,
    TSFileOTAPhaseWaiting,
    TSFileOTAPhaseReconnecting,
    TSFileOTAPhaseCancelling,
    TSFileOTAPhaseSuccess,
    TSFileOTAPhaseFailed,
    TSFileOTAPhaseCancelled,
    TSFileOTAPhaseBusy,
    TSFileOTAPhaseLowBattery,
    TSFileOTAPhaseInvalidFile,
};

/// @brief Main-thread owner of one in-process OTA task. @chinese 主线程管理的进程内唯一固件升级会话。
@interface TSFileOTASession : NSObject

/// @brief Access the shared session. @chinese 获取共享会话。
/// @return Shared session / 共享会话
+ (instancetype)sharedInstance;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/// @brief Current stage. @chinese 当前阶段。
@property (nonatomic, assign, readonly) TSFileOTAPhase phase;
/// @brief Task identifier. @chinese 任务序号，用于丢弃过期操作。
@property (nonatomic, assign, readonly) NSUInteger generation;
/// @brief Percentage, or -1 if unknown. @chinese 传输百分比，未知时为 -1。
@property (nonatomic, assign, readonly) NSInteger progress;
/// @brief Whether the SDK is processing this task. @chinese 当前任务是否正在执行。
@property (nonatomic, assign, readonly) BOOL isActive;
/// @brief Whether the result awaits acknowledgement. @chinese 是否有待确认的结果。
@property (nonatomic, assign, readonly) BOOL isTerminal;
/// @brief Whether to display the task in the menu. @chinese 列表是否展示任务。
@property (nonatomic, assign, readonly) BOOL hasMenuStatus;
/// @brief Whether cancellation can be requested. @chinese 当前是否允许请求取消。
@property (nonatomic, assign, readonly) BOOL canCancel;
/// @brief Whether the target is ready. @chinese 目标设备是否已连接就绪。
@property (nonatomic, assign, readonly) BOOL isConnected;
/// @brief Localized phase label. @chinese 阶段名称。
@property (nonatomic, copy, readonly) NSString *statusTitle;
/// @brief Last SDK error message. @chinese 最近一次错误说明。
@property (nonatomic, copy, readonly, nullable) NSString *failureReason;
/// @brief Whether the device declined cancellation. @chinese 设备是否拒绝了取消请求。
@property (nonatomic, assign, readonly) BOOL cancellationDeclined;
/// @brief Whether this is a manual recheck. @chinese 是否只检查、等待手动开始。
@property (nonatomic, assign, readonly) BOOL rechecking;
/// @brief Whether the SDK reconnects during this transfer. @chinese 本次传输是否由 SDK 管理回连。
@property (nonatomic, assign, readonly) BOOL managesReconnect;
/// @brief Selected local file. @chinese 已导入的本地固件文件。
@property (nonatomic, copy, readonly, nullable) NSURL *fileURL;
/// @brief Human-readable file size. @chinese 格式化后的文件大小。
@property (nonatomic, copy, readonly, nullable) NSString *fileSize;
/// @brief Target device name. @chinese 目标设备名称。
@property (nonatomic, copy, readonly, nullable) NSString *deviceName;
/// @brief Version before upgrade. @chinese 升级前版本。
@property (nonatomic, copy, readonly, nullable) NSString *currentVersion;
/// @brief Verified new device version. @chinese 已确认的设备新版本。
@property (nonatomic, copy, readonly, nullable) NSString *confirmedVersion;
/// @brief Last known battery percentage. @chinese 最近一次读取的电量百分比。
@property (nonatomic, strong, readonly, nullable) NSNumber *batteryPercentage;

/// @brief Refresh device details when idle. @chinese 空闲时刷新设备信息。
- (void)refreshDevice;
/// @brief Validate an imported file without starting OTA. @chinese 仅校验导入文件，等待用户开始。
/// @param fileURL Imported file / 已导入的文件
- (void)selectFileURL:(NSURL *)fileURL;
/// @brief Check conditions and start or retry. @chinese 检查条件后开始或重试升级。
- (void)start;
/// @brief Check again without auto-starting. @chinese 仅重新检查，不自动发起升级。
- (void)recheck;
/// @brief Request cancellation. @chinese 向设备请求取消。
- (void)cancel;
/// @brief Dismiss a finished task or draft. @chinese 确认结果或清理草稿。
- (void)acknowledge;

@end

NS_ASSUME_NONNULL_END
