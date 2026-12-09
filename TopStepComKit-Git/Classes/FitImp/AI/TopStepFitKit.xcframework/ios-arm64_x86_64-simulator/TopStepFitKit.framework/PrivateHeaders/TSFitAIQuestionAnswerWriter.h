//
//  TSFitAIQuestionAnswerWriter.h
//  TopStepFitKit
//

#import <Foundation/Foundation.h>
#import <FitCloudKit/FitCloudKit.h>

@class TSPeripheralLimitations;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Writes question and answer text for the active FitCloud device.
 * @chinese 向当前 FitCloud 设备写入问答文本。调用方负责检查当前请求、设备能力和设备确认事件。
 */
@interface TSFitAIQuestionAnswerWriter : NSObject

/**
 * @brief Write the final speech recognition result on a watch that supports it.
 * @chinese 向支持问答识别结果确认的设备写入识别文本或对应的错误。
 * @param text EN: Recognized text or optional error text. CN: 识别文本或可选的错误文本。
 * @param errorCode EN: FitCloud recognition result. CN: FitCloud 识别结果码。
 * @param completion EN: FitCloud write result. Device confirmation is a separate event.
 * CN: FitCloud 的实际写入结果。手表确认问题时另行产生事件。
 */
+ (void)writeRecognizedQuestion:(nullable NSString *)text
                      errorCode:(FitCloudASRErrorCode)errorCode
                     completion:(nullable FitCloudCompletionHandler)completion;

/**
 * @brief Write the cumulative answer or an error within the device's UTF-8 byte limit.
 * @chinese 按设备 UTF-8 字节上限写入累计答案或错误文本。
 * @param text EN: Cumulative text; nil sends an empty string. CN: 累计文本，nil 时发送空串。
 * @param isFinal EN: Whether this is the last snapshot. CN: 是否为末次快照。
 * @param resultType EN: FitCloud answer result. CN: FitCloud 答案结果类型。
 * @param limitations EN: Current limits; nil uses the SDK default. CN: 当前设备限制，nil 时使用 SDK 默认值。
 * @param completion EN: FitCloud write result with the original error. CN: FitCloud 写入结果及原始错误。
 */
+ (void)writeAnswerSnapshot:(nullable NSString *)text
                    isFinal:(BOOL)isFinal
                 resultType:(FitCloudAIAskingResultType)resultType
                limitations:(nullable TSPeripheralLimitations *)limitations
                 completion:(nullable FitCloudCompletionHandler)completion;

@end

NS_ASSUME_NONNULL_END
