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

@interface TSNpkComDataStorage : NSObject<TSComDataStorageInterface>
/** @brief Whether this provider still owns connection attempts. @chinese 平台切换后关闭旧平台的连接及重连入口。 */
@property (atomic, assign) BOOL linkProviderRetired;
/** @brief Revision of the installed options. @chinese 每次安装配置时递增，用来排除迟到的初始化结果。 */
@property (atomic, assign, readonly) NSUInteger configurationGeneration;

/**
 * @brief Timeout defaults from the last successful initialization.
 * @chinese 最近一次成功初始化的时限，两项一起读写。
 */
@property (atomic, assign) TSNpkConnectionTimeouts defaultConnectionTimeouts;

/**
 * @brief Local template callback shared by the dial API and device-initiated AI watch faces.
 * @chinese 表盘注册入口与设备发起的 AI 表盘共用的本地模板回调。
 */
@property (atomic, copy) TSDialTemplateResource * _Nullable (^ _Nullable aiWatchFaceTemplateProvider)(TSPeripheral *peripheral);

@end

NS_ASSUME_NONNULL_END
