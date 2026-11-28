//
//  TSBudsKitBase.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/24.
//

#import <Foundation/Foundation.h>
#import <TopStepToolKit/TopStepToolKit.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import "TSBudsComDataStorage.h"

#import <AIBuds/AIBuds.h>
#import <AIBudsLog/AIBudsLog.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

@import ABMate;

NS_ASSUME_NONNULL_BEGIN

@interface TSBudsKitBase : NSObject<TSKitBaseInterface>

- (BOOL)checkBluetoothAvailability;

@end

NS_ASSUME_NONNULL_END
