//
//  TSDeviceAIError.h
//  TopStepInterfaceKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Error domain used by the device bridge.
 * @chinese 设备桥的错误域，错误包含 NSLocalizedDescriptionKey。
 */
FOUNDATION_EXPORT NSErrorDomain const TSDeviceAIErrorDomain;

/**
 * @brief Stable error codes returned by device bridge operations.
 * @chinese 设备桥操作的稳定错误码。
 */
typedef NS_ERROR_ENUM(TSDeviceAIErrorDomain, TSDeviceAIErrorCode) {
    TSDeviceAIErrorInvalidArgument = 1001,
    TSDeviceAIErrorUnsupported = 1002,
    TSDeviceAIErrorNotConnected = 1003,
    TSDeviceAIErrorNotReady = 1004,
    TSDeviceAIErrorBusy = 1005,
    TSDeviceAIErrorSessionExpired = 1006,
    TSDeviceAIErrorInvalidState = 1007,
    TSDeviceAIErrorTimeout = 1008,
    TSDeviceAIErrorCancelled = 1009,
    TSDeviceAIErrorTransport = 1010,
    TSDeviceAIErrorDeliveryUncertain = 1011,
    TSDeviceAIErrorAudioFormat = 1012,
    TSDeviceAIErrorBufferOverflow = 1013,
    TSDeviceAIErrorSuperseded = 1014,
    TSDeviceAIErrorPlatformMismatch = 1015,
    TSDeviceAIErrorNoDelegate = 1016,
    TSDeviceAIErrorAuthenticationRequired = 1017,
};

NS_ASSUME_NONNULL_END
