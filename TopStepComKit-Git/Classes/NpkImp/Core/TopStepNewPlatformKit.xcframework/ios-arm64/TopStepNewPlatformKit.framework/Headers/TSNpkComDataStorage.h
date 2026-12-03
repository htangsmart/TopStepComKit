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

/**
 * @brief Timeout defaults from the last successful initialization.
 * @chinese 最近一次成功初始化的时限，两项一起读写。
 */
@property (atomic, assign) TSNpkConnectionTimeouts defaultConnectionTimeouts;

@end

NS_ASSUME_NONNULL_END
