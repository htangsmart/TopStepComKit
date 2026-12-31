#import <Foundation/Foundation.h>

/** @brief Claim FitCloud's one native event consumer. @chinese 独占 FitCloud 的设备业务事件。
 * @param owner Claimant / 接收方。 @return Whether the claim succeeded / 是否认领成功。 */
FOUNDATION_EXPORT BOOL TSFitClaimAITransport(id owner);
/** @brief Release only the original consumer. @chinese 仅释放原接收方。
 * @param owner Original recipient / 原接收方。 */
FOUNDATION_EXPORT void TSFitReleaseAITransport(id owner);
/** @brief Fence uncertain writes until reconnect. @chinese 设备写入未确认时隔离本连接。
 * @param generation Original connection generation / 原连接代次。 */
FOUNDATION_EXPORT void TSFitFenceAITransport(NSUInteger generation);
/** @brief Block ambiguous confirmations from an ended question. @chinese 已结束问句缺少无题号确认，隔离本代次的后续需确认问答。
 * @param generation Original generation / 原连接代次。 */
FOUNDATION_EXPORT void TSFitFenceQuestionConfirmations(NSUInteger generation);
/** @brief Check whether a confirmation can be associated. @chinese 检查无题号确认是否能归属。
 * @param generation Connection generation / 连接代次。 @return YES if safe / 可以归属时返回 YES。 */
FOUNDATION_EXPORT BOOL TSFitAllowsQuestionConfirmations(NSUInteger generation);

/** @brief Remember text that can still be echoed by the watch. @chinese 保存已退役文字的摘要，识别同连接迟到的索图。
 * @param generation Connection generation / 连接代次。 @param text Previous result / 先前下发的结果。 */
FOUNDATION_EXPORT void TSFitRetireWatchFaceText(NSUInteger generation, NSString *text);
/** @brief Match a device request against the submitted transcript. @chinese 判断索图能否归属当前已提交的文字。
 * @param generation Connection generation / 连接代次。 @param prompt Device prompt / 设备提示词。
 * @param transcript Current transcript / 当前文字。 @return YES for an attributable request / 能归属时返回 YES。 */
FOUNDATION_EXPORT BOOL TSFitCanAttributeWatchFacePrompt(NSUInteger generation, NSString *prompt, NSString *transcript);
/** @brief Invalidate untagged decisions after a preview is superseded. @chinese 已展示预览被替换后隔离本连接的无标识确认。
 * @param generation Original connection generation / 原连接代次。 */
FOUNDATION_EXPORT void TSFitFenceWatchFaceConfirmations(NSUInteger generation);
/** @brief Check whether a photo decision can be consumed. @chinese 判断连接上的预览决定能否安全消费。
 * @param generation Connection generation / 连接代次。 @return YES if safe / 可以归属时返回 YES。 */
FOUNDATION_EXPORT BOOL TSFitAllowsWatchFaceConfirmations(NSUInteger generation);

/** @brief Bind the only StarBurst receiver before the first send.
 * @chinese 在首次下发前绑定独占的原生鉴权接收者。
 * @param owner Original transport owner / 原传输持有者。
 * @param generation Original ready generation / 原就绪代次。
 * @param attempt Original identity object / 原尝试对象。
 * @param handler Original receiver / 原接收者。
 * @return YES only when there is no ambiguous previous stream. / 无旧流歧义时返回 YES。
 */
FOUNDATION_EXPORT BOOL TSFitBindAuthenticationReceiver(id owner, NSUInteger generation, id attempt,
                                                      void (^handler)(NSData *packet));
/** @brief Register a write before handing it to the vendor.
 * @chinese 交给厂商之前先登记原通道的下行写入。
 * @param attempt Original identity / 原尝试对象。
 * @return Whether the attempt still owns the vendor callback. / 是否仍独占原通道。
 */
FOUNDATION_EXPORT BOOL TSFitBeginAuthenticationWrite(id attempt);
/** @brief Detach the original receiver and retain any unresolved fence.
 * @chinese 仅撤原接收者，缺厂商收干证据时保留隔离。
 * @param attempt Original identity / 原尝试对象。
 * @return YES if there is no unconfirmed write. / 没有未证实收干的下发时返回 YES。
 */
FOUNDATION_EXPORT BOOL TSFitRetireAuthenticationReceiver(id attempt);
/** @brief Ingest raw bytes directly at the vendor callback.
 * @chinese 在厂商回调入口直接接收，禁止按当前代理重绑。
 * @param data Vendor packet / 原生数据。
 */
FOUNDATION_EXPORT void TSFitReceiveAuthenticationData(NSData *data);
