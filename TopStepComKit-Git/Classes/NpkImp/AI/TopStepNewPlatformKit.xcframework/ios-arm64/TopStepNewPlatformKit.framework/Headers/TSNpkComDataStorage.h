//
//  TSNpkComDataStorage.h
//  TopStepNewPlatformKit
//
//  Created by 磐石 on 2025/7/25.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Connection and binding confirmation waits in whole seconds.
 * @chinese 本次建连和绑定确认使用的整秒数。
 */
typedef struct {
    NSInteger connectTimeout;
    NSInteger pairingConfirmationTimeout;
} TSNpkConnectionTimeouts;

/**
 * @brief Stores connection settings and shared state for NPK services.
 * @chinese 保存 NPK 平台的连接设置和业务共享状态。
 */
@interface TSNpkComDataStorage : NSObject<TSComDataStorageInterface>

/**
 * @brief Whether this provider has been retired and must stop connecting and reconnecting.
 * @chinese 平台切换后，旧平台是否已停止发起连接和重连。
 */
@property (atomic, assign) BOOL linkProviderRetired;

/**
 * @brief Configuration revision incremented on each update to identify stale initialization results.
 * @chinese 每次更新配置时递增的版本号，用于排除过期的初始化结果。
 */
@property (atomic, assign, readonly) NSUInteger configurationGeneration;

/**
 * @brief Timeout defaults from the last successful initialization.
 * @chinese 最近一次成功初始化的时限，两项一起读写。
 */
@property (atomic, assign) TSNpkConnectionTimeouts defaultConnectionTimeouts;

/**
 * @brief Local template callback shared by AI watch face requests from the watch and phone.
 * @chinese 手表与手机发起的 AI 表盘请求共用的本地模板回调。
 *
 * @discussion
 * [EN]: Receives the target watch and returns a template resource. Return nil to use the cloud template.
 * [CN]: 回调接收目标手表并返回模板资源，返回 nil 时使用云端模板。
 */
@property (atomic, copy) TSDialTemplateResource * _Nullable (^ _Nullable aiWatchFaceTemplateProvider)(TSPeripheral *peripheral);

@end

NS_ASSUME_NONNULL_END
