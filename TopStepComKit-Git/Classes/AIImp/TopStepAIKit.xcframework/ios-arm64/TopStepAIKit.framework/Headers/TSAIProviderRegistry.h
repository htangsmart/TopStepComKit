//
//  TSAIProviderRegistry.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>

#import "TSAIContextDefines.h"
#import "TSAIProvider.h"

NS_ASSUME_NONNULL_BEGIN

@class TSAIContextConfiguration;

/**
 * @brief AI service requested by a connected device
 * @chinese 已连接设备请求的 AI 服务方案
 */
typedef NS_ENUM(NSInteger, TSAIDeviceServiceVendor) {
    TSAIDeviceServiceVendorUnknown = 0,
    TSAIDeviceServiceVendorStarBurst,
    TSAIDeviceServiceVendorMltCloud,
};

typedef id<TSAIProvider> _Nonnull (^TSAIProviderFactory)(void);
typedef TSAIContextConfiguration * _Nonnull (^TSAIContextConfigurationFactory)(NSString *platformIdentifier);

/**
 * @brief Thread-safe registry of AI provider factories
 * @chinese AI Provider 工厂的线程安全注册中心
 */
@interface TSAIProviderRegistry : NSObject

/**
 * @brief Return the process-wide provider registry
 * @chinese 返回进程内共享的 Provider 注册中心
 * @return EN: Shared registry. CN: 共享注册中心。
 */
+ (instancetype)sharedRegistry;

/**
 * @brief Register a factory for a provider product type
 * @chinese 为 Provider 产品类型注册工厂
 * @param factory EN: Factory creating a fresh provider. CN: 创建全新 Provider 的工厂。
 * @param providerType EN: Provider product type. CN: Provider 产品类型。
 */
- (void)registerFactory:(TSAIProviderFactory)factory
        forProviderType:(TSAIProviderType)providerType;

/**
 * @brief Create a provider for the requested product type
 * @chinese 为指定产品类型创建 Provider
 * @param providerType EN: Provider product type. CN: Provider 产品类型。
 * @return EN: A fresh provider, or nil if unregistered. CN: 全新 Provider；未注册时为 nil。
 */
- (nullable id<TSAIProvider>)createProviderForType:(TSAIProviderType)providerType;

/**
 * @brief Register the installed provider's configuration factory for a device service
 * @chinese 为设备方案注册已集成 Provider 的配置工厂
 * @param factory EN: Creates a fresh configuration for the platform. CN: 按平台创建独立配置。
 * @param vendor EN: Device service handled by this factory. CN: 工厂负责的设备方案。
 */
- (void)registerConfigurationFactory:(TSAIContextConfigurationFactory)factory
                    forServiceVendor:(TSAIDeviceServiceVendor)vendor;

/**
 * @brief Resolve a device's requested AI service to an installed provider configuration
 * @chinese 按设备上报的 AI 方案获取已集成 Provider 的配置
 * @param platformIdentifier EN: Device bridge platform identifier. CN: 设备桥接平台标识。
 * @param vendor EN: AI service requested by the device. CN: 设备上报的 AI 方案。
 * @return EN: A fresh configuration, or nil for an empty platform or unregistered service.
 *         CN: 新配置；平台为空或未注册该方案时返回 nil。
 */
- (nullable TSAIContextConfiguration *)configurationForPlatformIdentifier:(NSString *)platformIdentifier
                                                            serviceVendor:(TSAIDeviceServiceVendor)vendor;

@end

NS_ASSUME_NONNULL_END
