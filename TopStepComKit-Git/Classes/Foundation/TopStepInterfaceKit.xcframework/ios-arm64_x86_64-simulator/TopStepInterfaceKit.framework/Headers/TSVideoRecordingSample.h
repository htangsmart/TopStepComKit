#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Encoded media formats delivered during video recording.
 * @chinese 普通录像交付的媒体样本格式。
 */
typedef NS_ENUM(NSUInteger, TSVideoRecordingSampleType) {
    /**
     * @brief One JPEG video frame.
     * @chinese 一帧 JPEG 视频图像。
     */
    TSVideoRecordingSampleTypeJPEG,
    /**
     * @brief One encoded Opus audio packet.
     * @chinese 一个 Opus 编码音频包。
     */
    TSVideoRecordingSampleTypeOpus,
};

/**
 * @brief An immutable recording sample with a presentation timestamp.
 * @chinese 带呈现时间戳的不可变录像样本。
 *
 * @discussion
 * [EN]: Each sample holds one video frame or audio packet. You can retain it after the recording callback returns.
 * [CN]: 每个样本包含一帧视频图像或一个音频包。录像回调结束后，调用方仍可持有并使用该样本。
 */
@interface TSVideoRecordingSample : NSObject

/**
 * @brief Encoding of the sample payload.
 * @chinese 样本数据的编码格式。
 *
 * @discussion
 * [EN]: Use this value to choose how to decode data.
 * [CN]: 使用此值选择 data 对应的解码方式。
 *
 * @note
 * [EN]: TSVideoRecordingSampleTypeJPEG identifies a video frame. TSVideoRecordingSampleTypeOpus identifies an audio packet.
 * [CN]: TSVideoRecordingSampleTypeJPEG 表示视频帧，TSVideoRecordingSampleTypeOpus 表示音频包。
 */
@property (nonatomic, assign, readonly) TSVideoRecordingSampleType type;

/**
 * @brief Encoded bytes of one recording sample.
 * @chinese 单个录像样本的编码数据。
 *
 * @discussion
 * [EN]: A JPEG sample contains one complete image. An Opus sample contains one audio packet with its identification
 *       header supplied separately in opusHead.
 * [CN]: JPEG 样本包含一帧完整图像。Opus 样本包含一个音频包，其标识头由 opusHead 单独提供。
 *
 * @note
 * [EN]: The data is nonempty and is copied at initialization, so the caller can reuse its input buffer.
 * [CN]: 数据长度大于零。初始化时会复制传入的数据，调用方可在初始化后复用原缓冲区。
 */
@property (nonatomic, copy, readonly) NSData *data;

/**
 * @brief Presentation timestamp of the sample.
 * @chinese 样本的呈现时间戳。
 *
 * @discussion
 * [EN]: Measured in microseconds from the start of this recording. Audio and video use the same timeline.
 * [CN]: 以本次录像起点为基准，单位为微秒。音频和视频共用同一时间轴。
 *
 * @note
 * [EN]: The timestamp is nonnegative. Zero denotes the start of the recording.
 * [CN]: 时间戳大于或等于 0，0 表示本次录像的起点。
 */
@property (nonatomic, assign, readonly) int64_t presentationTimeUs;

/**
 * @brief Opus identification header for the sample's audio stream.
 * @chinese 样本所属音频流的 Opus 标识头。
 *
 * @discussion
 * [EN]: Contains the stream configuration, including the channel count and the number of initial samples to skip.
 * [CN]: 包含音频流的配置信息，包括声道数和解码时需从开头跳过的采样数。
 *
 * @note
 * [EN]: Present for every Opus sample and nil for JPEG samples.
 * [CN]: 每个 Opus 样本均提供此标识头，JPEG 样本的此属性为 nil。
 */
@property (nonatomic, copy, readonly, nullable) NSData *opusHead;

/**
 * @brief Exclusive end of playable audio in 48 kHz frames after pre-skip, when provided.
 * @chinese 设备给出尾部边界时，表示去掉预跳过后可播放的音频总帧数，采样率为 48 kHz。
 */
@property (nonatomic, copy, readonly, nullable) NSNumber *audioEndFrame;

/**
 * @brief Creates an immutable sample from encoded data and its presentation timestamp.
 * @chinese 使用编码数据及其呈现时间戳创建不可变录像样本。
 *
 * @param type
 * EN: TSVideoRecordingSampleTypeJPEG for a video frame or TSVideoRecordingSampleTypeOpus for an audio packet.
 * CN: 视频帧传 TSVideoRecordingSampleTypeJPEG，音频包传 TSVideoRecordingSampleTypeOpus。
 *
 * @param data
 * EN: One complete JPEG image with its start and end markers, or one nonempty Opus audio packet.
 * CN: 一帧包含起始和结束标记的完整 JPEG 图像，或一个非空的 Opus 音频包。
 *
 * @param presentationTimeUs
 * EN: Nonnegative presentation time in microseconds from the start of this recording.
 * CN: 相对本次录像起点的呈现时间，单位为微秒，取值大于或等于 0。
 *
 * @param opusHead
 * EN: Pass nil for JPEG. For Opus, supply the stream's identification header, at least 19 bytes long
 *     and beginning with the eight ASCII bytes of "OpusHead".
 * CN: JPEG 样本须传 nil。Opus 样本须传所属流的标识头，长度至少为 19 字节，
 *     且前 8 字节为 ASCII 字符串“OpusHead”。
 *
 * @return
 * EN: The initialized sample, or nil if the type, data, timestamp or header fails validation.
 * CN: 返回初始化后的样本。若类型、数据、时间戳或标识头未通过校验，则返回 nil。
 */
- (nullable instancetype)initWithType:(TSVideoRecordingSampleType)type
                                 data:(NSData *)data
                   presentationTimeUs:(int64_t)presentationTimeUs
                             opusHead:(nullable NSData *)opusHead;

/**
 * @brief Creates a sample with an optional audio trimming boundary.
 * @chinese 创建可携带音频尾部裁剪边界的样本。
 * @param type Encoded media type. 编码类型。
 * @param data Complete encoded packet. 完整编码包。
 * @param presentationTimeUs Start time in microseconds. 微秒起始时间。
 * @param opusHead Audio identification header. 音频标识头。
 * @param audioEndFrame Exclusive end frame or nil. 音频结束帧位置或 nil。
 * @return An immutable sample, or nil for invalid input. 不可变样本，输入无效时返回 nil。
 */
- (nullable instancetype)initWithType:(TSVideoRecordingSampleType)type
                                 data:(NSData *)data
                   presentationTimeUs:(int64_t)presentationTimeUs
                             opusHead:(nullable NSData *)opusHead
                        audioEndFrame:(nullable NSNumber *)audioEndFrame NS_DESIGNATED_INITIALIZER;

/**
 * @brief Default initialization is unavailable.
 * @chinese 此类型不支持默认初始化。
 *
 * @return
 * EN: Unavailable. Create a sample with initWithType:data:presentationTimeUs:opusHead:.
 * CN: 此方法不可用。请使用 initWithType:data:presentationTimeUs:opusHead: 创建样本。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Construction with new is unavailable.
 * @chinese 此类型不支持通过 new 创建实例。
 *
 * @return
 * EN: Unavailable. Allocate the sample and call initWithType:data:presentationTimeUs:opusHead:.
 * CN: 此方法不可用。请先调用 alloc，再调用 initWithType:data:presentationTimeUs:opusHead:。
 */
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
