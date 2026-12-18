//
//  TSUgreenVC.h
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/14.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSHsdBaseVC.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Edit the full UGREEN configuration for the connected device.
 * @chinese 编辑当前连接设备的完整绿联配置。
 *
 * @discussion
 * [EN]: Manages desktop mode, always-on pages, triple press, player theme and the shared
 *       danmaku color index. Each save reads the latest settings, merges the edited fields,
 *       writes the complete configuration and verifies all five values in the same session.
 * [CN]: 管理桌搭模式、常亮页面、充电盒三击、播放器主题及全局弹幕颜色索引。
 *       同一连接内依次执行各次保存，每次都重新读取配置，只合并用户改动的字段，
 *       整包写入后回读核对五项。连接变化后需重新读取并确认修改。
 */
@interface TSUgreenVC : TSHsdBaseVC

@end

NS_ASSUME_NONNULL_END
