#import "TSBleManager.h"

@class TSMetaSecureSession;

/** @brief Negotiate the session before formal authentication. @chinese 在正式认证前协商本轮传输模式。 */
@interface TSMetaSecureHandshake : NSObject
/** @brief Probe, exchange keys, and confirm ownership of the keys.
 *  @chinese 空绑定探测、协商公钥、双向密钥确认。
 *  @param session Session used to send the probe / 发送探测的原会话
 *  @param context Frozen physical connection and authentication owner / 原物理连接及认证归属
 *  @param completion YES when a transport mode is ready / 模式确定后返回 YES
 */
+ (void)prepareSession:(TSMetaSecureSession *)session context:(TSBleWriteContext *)context completion:(TSMetaCompletionBlock)completion;
@end
