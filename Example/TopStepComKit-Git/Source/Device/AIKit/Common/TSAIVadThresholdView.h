//
//  TSAIVadThresholdView.h
//  TopStepComKit_Example
//
//  Created by Codex on 2026/12/28.
//

#import <UIKit/UIKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Session speech threshold slider with a reset to the active context.
 * @chinese 会话人声检测阈值滑杆，可恢复跟随当前 Context。
 */
@interface TSAIVadThresholdView : UIStackView

/**
 * @brief Creates a slider only for SDKs that support a session threshold.
 * @chinese 仅在 SDK 支持会话阈值时创建滑杆。
 * @param configClass Chat or device microphone configuration class. 对话或设备麦识别配置类。
 * @return A slider, or nil for older SDKs. 滑杆，旧版 SDK 返回 nil。
 */
- (nullable instancetype)initWithConfigClass:(Class)configClass;

/**
 * @brief Loads the session override without changing the supplied configuration.
 * @chinese 读取会话覆盖值，不修改传入的配置。
 * @param config Session configuration. 会话配置。
 */
- (void)loadFromConfig:(NSObject *)config;

/**
 * @brief Writes the override, or nil to inherit at session start.
 * @chinese 写入本次会话阈值，跟随全局时写入 nil。
 * @param config Session configuration. 会话配置。
 */
- (void)applyToConfig:(NSObject *)config;

@end

NS_ASSUME_NONNULL_END
