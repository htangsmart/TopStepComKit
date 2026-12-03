#import "TSPeripheralConnectParam.h"

@interface TSPeripheralConnectParam ()

/**
 * @brief Return the caller's configured connection timeout.
 * @chinese 读取调用方设置的连接超时。
 * @return Positive override in seconds, or zero to inherit. 正数为单次覆盖秒数，零表示继承。
 */
- (NSInteger)configuredConnectTimeout;

@end
