#import "TSMetaGameDataSync.h"

/** @brief Fragments of one game transfer. @chinese 一次游戏传输的分片集合。 */
@interface TSMetaGamePacketCollector : NSObject
/** @brief Subscribe before the start request. @chinese 在请求前注册事务监听。
 * @param sequenceId Transaction sequence. @return Listener identifier.
 */
- (NSString *)registerForSequence:(UInt16)sequenceId;
/** @brief Freeze the list as the stop frame arrives. @chinese 收到结束帧时即封存列表。
 * @param sequenceId Transaction sequence. @param completion Parsed stop payload. @return Listener identifier.
 */
- (NSString *)registerEndForSequence:(UInt16)sequenceId completion:(TSRequestCompletionBlock)completion;
/** @brief Stop accepting list fragments. @chinese 停止接收列表分片。 */
- (void)seal;
/** @brief Accept one indexed payload. @chinese 收下一份有序号的载荷。
 * @param payload One record. @param index Zero-based index. @param count Declared total.
 */
- (void)acceptPayload:(NSData *)payload index:(NSUInteger)index count:(NSUInteger)count;
/** @brief Validate and decode at the end frame. @chinese 在结束帧核齐并解码。
 * @return Complete batch or error.
 */
- (TSMetaHealthData *)finish;
@end
