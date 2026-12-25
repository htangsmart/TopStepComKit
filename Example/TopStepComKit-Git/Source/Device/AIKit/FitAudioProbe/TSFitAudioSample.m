//
//  TSFitAudioSample.m
//  TopStepComKit-Git_Example
//

#import "TSFitAudioSample.h"

#import <AVFoundation/AVFoundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <math.h>

static NSString * const TSFitAudioSampleErrorDomain = @"TSFitAudioSampleErrorDomain";
static NSString * const TSFitAudioTooLongMessage = @"音频超过 15 秒，请选择更短的文件。";
static const NSUInteger TSFitAudioSampleRate = 16000;
static const NSUInteger TSFitAudioMaximumSeconds = 15;
static const AVAudioFrameCount TSFitAudioBufferFrames = 4096;

typedef NS_ENUM(NSInteger, TSFitAudioSampleErrorCode) {
    TSFitAudioSampleErrorUnreadable = 1,
    TSFitAudioSampleErrorInvalidFormat,
    TSFitAudioSampleErrorTooLong,
    TSFitAudioSampleErrorEmpty,
    TSFitAudioSampleErrorConversion
};

// 界面只展示导入原因，底层文件或解码错误保留在原始错误链中。
static NSData *TSFitAudioImportFailure(NSError **error, TSFitAudioSampleErrorCode code,
                                     NSString *description, NSError *underlying) {
    if (error) {
        NSMutableDictionary *info = [@{NSLocalizedDescriptionKey: description} mutableCopy];
        if (underlying) info[NSUnderlyingErrorKey] = underlying;
        *error = [NSError errorWithDomain:TSFitAudioSampleErrorDomain code:code userInfo:info];
    }
    return nil;
}

@implementation TSFitAudioSample

#pragma mark - 公开方法

// 只打开可读的本地普通文件，调用方负责文件选择和访问授权。
+ (NSData *)readPCMFromURL:(NSURL *)url error:(NSError **)error {
    NSError *fileError = nil;
    NSNumber *regular = nil;
    if (!url.isFileURL || ![url getResourceValue:&regular forKey:NSURLIsRegularFileKey error:&fileError] ||
        !regular.boolValue) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorUnreadable,
                                       @"请选择可读取的本地音频文件。", fileError);
    }
    NSUInteger limit = TSFitAudioMaximumSeconds * TSFitAudioSampleRate * sizeof(int16_t);
    if ([url.pathExtension.lowercaseString isEqualToString:@"pcm"]) {
        return [self readRawPCMFromURL:url byteLimit:limit error:error];
    }
    AVAudioFile *file = [[AVAudioFile alloc] initForReading:url error:&fileError];
    if (!file) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorInvalidFormat,
                                       @"无法解码该文件，请检查文件或改选 WAV、M4A 等音频。", fileError);
    }
    return [self convertAudioFile:file byteLimit:limit error:error];
}

#pragma mark - 私有方法

// 原始 PCM 不含格式信息。最多读上限加一个字节，超长时拒绝整个文件。
+ (NSData *)readRawPCMFromURL:(NSURL *)url byteLimit:(NSUInteger)limit error:(NSError **)error {
    NSInputStream *stream = [NSInputStream inputStreamWithURL:url];
    if (!stream) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorUnreadable, @"无法打开 PCM 文件。", nil);
    }
    NSMutableData *data = [NSMutableData dataWithLength:limit + 1];
    uint8_t *bytes = data.mutableBytes;
    NSUInteger count = 0;
    [stream open];
    while (count < data.length) {
        NSInteger received = [stream read:bytes + count maxLength:data.length - count];
        if (received < 0) {
            NSError *readError = stream.streamError;
            [stream close];
            return TSFitAudioImportFailure(error, TSFitAudioSampleErrorUnreadable,
                                           @"读取 PCM 文件失败，请重新选择文件。", readError);
        }
        if (received == 0) break;
        count += (NSUInteger)received;
    }
    [stream close];
    if (count > limit) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorTooLong, TSFitAudioTooLongMessage, nil);
    }
    if (count == 0 || count % sizeof(int16_t) != 0) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorInvalidFormat,
                                       @"PCM 数据为空或采样不完整，请使用 16 kHz 单声道 Int16LE 文件。", nil);
    }
    data.length = count;
    return [data copy];
}

