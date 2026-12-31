#import "TSKitBaseModel.h"
#import "TSDialDefines.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Local template selected by the app for one AI watch face build.
 * @chinese App 为本次 AI 表盘制作选择的本地模板。
 */
@interface TSDialTemplateResource : TSKitBaseModel

/**
 * @brief Path to a readable template compatible with the current device.
 * @chinese 适配当前设备的本地模板文件路径。
 *
 * @discussion
 * [EN]: The app owns the file and must keep it available until the build completes.
 * [CN]: 文件归 App 所有，制作完成前须保持文件可读。
 */
@property (nonatomic, copy) NSString *templateFilePath;

/**
 * @brief Time placement. Choose top (default), bottom, left or right.
 * @chinese 时间位置，支持上、下、左、右，默认在上方。
 */
@property (nonatomic, assign) TSDialTimePosition position;

@end

NS_ASSUME_NONNULL_END
