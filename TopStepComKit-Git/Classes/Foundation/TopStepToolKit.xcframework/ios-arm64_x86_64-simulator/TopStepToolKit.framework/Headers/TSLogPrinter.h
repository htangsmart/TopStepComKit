//
//  TSLogPrinter.h
//  TopStepToolKit
//
//  Created by TopStep on 2024/03/14.
//  Copyright © 2024年 TopStep. All rights reserved.
//
//  Description: 日志打印管理类，负责日志的格式化打印
//  Author: TopStep
//  Version: 1.0.0
//

#import <Foundation/Foundation.h>
#import "TSLogDelegate.h"
#import "TSLogModel.h"
#import "TSLoggerDefines.h"


// 不带 category 的便捷宏定义
#define TSLog(format, ...) [TSLogPrinter debug:format, ##__VA_ARGS__]
#define TSLogInfo(format, ...) [TSLogPrinter info:format, ##__VA_ARGS__]
#define TSLogWarning(format, ...) [TSLogPrinter warning:format, ##__VA_ARGS__]
#define TSLogError(format, ...) [TSLogPrinter error:format, ##__VA_ARGS__]


// 便捷宏定义
#define TSDebug(category, format, ...) [TSLogPrinter debug:category message:format, ##__VA_ARGS__]
#define TSInfo(category, format, ...) [TSLogPrinter info:category message:format, ##__VA_ARGS__]
#define TSWarning(category, format, ...) [TSLogPrinter warning:category message:format, ##__VA_ARGS__]
#define TSError(category, format, ...) [TSLogPrinter error:category message:format, ##__VA_ARGS__]



NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Manages SDK log output and the audio diagnostics switch.
 * @chinese 管理 SDK 日志输出和音频诊断开关。
 *
 * @discussion
 * [EN]: Formats and delivers messages at or above the configured log level.
 * [CN]: 格式化并输出达到最低日志级别的日志。
 */
@interface TSLogPrinter : NSObject

/**
 * @brief Whether printing is enabled. Disabling it stops ongoing audio diagnostics.
 * @chinese 是否启用日志打印。关闭时停止正在进行的音频诊断采集。
 */
@property (atomic, assign) BOOL isPrinterEnabled;

/**
 * @brief Minimum severity for console, file and delegate output.
 * @chinese 控制台、文件与代理共用的最低日志级别。
 */
@property (atomic, assign) TopStepLogLevel minimumLevel;

/**
 * @brief Weak recipient that takes over enabled SDK logging from the console and file.
 * @chinese SDK 日志开启时，由实现回调的弱引用代理接管控制台与文件输出。
 */
@property (nonatomic, weak, nullable) id<TSLogDelegate> logDelegate;

/**
 * @brief Apply the SDK logging settings and disable audio diagnostics.
 * @chinese 统一设置 SDK 日志总开关与最低级别，同时关闭音频诊断。
 *
 * @param enabled
 * EN: Whether to enable SDK runtime logging.
 * CN: 是否开启 SDK 运行日志。
 *
 * @param minimumLevel
 * EN: Minimum severity to output.
 * CN: 允许输出的最低日志级别。
 */
- (void)configureLoggingEnabled:(BOOL)enabled minimumLevel:(TopStepLogLevel)minimumLevel;

/**
 * @brief Apply the logging switch, minimum severity and audio diagnostics switch together.
 * @chinese 统一设置 SDK 日志总开关、最低级别与音频诊断开关。
 *
 * @discussion
 * [EN]: Both switches must be on to capture device audio. Turning either off stops active captures immediately.
 *       Turning both on again does not resume old captures. The two-argument method disables diagnostics.
 * [CN]: 日志和音频诊断同时开启时才采集设备音频。关闭任一开关将立即停止采集，重新开启后不恢复旧段。
 *       两参数方法会将音频诊断设为关闭。
 *
 * @param enabled
 * EN: Whether to enable SDK runtime logging.
 * CN: 是否开启 SDK 运行日志。
 *
 * @param minimumLevel
 * EN: Minimum severity to output.
 * CN: 允许输出的最低日志级别。
 *
 * @param audioDiagnosticsEnabled
 * EN: Whether to capture device audio for local diagnostics when logging is enabled.
 * CN: 日志开启时是否将设备音频保存到本地用于诊断。
 */
- (void)configureLoggingEnabled:(BOOL)enabled
                   minimumLevel:(TopStepLogLevel)minimumLevel
        audioDiagnosticsEnabled:(BOOL)audioDiagnosticsEnabled;

/**
 * @brief Check whether the built-in outputs may emit SDK logs.
 * @chinese 检查当前日志路由是否允许 SDK 使用内置输出。
 *
 * @return
 * EN: YES if SDK logging is enabled and no delegate has taken over, otherwise NO.
 * CN: SDK 已开启日志且没有代理接管时返回 YES，否则返回 NO。
 */
- (BOOL)allowsBuiltInOutput;

/**
 * @brief Check whether the current outputs can accept a message before building it.
 * @chinese 在构造消息前检查当前是否有输出可接收该日志。
 *
 * @param level
 * EN: The severity of the proposed log message.
 * CN: 待记录日志的级别。
 *
 * @return
 * EN: YES if an output can accept the message at this level, otherwise NO.
 * CN: 有输出可接收该级别的日志时返回 YES，否则返回 NO。
 */
- (BOOL)shouldRecordLevel:(TopStepLogLevel)level;

/**
 * @brief Get the shared log printer.
 * @chinese 获取共享日志打印器。
 *
 * @return
 * EN: The shared TSLogPrinter instance.
 * CN: TSLogPrinter 的共享实例。
 */
+ (instancetype)sharedInstance;

// 日志打印方法
+ (void)debug:(TSLogCategory)category message:(NSString *)format, ... NS_FORMAT_FUNCTION(2,3);
+ (void)info:(TSLogCategory)category message:(NSString *)format, ... NS_FORMAT_FUNCTION(2,3);
+ (void)warning:(TSLogCategory)category message:(NSString *)format, ... NS_FORMAT_FUNCTION(2,3);
+ (void)error:(TSLogCategory)category message:(NSString *)format, ... NS_FORMAT_FUNCTION(2,3);

// 不带 category 的日志打印方法
+ (void)debug:(NSString *)format, ... NS_FORMAT_FUNCTION(1,2);
+ (void)info:(NSString *)format, ... NS_FORMAT_FUNCTION(1,2);
+ (void)warning:(NSString *)format, ... NS_FORMAT_FUNCTION(1,2);
+ (void)error:(NSString *)format, ... NS_FORMAT_FUNCTION(1,2);

@end

NS_ASSUME_NONNULL_END

