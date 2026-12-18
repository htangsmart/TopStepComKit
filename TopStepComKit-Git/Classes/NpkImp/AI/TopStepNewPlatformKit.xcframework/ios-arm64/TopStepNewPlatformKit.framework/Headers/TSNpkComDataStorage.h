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

@end

NS_ASSUME_NONNULL_END
