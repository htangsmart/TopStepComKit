//
//  TopStepBudsKit.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/04/22.
//

#ifndef TopStepBudsKit_h
#define TopStepBudsKit_h

#import <Foundation/Foundation.h>

// 说明：本库为 TopStepComKit 与 AIBuds SDK 的桥接层。
// Description: Bridge layer between TopStepComKit and AIBuds SDK.
// 后续各能力模块的 umbrella import 在此处统一声明。

#import "TSBudsANC.h"
#import "TSBudsEqualizer.h"
#import "TSBudsWearDetection.h"
#import "TSBudsDeviceAudioRecord.h"
#import "TSBudsDeviceCapabilities.h"
#import "TSBudsWorkState.h"
#import "TSBudsWorkMode.h"
#import "TSBudsConfig.h"
#import "TSBudsUnit.h"
#import "TSBudsComKit.h"
#if __has_include(<TopStepBudsKit/TSBudsComKit+AI.h>)
#import <TopStepBudsKit/TSBudsComKit+AI.h>
#endif

#endif /* TopStepBudsKit_h */
