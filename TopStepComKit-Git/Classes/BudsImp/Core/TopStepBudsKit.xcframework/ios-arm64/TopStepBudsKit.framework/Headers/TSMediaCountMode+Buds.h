//
//  TSMediaCountMode+Buds.h
//  TopStepBudsKit
//
//  Created by 磐石 on 2026/4/28.
//

#import <TopStepInterfaceKit/TopStepInterfaceKit.h>
#import <AIBudsFoundation/AIBudsFoundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Conversion utilities between TSMediaCountMode and AIBudsMediaCountInfoModel
 * @chinese TSMediaCountMode 与 AIBudsMediaCountInfoModel 互转工具
 *
 * @discussion
 * [EN]: AIBuds reports photoCount / videoCount / audioCount; TS-side TSMediaCountMode
 *       additionally separates audioRecordingCount / musicCount. The buds platform
 *       does not distinguish recordings from music, so audioCount maps to
 *       audioRecordingCount and musicCount stays 0.
 * [CN]: AIBuds 侧字段为 photoCount / videoCount / audioCount；TS 侧 TSMediaCountMode
 *       将音频细分为 audioRecordingCount / musicCount。耳机底层不区分录音与音乐，
 *       因此 audioCount 映射到 audioRecordingCount，musicCount 固定为 0。
 */
@interface TSMediaCountMode (Buds)

/**
 * @brief Convert AIBudsMediaCountInfoModel to TSMediaCountMode
 * @chinese 将 AIBudsMediaCountInfoModel 转换为 TSMediaCountMode
 *
 * @param budsMediaCountInfo
 * EN: Media count info reported by the buds device
 * CN: 耳机端上报的媒体数量信息
 *
 * @return
 * EN: TSMediaCountMode with photo / video / audioRecording counts populated and
 *     musicCount = 0; nil if budsMediaCountInfo is nil
 * CN: 转换得到的 TSMediaCountMode（photo / video / audioRecording 已填充，
 *     musicCount 固定为 0）；budsMediaCountInfo 为 nil 时返回 nil
 */
+ (nullable TSMediaCountMode *)tsMediaCountFromBudsMediaCountInfo:(nullable AIBudsMediaCountInfoModel *)budsMediaCountInfo;

@end

NS_ASSUME_NONNULL_END
