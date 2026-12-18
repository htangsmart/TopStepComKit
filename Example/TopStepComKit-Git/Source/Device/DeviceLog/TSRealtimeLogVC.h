//
//  TSRealtimeLogVC.h
//  TopStepComKit-Git_Example
//

#import "TSBaseVC.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Embedded realtime log controls and live preview.
 * @chinese 设备日志页内的实时抓取控制和预览。
 */
@interface TSRealtimeLogVC : TSBaseVC

/**
 * @brief Create a panel for a verified realtime connection.
 * @chinese 为已确认支持实时日志的连接创建面板。
 * @param peripheralLog EN: Log provider for this connection. CN: 当前连接的日志接口。
 * @param capability EN: Verified receive or control capability. CN: 已确认的接收或控制能力。
 * @return EN: A panel with capture initially stopped. CN: 初始未抓取的面板。
 */
- (instancetype)initWithPeripheralLog:(id<TSPeripheralLogInterface>)peripheralLog
                           capability:(TSPeripheralRealtimeLogCapability)capability;

/**
 * @brief Stop any capture started by this panel.
 * @chinese 停止此面板发起的实时日志抓取。
 */
- (void)stopCapture;

@end

NS_ASSUME_NONNULL_END