// 按实际解码帧数控制时长，避免依据容器声明的时长分配内存或截断尾帧。
+ (NSData *)convertAudioFile:(AVAudioFile *)file byteLimit:(NSUInteger)limit error:(NSError **)error {
    AVAudioFormat *source = file.processingFormat;
    if (!isfinite(source.sampleRate) || source.sampleRate < 1000 || source.sampleRate > 384000 ||
        source.channelCount == 0 || source.channelCount > 8) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorInvalidFormat,
                                       @"音频采样率或声道数超出范围，请选择 1–384 kHz、1–8 声道的音频。", nil);
    }
    // iOS 原生 Int16 为小端。交错单声道缓冲只包含连续的采样值。
    AVAudioFormat *target = [[AVAudioFormat alloc] initWithCommonFormat:AVAudioPCMFormatInt16
                                                            sampleRate:TSFitAudioSampleRate
                                                              channels:1 interleaved:YES];
    AVAudioConverter *converter = [[AVAudioConverter alloc] initFromFormat:source toFormat:target];
    AVAudioPCMBuffer *input = [[AVAudioPCMBuffer alloc] initWithPCMFormat:source frameCapacity:TSFitAudioBufferFrames];
    AVAudioPCMBuffer *output = [[AVAudioPCMBuffer alloc] initWithPCMFormat:target frameCapacity:TSFitAudioBufferFrames];
    if (!converter || !input || !output) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorConversion, @"无法转换该音频格式。", nil);
    }
    converter.downmix = YES;
    const double frameLimit = source.sampleRate * TSFitAudioMaximumSeconds;
    // 精确限制最后一次读取。部分系统越过文件末尾时返回 NO，且没有错误对象。
    const AVAudioFramePosition fileFrames = file.length;
    __block NSUInteger sourceFrames = 0;
    __block BOOL ended = NO;
    __block NSError *readError = nil;
    AVAudioConverterInputBlock provideInput = ^AVAudioBuffer *(AVAudioPacketCount packets,
                                                               AVAudioConverterInputStatus *status) {
        *status = AVAudioConverterInputStatus_EndOfStream;
        if (ended || readError || sourceFrames > frameLimit) return nil;
        AVAudioFrameCount requested = MIN(packets, input.frameCapacity);
        if (fileFrames > 0) {
            AVAudioFramePosition remaining = fileFrames - (AVAudioFramePosition)sourceFrames;
            if (remaining <= 0) {
                ended = YES;
                return nil;
            }
            requested = (AVAudioFrameCount)MIN(remaining, requested);
        }
        input.frameLength = 0;
        NSError *failure = nil;
        if (![file readIntoBuffer:input frameCount:requested error:&failure]) {
            if (![failure.domain isEqualToString:NSOSStatusErrorDomain] || failure.code != kAudioFileEndOfFileError) {
                readError = failure ?: [NSError errorWithDomain:TSFitAudioSampleErrorDomain
                    code:TSFitAudioSampleErrorUnreadable userInfo:@{NSLocalizedDescriptionKey: @"读取音频失败。"}];
                return nil;
            }
            ended = YES;
        }
        if (!input.frameLength) {
            ended = YES;
            return nil;
        }
        sourceFrames += input.frameLength;
        if (sourceFrames > frameLimit) return nil;
        *status = AVAudioConverterInputStatus_HaveData;
        return input;
    };

    NSMutableData *result = [NSMutableData data];
    while (YES) {
        output.frameLength = 0;
        NSError *conversionError = nil;
        AVAudioConverterOutputStatus status = [converter convertToBuffer:output error:&conversionError
                                                     withInputFromBlock:provideInput];
        if (readError) {
            return TSFitAudioImportFailure(error, TSFitAudioSampleErrorUnreadable,
                                           @"音频读取中断，请检查源文件。", readError);
        }
        NSUInteger size = output.frameLength * sizeof(int16_t);
        if (sourceFrames > frameLimit || size > limit - result.length) {
            return TSFitAudioImportFailure(error, TSFitAudioSampleErrorTooLong, TSFitAudioTooLongMessage, nil);
        }
        if (status == AVAudioConverterOutputStatus_Error) {
            return TSFitAudioImportFailure(error, TSFitAudioSampleErrorConversion,
                                           @"音频转换失败，请检查文件格式。", conversionError);
        }
        if (size) [result appendBytes:output.int16ChannelData[0] length:size];
        if (status == AVAudioConverterOutputStatus_EndOfStream || (!size && ended)) break;
        if (!size) {
            return TSFitAudioImportFailure(error, TSFitAudioSampleErrorConversion, @"未能继续转换音频。", nil);
        }
    }
    if (!result.length) {
        return TSFitAudioImportFailure(error, TSFitAudioSampleErrorEmpty, @"音频文件没有可播放的数据。", nil);
    }
    return [result copy];
}

@end
