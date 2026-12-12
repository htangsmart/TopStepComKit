//
//  TSFwComDataStorage.h
//  TopStepPersimwearKit
//
//  Created by 磐石 on 2025/3/7.
//

#import <Foundation/Foundation.h>

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSFwComDataStorage : NSObject<TSComDataStorageInterface>


//- (void)addConnectPeripheral:(TSPeripheral *)peripheral;

//- (void)removeConnectPeripheral:(TSPeripheral *)peripheral;

//- (NSArray<NSDictionary *> *)allPreConnectedPeripherals ;

//- (BOOL)is850H;

/** @brief Connection generation. @chinese 每次登记或清理连接时递增，同设备重连也会失效。 */
@property (atomic, assign, readonly) NSUInteger connectionGeneration;

@property (nonatomic,strong) TSBatteryModel * curBatteryModel;

@end

NS_ASSUME_NONNULL_END
