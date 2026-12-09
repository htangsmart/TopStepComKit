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
 * @brief 日志打印管理类
 * @chinese 日志打印管理类
 *
 * @discussion
 * [EN]: Responsible for formatting and printing logs with different levels.
 * [CN]: 负责格式化打印不同级别的日志。
 */
@interface TSLogPrinter : NSObject

/**
 * @brief Whether logging is enabled
 * @chinese 是否启用日志打印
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
 * @brief Apply the SDK master switch and severity threshold together.
 * @chinese 统一应用 SDK 日志总开关与最低级别。
 * @param enabled Whether SDK runtime logging is enabled. 是否开启 SDK 运行日志。
 * @param minimumLevel Minimum severity to output. 最低输出级别。
 */
- (void)configureLoggingEnabled:(BOOL)enabled minimumLevel:(TopStepLogLevel)minimumLevel;

/**
 * @brief Whether built-in outputs may emit SDK logs under the current routing policy.
 * @chinese 当前日志路由是否允许内置输出，用于控制日志文件会话。
 * @return YES when built-in output is permitted. 允许内置输出时返回 YES。
 */
- (BOOL)allowsBuiltInOutput;

/**
 * @brief Checks the current level and available outputs before constructing a message.
 * @chinese 在构造正文前检查当前日志级别和可用输出。
 * @param level Severity of the prospective message. 待记录日志的级别。
 * @return YES if any output can accept this level. 有输出可接收此级别时返回 YES。
 */
- (BOOL)shouldRecordLevel:(TopStepLogLevel)level;

/**
 * @brief Get the shared instance of TSLogPrinter
 * @chinese 获取 TSLogPrinter 的单例实例
 *
 * @return TSLogPrinter instance
 * @chinese 返回 TSLogPrinter 实例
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

