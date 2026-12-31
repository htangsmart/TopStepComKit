#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/** @brief Recording summary templates. @chinese 录音结构化摘要模板。 */
typedef NS_ENUM(NSUInteger, TSAIRecordSummaryTemplate) {
    /// @brief General summary. @chinese 通用摘要。
    TSAIRecordSummaryTemplateGeneral = 0,
    /// @brief Meeting minutes. @chinese 会议纪要。
    TSAIRecordSummaryTemplateMeeting = 1,
    /// @brief Speech or lecture. @chinese 演讲或讲座。
    TSAIRecordSummaryTemplateSpeech = 2,
    /// @brief Dictation in chronological order. @chinese 口述记录。
    TSAIRecordSummaryTemplateDictation = 3,
    /// @brief Class notes. @chinese 课堂笔记。
    TSAIRecordSummaryTemplateClassNotes = 4,
    /// @brief An unrecognized key, never offered for selection. @chinese 未识别的标识，不参与模板选择。
    TSAIRecordSummaryTemplateUnknown = NSNotFound,
};

/**
 * @brief Get the stable template key used by Android and Flutter.
 * @chinese 获取与 Android 和 Flutter 一致的模板标识。
 * @param templateType Recording summary template. 录音摘要模板。
 * @return The canonical key or nil for an unknown value. 标准标识，未知值返回 nil。
 */
FOUNDATION_EXPORT NSString * _Nullable TSAIRecordSummaryTemplateKey(TSAIRecordSummaryTemplate templateType);

/**
 * @brief Parse a canonical key or the legacy "dictate" alias.
 * @chinese 解析标准标识，兼容旧版口述记录标识 dictate。
 * @param key Template key from the caller. 调用方传入的模板标识。
 * @return A template or TSAIRecordSummaryTemplateUnknown. 匹配的模板或未知值。
 */
FOUNDATION_EXPORT TSAIRecordSummaryTemplate TSAIRecordSummaryTemplateForKey(NSString * _Nullable key);

/** @brief Recording post-processing capabilities. @chinese 录音后处理能力快照。 */
@interface TSAIRecordProcessingCapabilities : NSObject
/** @brief Supported TSAIRecordSummaryTemplate values. @chinese 支持的摘要模板枚举值。 */
@property (nonatomic, copy) NSSet<NSNumber *> *supportedTemplates;
/** @brief Supported keys in picker order. @chinese 当前厂商支持的模板标识，按选择列表顺序排列。 */
@property (nonatomic, copy, readonly) NSArray<NSString *> *supportedTemplateKeys;
/** @brief Whether mind maps are supported. @chinese 是否支持思维导图。 */
@property (nonatomic, assign) BOOL supportsMindMap;
/** @brief Whether summary and map requests can overlap. @chinese 摘要与导图能否同时请求。 */
@property (nonatomic, assign) BOOL parallelTextTasks;
/** @brief Whether generation requires the original audio. @chinese 生成时是否需要原始音频。 */
@property (nonatomic, assign) BOOL audioBundled;
/** @brief Whether a recording file can be transcribed. Bundled audio returns the transcript with its results.
 *  @chinese 是否支持文件转写。音频捆绑通道随摘要或导图结果返回转写原文。 */
@property (nonatomic, assign) BOOL supportsFileTranscription;
@end

/** @brief Input captured at submission. @chinese 提交时复制的转写请求。 */
@interface TSAIRecordProcessingRequest : NSObject <NSCopying>
/** @brief Nonblank transcript for text providers. @chinese 文本通道所需的转写原文，不能全为空白。 */
@property (nonatomic, copy) NSString *text;
/** @brief Local audio file for audioBundled providers. Keep it available during upload.
 *  @chinese 音频捆绑通道所需的本地音频文件，上传期间请保留源文件。 */
@property (nonatomic, copy, nullable) NSURL *audioFileURL;
/** @brief Source locale, e.g. zh-CN. Use a supported language for audio uploads.
 *  @chinese 原文语言码，如 zh-CN。音频上传使用该通道支持的语种。 */
@property (nonatomic, copy) NSString *languageCode;
/** @brief Defaults to General. Bundled audio may use the template for both results.
 *  @chinese 默认通用模板。音频捆绑通道可按模板同时生成摘要和导图。 */
@property (nonatomic, assign) TSAIRecordSummaryTemplate templateType;
/** @brief Bypass completed results for explicit regeneration. Concurrent callers may share one fresh task.
 *  @chinese 主动重新生成时设为 YES，跳过已有结果，同轮请求仍可共享任务。普通读取和重试默认 NO。 */
@property (nonatomic, assign) BOOL forceRefresh;
@end

/** @brief A named group of summary items. @chinese 结构化摘要分节。 */
@interface TSAISummarySection : NSObject
/** @brief Section title. @chinese 分节标题。 */
@property (nonatomic, copy) NSString *title;
/** @brief Ordered list of key points. @chinese 按顺序排列的要点。 */
@property (nonatomic, copy) NSArray<NSString *> *items;
@end

/** @brief One action item. @chinese 摘要中的一条待办事项。 */
@interface TSAISummaryTodo : NSObject
/** @brief Assigned person if provided. @chinese 负责人，未指定时为空。 */
@property (nonatomic, copy, nullable) NSString *owner;
/** @brief Action description. @chinese 待办内容。 */
@property (nonatomic, copy) NSString *text;
@end

/** @brief Structured summary of a recording. @chinese 录音结构化摘要。 */
@interface TSAIStructuredSummary : NSObject
/** @brief Selected template. @chinese 本次使用的模板。 */
@property (nonatomic, assign) TSAIRecordSummaryTemplate templateType;
/** @brief Overview paragraphs. @chinese 概述段落。 */
@property (nonatomic, copy) NSArray<NSString *> *paragraphs;
/** @brief Detailed sections. @chinese 摘要分节。 */
@property (nonatomic, copy) NSArray<TSAISummarySection *> *sections;
/** @brief Action items, empty if absent. @chinese 待办事项，未提供时为空数组。 */
@property (nonatomic, copy) NSArray<TSAISummaryTodo *> *todos;
/** @brief Readable text for copying. @chinese 可供复制的摘要正文。 */
@property (nonatomic, copy) NSString *raw;
/** @brief Optional transcript from bundled audio. @chinese 音频捆绑通道返回的可选转写原文。 */
@property (nonatomic, copy, nullable) NSString *backfillTranscript;
@end

/** @brief A node in the recording mind map. @chinese 录音思维导图节点。 */
@interface TSAIMindMapNode : NSObject
/** @brief Node title. @chinese 节点标题。 */
@property (nonatomic, copy) NSString *title;
/** @brief Ordered child nodes, empty for a leaf. @chinese 有序子节点，叶子节点为空数组。 */
@property (nonatomic, copy) NSArray<TSAIMindMapNode *> *children;
/** @brief Optional transcript on the root for bundled audio. @chinese 音频捆绑通道可在根节点返回转写原文。 */
@property (nonatomic, copy, nullable) NSString *backfillTranscript;
@end

NS_ASSUME_NONNULL_END
