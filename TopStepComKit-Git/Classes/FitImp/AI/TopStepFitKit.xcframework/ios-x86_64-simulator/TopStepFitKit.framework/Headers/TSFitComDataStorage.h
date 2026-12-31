//
//  TSFitComDataStorage.h
//  TopStepFitKit
//
//  Created by 磐石 on 2025/3/3.
//

#import <Foundation/Foundation.h>
#import <TopStepInterfaceKit/TopStepInterfaceKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Share Fit device data, connection settings and AI watch face resources.
 * @chinese 管理 Fit 设备资料、连接配置和 AI 表盘共享资源。
 */
@interface TSFitComDataStorage : NSObject<TSComDataStorageInterface>

/**
 * @brief Shared local template callback for device-initiated AI watch faces.
 * @chinese 设备发起 AI 表盘时使用的共享本地模板回调。
 *
 * @discussion
 * [EN]: The callback receives the connected peripheral. Return a local template resource or nil to download the template.
 * [CN]: 回调接收当前连接的设备。返回本地模板资源，或返回 nil 以下载模板。
 */
@property (atomic, copy) TSDialTemplateResource * _Nullable (^ _Nullable aiWatchFaceTemplateProvider)(TSPeripheral *peripheral);

@end

NS_ASSUME_NONNULL_END
