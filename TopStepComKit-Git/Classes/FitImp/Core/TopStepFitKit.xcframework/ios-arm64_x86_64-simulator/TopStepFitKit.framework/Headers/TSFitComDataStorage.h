//
//  TSFitComDataStorage.h
//  TopStepFitKit
//
//  Created by 磐石 on 2025/3/3.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

@interface TSFitComDataStorage : NSObject<TSComDataStorageInterface>

/** @brief Shared local template callback for device-initiated AI watch faces.
 *  @chinese 设备发起 AI 表盘时使用的共享本地模板回调。 */
@property (atomic, copy) TSDialTemplateResource * _Nullable (^ _Nullable aiWatchFaceTemplateProvider)(TSPeripheral *peripheral);

@end

NS_ASSUME_NONNULL_END
