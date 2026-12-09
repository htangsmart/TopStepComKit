//
//  TSLogConfig.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/6/25.
//

#import <Foundation/Foundation.h>
#import <TopStepToolKit/TopStepToolKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief SDK logging configuration
 * @chinese SDK 日志配置
 *
 * @discussion
 * [EN]: `enabled` controls SDK logging and crash capture. `level` sets the minimum severity.
 * [CN]: `enabled` 是 SDK 日志与崩溃捕获总开关，`level` 指定运行日志最低级别。
 */
@interface TSLogConfig : NSObject

/**
 * @brief Master SDK logging switch
 * @chinese SDK 日志总开关
 *
 * @discussion
 * [EN]: NO disables console output, log files, delegate delivery and crash capture.
 *       With YES, qualifying runtime logs go exclusively to the registered callback
 *       or to the built-in console and file when no recipient implements it.
 * [CN]: NO 关闭控制台、日志文件、代理回调和崩溃捕获。YES 时，符合级别的运行日志
 *       只交付给已注册且实现回调的代理。没有这样的接收方时，使用内置控制台与文件。
 *
 * @note
 * [EN]: Default is NO.
 * [CN]: 默认值为 NO。
 */
@property (nonatomic, assign) BOOL enabled;

/**
 * @brief Minimum log level (verbosity)
 * @chinese 最低日志级别（详细程度）
 *
 * @discussion
 * [EN]: Active outputs receive logs of this severity or higher. For example,
 *       Warning allows Warning and Error. This applies to delegate-only logging too.
 * [CN]: 所有已启用的输出仅接收等于或高于此级别的日志。设置为 Warning 时，
 *       仅输出 Warning 和 Error，仅启用代理时也遵循此规则。
 *
 * @note
 * [EN]: Default is TopStepLogLevelDebug.
 * [CN]: 默认值为 TopStepLogLevelDebug。
 */
@property (nonatomic, assign) TopStepLogLevel level;

/**
 * @brief Custom log file directory
 * @chinese 自定义日志文件目录
 *
 * @discussion
 * [EN]: When set, log files are stored under this directory instead of the SDK
 *       default location. Pass nil to use the default directory.
 * [CN]: 设置后，日志文件存储到此目录而非 SDK 默认位置。传 nil 则使用默认目录。
 *
 * @note
 * [EN]: Default is nil (uses default log directory).
 * [CN]: 默认值为 nil（使用默认日志目录）。
 */
@property (nonatomic, copy, nullable) NSString *fileDirectory;

/**
 * @brief Default config with SDK logging disabled
 * @chinese 默认配置关闭 SDK 日志输出
 *
 * @return
 * [EN]: enabled = NO, level = Debug. All SDK log outputs are disabled.
 * [CN]: enabled = NO，level = Debug。所有 SDK 日志输出均关闭。
 */
+ (instancetype)defaultConfig;

/**
 * @brief Debug config: verbose logging
 * @chinese 调试配置：详细日志
 *
 * @return
 * [EN]: enabled = YES, level = Debug. All four severities are eligible.
 * [CN]: enabled = YES，level = Debug。允许全部四个日志级别。
 */
+ (instancetype)debugConfig;

/**
 * @brief Production config: warnings and errors only
 * @chinese 生产配置：仅警告与错误
 *
 * @return
 * [EN]: enabled = YES, level = Warning. Suitable for release builds.
 * [CN]: enabled = YES，level = Warning。适合发布版本。
 */
+ (instancetype)productionConfig;

@end

NS_ASSUME_NONNULL_END
