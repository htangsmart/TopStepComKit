//
//  TSMetaFileUploadResumeStore.h
//  TopStepBleMetaKit
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Persistent per-device resume records for TP file upload.
 * @chinese TP 文件上传的按设备落盘断点记录，进程重启后仍可用于续传判定。
 *
 * @discussion
 * [EN]: Each record keeps the SHA-256 of the 1024-byte transmission header and the highest
 *       absolute offset this phone has handed to the device. The START acknowledgement carries
 *       no header fingerprint, so the record is the only proof of which header the device holds.
 *       Records are bounded in count and expire after a fixed lifetime. All methods are thread-safe.
 * [CN]: 每条记录保存 1024 字节传输头的 SHA-256 与本机已交给设备的最高绝对偏移。START 应答不含
 *       文件头指纹，记录是判断设备持有哪个文件头的唯一依据。记录数量有界并按固定时长过期，
 *       所有方法线程安全。
 */
@interface TSMetaFileUploadResumeStore : NSObject

/**
 * @brief Process-wide store backed by the SDK private directory.
 * @chinese 进程级共享实例，落盘在 SDK 私有目录。
 * @return EN: Shared store. CN: 共享实例。
 */
+ (instancetype)sharedInstance;

/**
 * @brief Create a store backed by the given file.
 * @chinese 以指定文件创建实例，初始化时同步加载并丢弃已过期记录。
 * @param fileURL EN: Property-list file; parent directories are created on first write.
 *                CN: plist 文件路径，首次写入时创建上级目录。
 * @param lifetime EN: Seconds a record stays valid after its last update.
 *                 CN: 记录自最后一次更新起的有效秒数。
 * @return EN: Store instance. CN: 实例。
 */
- (instancetype)initWithFileURL:(NSURL *)fileURL lifetime:(NSTimeInterval)lifetime NS_DESIGNATED_INITIALIZER;

/**
 * @brief Highest trusted absolute offset recorded for the device.
 * @chinese 该设备记录的可信偏移上界，即本机已开始发送的最后一帧的帧尾绝对偏移。
 * @param deviceIdentifier EN: Peripheral identity. CN: 外设标识。
 * @return EN: Offset, or nil when no valid record exists. CN: 偏移；无有效记录时为 nil。
 */
- (nullable NSNumber *)trustedOffsetForDevice:(nullable NSUUID *)deviceIdentifier;

/**
 * @brief Whether the device record was written for exactly this header.
 * @chinese 该设备的有效记录是否由完全相同的传输头写入。
 * @param deviceIdentifier EN: Peripheral identity. CN: 外设标识。
 * @param header EN: Current 1024-byte transmission header. CN: 本次的 1024 字节传输头。
 * @return EN: YES only when a valid record exists and its digest matches.
 *         CN: 仅当存在有效记录且摘要一致时为 YES。
 */
- (BOOL)recordForDevice:(nullable NSUUID *)deviceIdentifier matchesHeader:(NSData *)header;

/**
 * @brief Record the header and the end offset of the frame about to be sent.
 * @chinese 记录传输头与即将发送的帧尾偏移；内存立即生效，磁盘异步写入。
 * @param header EN: Current 1024-byte transmission header. CN: 本次的 1024 字节传输头。
 * @param trustedOffset EN: Absolute end offset of the frame about to be sent.
 *                      CN: 即将发送的帧尾绝对偏移。
 * @param deviceIdentifier EN: Peripheral identity; nil is ignored. CN: 外设标识，nil 时忽略。
 */
- (void)saveHeader:(NSData *)header trustedOffset:(uint32_t)trustedOffset
         forDevice:(nullable NSUUID *)deviceIdentifier;

/**
 * @brief Drop the device record and wait until the removal is on disk.
 * @chinese 删除该设备的记录并等待落盘，用于设备文件头即将被替换或事务已结束的时刻。
 * @param deviceIdentifier EN: Peripheral identity; nil is ignored. CN: 外设标识，nil 时忽略。
 */
- (void)removeRecordForDevice:(nullable NSUUID *)deviceIdentifier;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

@end

NS_ASSUME_NONNULL_END
