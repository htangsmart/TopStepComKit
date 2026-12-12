//
//  WQATMeetingMinutesManager.h
//  WQAITranslateSDK
//
//  会议纪要：上传本地 mp3 并查询生成状态，不提供录音。
//  请通过 [WQATSDK meetingMinutesManagerWithError:] 获取实例。
//

#import <Foundation/Foundation.h>
#import <WQAITranslateSDK/WQATMeetingMinutesModels.h>

NS_ASSUME_NONNULL_BEGIN

typedef void(^WQATMeetingMinutesUploadProgress)(double progress);
typedef void(^WQATMeetingMinutesUploadCompletion)(NSInteger fileId, NSError *_Nullable error);
typedef void(^WQATMeetingMinutesStatusCompletion)(WQATMeetingMinutesStatusModel *_Nullable model, NSError *_Nullable error);

@interface WQATMeetingMinutesManager : NSObject

/// 请通过 [WQATSDK meetingMinutesManagerWithError:] 获取实例。
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/// 支持的语种列表（短码，对应模型中的语言标识）。
- (NSArray<WQATMeetingMinutesLanguageModel *> *)reloadLanguages;

/// 异步上传本地 mp3。最多 3 路并发，超出排队。返回 taskId 供取消。
/// 音频时长由 SDK 从文件读取。
/// @param path 本地 mp3 路径
/// @param language 语种短码（如 @"zh"、@"en"）
/// @param templateType 纪要模板类型
/// @param title 标题
/// @param progress 上传进度 0.0～1.0，可空
/// @param completion 成功返回 fileId；失败返回 error
- (nullable NSString *)uploadMP3AtPath:(NSString *)path
                              language:(NSString *)language
                          templateType:(WQATMeetingMinutesTemplateType)templateType
                                 title:(NSString *)title
                              progress:(nullable WQATMeetingMinutesUploadProgress)progress
                            completion:(WQATMeetingMinutesUploadCompletion)completion;

/// 取消指定上传任务。
- (void)cancelUploadWithTaskId:(NSString *)taskId;
/// 取消全部上传任务。
- (void)cancelAllUploads;

/// 查询生成结果。成功时返回 model；失败返回 error。
- (void)fetchSummaryWithFileId:(NSInteger)fileId
                    completion:(WQATMeetingMinutesStatusCompletion)completion;

@end

NS_ASSUME_NONNULL_END
