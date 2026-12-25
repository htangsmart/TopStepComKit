//
//  TSFitAudioSample.h
//  TopStepComKit-Git_Example
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Imports a short local audio file for the Fit device playback test.
 * @chinese 为 Fit 设备播放测试导入本地短音频。
 */
@interface TSFitAudioSample : NSObject

/**
 * @brief Synchronously decodes at most 15 seconds of audio. Longer files are rejected.
 * @chinese 同步读取本地音频，超过 15 秒时拒绝导入。请在后台调用，期间保持文件访问权限。
 * @param url Readable local file. Raw .pcm must already be 16 kHz mono Int16LE.
 *            可读的本地文件。无头 .pcm 必须已是 16 kHz 单声道小端有符号 16 位格式。
 * @param error Receives the import error on failure. 失败时返回导入错误。
 * @return Headerless 16 kHz mono Int16LE data, or nil on failure.
 *         无文件头的 16 kHz 单声道 Int16LE 数据，失败返回 nil。
 */
+ (nullable NSData *)readPCMFromURL:(NSURL *)url error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
