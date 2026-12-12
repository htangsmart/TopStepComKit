//
//  TSAIAssistantDefines.h
//  TopStepAIKit
//
//  Created by Codex on 2026/7/31.
//

#import <Foundation/Foundation.h>

#import "TSAIChatContent.h"
#import "TSAIChatEvent.h"
#import "TSAIChatReport.h"
#import "TSAISummaryPartialResult.h"
#import "TSAISummaryResult.h"

NS_ASSUME_NONNULL_BEGIN

typedef void(^TSAISummaryPartialBlock)(TSAISummaryPartialResult *partial);
typedef void(^TSAISummaryCompletionBlock)(TSAISummaryResult * _Nullable result,
                                          NSError * _Nullable error);
typedef void(^TSAIChatContentBlock)(TSAIChatContent *content);
typedef void(^TSAIChatEventBlock)(TSAIChatEvent *event);
typedef void(^TSAIChatCompletionBlock)(TSAIChatReport * _Nullable report,
                                       NSError * _Nullable error);

/**
 * @brief Device-side AI chat event
 * @chinese 设备端 AI 对话事件
 */
typedef NS_ENUM(NSInteger, TSAIChatDeviceEvent) {
    TSAIChatDeviceEventRequestStart = 0,
    TSAIChatDeviceEventRequestEnd = 1,
    TSAIChatDeviceEventInterrupted = 2,
};

/**
 * @brief AI chat session state
 * @chinese AI 对话会话状态
 */
typedef NS_ENUM(NSInteger, TSAIChatState) {
    TSAIChatStateDeviceClosed = 0,
    TSAIChatStateDeviceOpened = 1,
    TSAIChatStateStarted = 2,
    TSAIChatStateEnded = 3,
    TSAIChatStateInterrupted = 255,
};

typedef void(^TSAIChatStateBlock)(TSAIChatState state);

/** @brief A final answer for the original image request, or nil if unconfirmed.
 *  @chinese 原识图请求的最终回答；未确认时返回 nil。 */
typedef void(^TSAIPhotoAnswerBlock)(NSString * _Nullable finalAnswer);

/** @brief Optional continuation for a pending photo-understanding intent.
 *  @chinese 可选的原轮识图续接接口。 */
@protocol TSAIPhotoUnderstanding <NSObject>
@optional
/**
 * @brief Check the active plan, vendor session capability and pending question before capture.
 * @chinese 拍摄前核验当前套餐、厂商会话能力和待处理问题。
 * @param taskId Public task / 公开任务。 @param round Index in the task / 任务内轮次。
 * @param questionId Trusted source question / 可信厂商题号。
 * @return YES only while this request can accept a photo / 可接收该轮图片时返回 YES。
 */
- (BOOL)canSubmitPhotoForTaskId:(NSString *)taskId round:(NSInteger)round questionId:(NSString *)questionId
    NS_SWIFT_NAME(canSubmitPhoto(taskId:round:questionId:));
/**
 * @brief Submit an encoded image once. Only a matching nonempty final answer confirms the result.
 * @chinese 只提交一次图片；仅原题号非空最终回答确认结果。
 * @param data Encoded image / 编码后的图片。 @param taskId Original task / 原任务。
 * @param round Original round / 原轮次。 @param questionId Trusted source question / 可信厂商题号。
 * @param completion Called once for an accepted submission / 已受理提交只回调一次。
 * @return YES if accepted for processing / 受理后返回 YES。
 */
- (BOOL)submitPhotoData:(NSData *)data taskId:(NSString *)taskId round:(NSInteger)round
             questionId:(NSString *)questionId completion:(TSAIPhotoAnswerBlock)completion
    NS_SWIFT_NAME(submitPhoto(_:taskId:round:questionId:completion:));
/**
 * @brief Cancel only the matching pending photo request.
 * @chinese 取消与原任务和题号匹配的识图等待。
 * @param taskId Original task / 原任务。 @param round Original round / 原轮次。
 * @param questionId Trusted source question / 可信厂商题号。
 */
- (void)cancelPhotoForTaskId:(NSString *)taskId round:(NSInteger)round questionId:(NSString *)questionId
    NS_SWIFT_NAME(cancelPhoto(taskId:round:questionId:));
@end

NS_ASSUME_NONNULL_END
