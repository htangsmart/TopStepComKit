#import <TopStepInterfaceKit/TSVideoRecordInterface.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Decodes the Ogg payload of one ordinary glasses recording.
 * @chinese 解析同一轮眼镜普通录像的 Ogg 载荷，每轮创建一个实例并在同一串行队列上使用。
 */
@interface TSBudsRecordingStreamDecoder : NSObject

/// @brief Both logical streams ended with complete samples.
/// @chinese 音视频均已交付有效样本并收到各自结束页。
@property (nonatomic, assign, readonly, getter=isFinished) BOOL finished;

/**
 * @brief Append ordered Ogg bytes after BLE reassembly. Samples are delivered synchronously.
 * @chinese 追加本轮已去除传输头的有序数据，样本同步交付，输入可跨 Ogg 页边界。
 * @param payload Bytes beginning at BOS on the first call. 首次输入从流起点开始。
 * @param sampleHandler Receives immutable samples on the calling queue. 在调用队列交付不可变样本。
 * @param error Terminal format or transport discontinuity error. 数据损坏或缺失时返回终止错误。
 * @return YES if all available complete pages were accepted. 已接收的完整页均有效时返回 YES。
 */
- (BOOL)appendPayload:(NSData *)payload sampleHandler:(TSVideoRecordingSampleBlock)sampleHandler
                error:(NSError * _Nullable * _Nullable)error;

@end

NS_ASSUME_NONNULL_END
