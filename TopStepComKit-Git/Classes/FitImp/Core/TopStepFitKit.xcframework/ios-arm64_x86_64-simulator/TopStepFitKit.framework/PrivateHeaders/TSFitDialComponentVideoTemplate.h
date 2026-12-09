#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import "TSFitDialHeader.h"

@class TSFitDialBin;
@class TSDialTime;

NS_ASSUME_NONNULL_BEGIN

/** @brief Validated 579X component template. @chinese 已校验的 579X 组件视频表盘模板。 */
@interface TSFitDialComponentVideoTemplate : NSObject
/** @brief Effective dial ID. @chinese 实际写入的表盘编号。 */
@property (nonatomic, assign, readonly) NSUInteger dialID;
/** @brief Rotation for the template preview. @chinese 模板预览资源的旋转次数。 */
@property (nonatomic, assign, readonly) NSUInteger rotate;
/** @brief Aligned payload kept from the template. @chinese 保留的模板资源占用的对齐字节数。 */
@property (nonatomic, assign, readonly) NSUInteger retainedPayloadBytes;
/** @brief Whether the module supports tint. @chinese 组件是否支持着色。 */
@property (nonatomic, assign, readonly) BOOL supportsTint;
/** @brief Active time component frame. @chinese 模板当前时间组件位置和尺寸。 */
@property (nonatomic, assign, readonly) CGRect moduleFrame;

/** @brief Validate the OTA envelope, resource references and device target.
 * @chinese 校验 OTA 外壳、资源引用和目标设备。
 * @param data EN: Real OTA template. CN: 真实 OTA 模板。
 * @param header EN: Target device. CN: 目标设备头。
 * @param customID EN: Optional caller ID. CN: 可选调用方编号。
 * @param error EN: Failure reason. CN: 失败原因。
 * @return EN: Validated template or nil. CN: 校验后的模板，失败为 nil。
 */
+ (nullable instancetype)templateWithData:(NSData *)data deviceHeader:(TSFitDialHeader *)header
                                 customID:(nullable NSString *)customID error:(NSError **_Nullable)error;

/** @brief Replace preview and AVI while preserving template resources.
 * @chinese 在原槽位替换预览与 AVI，保留模板组件资源。
 * @param media EN: Prepared preview and video resources. CN: 已编码的预览和视频资源。
 * @param time EN: Selected style and optional tint. CN: 选中的样式和颜色。
 * @param frame EN: Selected time frame, zero keeps the template position. CN: 时间区域，零值保留模板位置。
 * @param error EN: Failure reason. CN: 失败原因。
 * @return EN: Complete OTA file. CN: 完整 OTA 文件。
 */
- (nullable NSData *)packageWithMedia:(TSFitDialBin *)media time:(nullable TSDialTime *)time
                                frame:(CGRect)frame error:(NSError **_Nullable)error;
@end

NS_ASSUME_NONNULL_END
