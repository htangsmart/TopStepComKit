#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Resolves the editable time overlay for the AI watch face template of the current connection.
 * @chinese 为当前连接解析手机 AI 表盘模板的可编辑时间图层。
 */
@interface TSAIWatchFaceTimeLayout : NSObject

/**
 * @brief Load the time style used for installation and resolve its layout in the local single-image template.
 * @chinese 加载实际制表使用的固定时间样式，按本地单图模板解析时间区域。
 *
 * @param dial
 * EN: Dial interface for the current connection.
 * CN: 当前连接的表盘接口。
 *
 * @param path
 * EN: Path to a verified local template for the connected watch.
 * CN: 与当前手表兼容且已验证的本地模板路径。
 *
 * @param completion
 * EN: Main-thread callback with the layout and overlay, both nil on failure. Releasing the loader discards the result.
 * CN: 在主线程返回布局和透明时间图，失败时两者均为 nil。释放加载实例会放弃结果。
 */
- (void)loadWithDial:(id<TSPeripheralDialInterface>)dial templatePath:(NSString *)path
          completion:(void (^)(TSCustomDialStyleConstraint * _Nullable, UIImage * _Nullable))completion;

@end

NS_ASSUME_NONNULL_END
