#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// 每个公开 task 独立持有，所有调用均限定在 chatQueue；只识别已成功恢复的单句错误。
@interface TSAIBudsChatErrorRecovery : NSObject

- (void)recordError:(NSError *)error
       recoverable:(BOOL)recoverable
    nextRoundIndex:(NSInteger)nextRoundIndex;
- (void)beginSpeechWithNextRoundIndex:(NSInteger)nextRoundIndex;
/// 停止、断连或其他终止事件后，本 task 永不再尝试恢复。
- (void)invalidate;
/// 返回可解除的原错误；缺少请求、轮次或定稿证据时返回 nil。
- (nullable NSError *)observeQuestionIdentifier:(NSString *)questionIdentifier
                            requestIdentifier:(nullable NSString *)requestIdentifier
                                     sequence:(NSInteger)sequence
                                   roundIndex:(NSInteger)roundIndex
                                questionFinal:(BOOL)questionFinal
                                  answerFinal:(BOOL)answerFinal;

/**
 * @brief Consume the recoverable error when the confirmed question receives its result.
 * @chinese 最终转写对应的题号收到回答或已核验设备意图时，取出一次可恢复错误。
 * @param questionIdentifier Confirmed question ID / 已定稿的题号。
 * @return The original error if the question matches / 匹配时返回原错误。
 */
- (nullable NSError *)takeRecoveredErrorForQuestionIdentifier:(NSString *)questionIdentifier;

@end

NS_ASSUME_NONNULL_END
