#import "TSPeripheralConnectParam.h"

@interface TSPeripheralConnectParam ()

/**
 * @brief Return the caller's configured connection timeout.
 * @chinese 读取调用方设置的连接超时。
 * @return Timeout in seconds, or zero if never assigned. 已设置的秒数，未赋值时为零。
 */
- (NSInteger)configuredConnectTimeout;

@end
