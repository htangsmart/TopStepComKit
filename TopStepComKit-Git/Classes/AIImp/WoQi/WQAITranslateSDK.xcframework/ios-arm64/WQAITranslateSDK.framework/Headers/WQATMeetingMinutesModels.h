//
//  WQATMeetingMinutesModels.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

FOUNDATION_EXPORT NSErrorDomain const WQATMeetingMinutesErrorDomain;

typedef NS_ENUM(NSInteger, WQATMeetingMinutesErrorCode) {
    WQATMeetingMinutesErrorCodeInvalidArgument = 2001,
    WQATMeetingMinutesErrorCodeFileInvalid = 2002,
    WQATMeetingMinutesErrorCodeNotMP3 = 2003,
    WQATMeetingMinutesErrorCodeLanguageUnsupported = 2004,
    WQATMeetingMinutesErrorCodeTemplateInvalid = 2005,
    WQATMeetingMinutesErrorCodeAuthMissing = 2006,
    WQATMeetingMinutesErrorCodeHostMissing = 2007,
    WQATMeetingMinutesErrorCodeDuplicateUpload = 2008,
    WQATMeetingMinutesErrorCodeCancelled = 2009,
    WQATMeetingMinutesErrorCodeServer = 2010,
    WQATMeetingMinutesErrorCodeDuration = 2011,
};

/// 模板类型
typedef NS_ENUM(NSInteger, WQATMeetingMinutesTemplateType) {
    WQATMeetingMinutesTemplateTypeMeeting = 1,    ///< 会议纪要
    WQATMeetingMinutesTemplateTypeInterview = 2,  ///< 采访
    WQATMeetingMinutesTemplateTypeSpeech = 3,     ///< 演讲
};

/// 外层生成状态 data.status
FOUNDATION_EXPORT NSString * const WQATMeetingMinutesSaveStatusIng;
FOUNDATION_EXPORT NSString * const WQATMeetingMinutesSaveStatusFailed;
FOUNDATION_EXPORT NSString * const WQATMeetingMinutesSaveStatusSuccess;

/// result.summaryStatus
typedef NS_ENUM(NSInteger, WQATMeetingMinutesSummaryStatus) {
    WQATMeetingMinutesSummaryStatusNotStarted = 10,   ///< 未开始
    WQATMeetingMinutesSummaryStatusUploading = 12,    ///< 音频上传中
    WQATMeetingMinutesSummaryStatusTranscribing = 15, ///< 转录中
    WQATMeetingMinutesSummaryStatusSummarizing = 20,  ///< 总结中
    WQATMeetingMinutesSummaryStatusCompleted = 30,    ///< 已完成
    WQATMeetingMinutesSummaryStatusFailed = 40,       ///< 总结异常
};

@interface WQATMeetingMinutesLanguageModel : NSObject
/// 本地化 key，用于 UI 展示文案映射
@property (nonatomic, copy) NSString *localeKey;
/// 语言显示名，如「中文」「English」
@property (nonatomic, copy) NSString *trueName;
/// 上传 language 字段使用的短码，如 zh / en
@property (nonatomic, copy) NSString *microsoftAbbr;
/// 语言列表排序下标
@property (nonatomic, assign) NSInteger index;
@end

@interface WQATMeetingMinutesResultModel : NSObject
/// 纪要文件 id，查询状态 / 埋点使用
@property (nonatomic, assign) NSInteger fileId;
/// 会议标题
@property (nonatomic, copy, nullable) NSString *title;
/// 总结流水线状态，见 WQATMeetingMinutesSummaryStatus
@property (nonatomic, assign) WQATMeetingMinutesSummaryStatus summaryStatus;
/// 总结所用语言短码
@property (nonatomic, copy, nullable) NSString *summaryLanguage;
/// 转录原文文本
@property (nonatomic, copy, nullable) NSString *transcribeText;
/// 模板类型，对应 WQATMeetingMinutesTemplateType（1/2/3）
@property (nonatomic, assign) NSInteger templateType;
/// 会议总结正文
@property (nonatomic, copy, nullable) NSString *summary;
/// 思维导图内容（服务端返回的结构化/文本数据）
@property (nonatomic, copy, nullable) NSString *mindMap;
@end

@interface WQATMeetingMinutesStatusModel : NSObject
/// 外层生成状态：SAVE_ING / SAVE_FAILED / SAVE_SUCCESS
@property (nonatomic, copy) NSString *status;
/// 状态说明或失败原因
@property (nonatomic, copy, nullable) NSString *message;
/// 成功或进行中时的详情结果
@property (nonatomic, strong, nullable) WQATMeetingMinutesResultModel *result;
/// 服务端请求追踪 id
@property (nonatomic, copy, nullable) NSString *requestId;
@end

NS_ASSUME_NONNULL_END
