#import <Foundation/Foundation.h>

#import <TopStepInterfaceKit/TSDeviceAIDefines.h>
#import <TopStepInterfaceKit/TSDeviceAISceneDefines.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Format of interleaved, signed 16-bit little-endian PCM.
 * @chinese 桥交付或播放的交错排列、有符号 16 位小端 PCM 格式。
 */
@interface TSDeviceAIPCMFormat : NSObject <NSCopying>

/** @brief Sampling frequency in Hz. @chinese 采样率，单位 Hz，有效值大于零。 */
@property (nonatomic, assign, readonly) NSUInteger sampleRateHz;
/** @brief Interleaved channel count. @chinese 交错排列的声道数，有效值大于零。 */
@property (nonatomic, assign, readonly) NSUInteger channelCount;

/**
 * @brief Describe the requested PCM format. The bridge validates device support at admission.
 * @chinese 构造期望的 PCM 格式，设备桥受理时校验实际支持的音频格式。
 * @param sampleRateHz Sampling frequency in Hz / 采样率。
 * @param channelCount Number of channels / 声道数。
 * @return Immutable format / 不可变格式。
 */
+ (instancetype)formatWithSampleRateHz:(NSUInteger)sampleRateHz channelCount:(NSUInteger)channelCount;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

/**
 * @brief Settings for a recording, translation, or question on the device.
 * @chinese 设备录音、翻译或问答的场景选项，只读取当前场景对应的字段。
 */
@interface TSDeviceAISceneOptions : NSObject <NSCopying>

/** @brief The device or App supplying recording samples. @chinese 录音场景的音频提供方。 */
@property (nonatomic, assign, readonly) TSAIAudioRecordInputSource recordingSource;
/** @brief Translation mode, or Invalid outside translation. @chinese 翻译模式，其他场景为 Invalid。 */
@property (nonatomic, assign, readonly) TSAIVoiceTranslationMode translationMode;
/** @brief Optional device-selected agent identifier. @chinese 设备问答选定的智能体标识。 */
@property (nonatomic, copy, readonly, nullable) NSString *deviceAgentIdentifier;

/**
 * @brief Create recording options.
 * @chinese 创建录音选项。
 * @param source Party providing the audio / 录音音频提供方。
 * @return Immutable options / 不可变选项。
 */
+ (instancetype)recordingWithSource:(TSAIAudioRecordInputSource)source;
/**
 * @brief Create translation options.
 * @chinese 创建翻译选项。
 * @param mode Translation mode / 标准或对话翻译的发言方向。
 * @return Immutable options / 不可变选项。
 */
+ (instancetype)translationWithMode:(TSAIVoiceTranslationMode)mode;
/**
 * @brief Capture the agent identifier supplied by the device.
 * @chinese 保存设备给出的问答智能体标识。
 * @param identifier Device agent identifier / 设备智能体标识。
 * @return Immutable options / 不可变选项。
 */
+ (instancetype)questionWithDeviceAgentIdentifier:(NSString *)identifier;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

/**
 * @brief Cumulative text for one output stream in a device interaction.
 * @chinese 设备交互中某一路文本的累计快照。
 */
@interface TSDeviceAITextSnapshot : NSObject <NSCopying>

/** @brief Full text accumulated so far. @chinese 本轮此类型的累计全文。 */
@property (nonatomic, copy, readonly) NSString *fullText;
/** @brief Stream of text being updated. @chinese 提问、回答、原文或译文。 */
@property (nonatomic, assign, readonly) TSDeviceAITextKind type;
/** @brief Whether this completes the stream for the originating round. @chinese 是否为原轮次此路文字的终稿。 */
@property (nonatomic, assign, readonly, getter=isFinal) BOOL final;
/** @brief Zero-based originating Chat round. @chinese Chat 产生此文本的轮次，从 0 开始。 */
@property (nonatomic, assign, readonly) NSInteger roundIndex;

/**
 * @brief Create a snapshot for a single round or translation.
 * @chinese 创建单轮或翻译快照，轮号为 0。
 * @param fullText Cumulative text / 累计全文。
 * @param type Output text stream / 文本类型。
 * @param final Whether this is the final snapshot / 是否终稿。
 * @return Immutable snapshot / 不可变快照。
 */
+ (instancetype)snapshotWithFullText:(NSString *)fullText type:(TSDeviceAITextKind)type final:(BOOL)final;
/**
 * @brief Keep the originating Chat round when returning asynchronous text.
 * @chinese 异步返回 Chat 文字时保留其所属轮次，用于识别迟到文本。
 * @param fullText Cumulative text / 累计全文。
 * @param type Output text stream / 文本类型。
 * @param final Whether this is the final snapshot / 是否终稿。
 * @param roundIndex Zero-based Chat round / 当前交互中从 0 开始的问答轮次。
 * @return Immutable snapshot / 不可变快照。
 */
+ (instancetype)snapshotWithFullText:(NSString *)fullText type:(TSDeviceAITextKind)type
                               final:(BOOL)final roundIndex:(NSInteger)roundIndex;
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

/**
 * @brief Device requirements for a single watch-face preview.
 * @chinese 设备对一次表盘预览图的要求，客户从设备代理回调取得此对象。
 */
@interface TSDeviceAIWatchFaceImageRequest : NSObject <NSCopying>

/** @brief Preview revision in the originating interaction. @chinese 原交互内的预览版本。 */
@property (nonatomic, assign, readonly) NSUInteger revision;
/** @brief Prompt used to generate the image. @chinese 设备或已确认文字提供的提示词。 */
@property (nonatomic, copy, readonly) NSString *prompt;
/** @brief Width in pixels. @chinese 预览图宽度，单位为像素。 */
@property (nonatomic, assign, readonly) NSUInteger pixelWidth;
/** @brief Height in pixels. @chinese 预览图高度，单位为像素。 */
@property (nonatomic, assign, readonly) NSUInteger pixelHeight;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

NS_ASSUME_NONNULL_END
