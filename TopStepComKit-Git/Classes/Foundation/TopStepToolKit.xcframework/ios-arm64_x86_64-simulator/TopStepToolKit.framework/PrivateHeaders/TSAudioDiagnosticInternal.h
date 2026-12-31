//
//  TSAudioDiagnosticInternal.h
//  TopStepToolKit
//
//  Created by 磐石 on 2026/12/30.
//
//  仅供 ToolKit 内部和单元测试使用，不随公开头文件导出。
//

#import <Foundation/Foundation.h>
#import <TopStepToolKit/TSAudioDiagnosticManager.h>
#import <TopStepToolKit/TSAudioDiagnosticWriter.h>
#import <TopStepToolKit/TSLogPrinter.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Retention of a diagnostic file group in seconds.
 * @chinese 诊断文件组的保留时长（秒）。
 */
FOUNDATION_EXPORT NSTimeInterval const TSAudioDiagnosticRetentionInterval;

/**
 * @brief Total byte limit of all diagnostic files.
 * @chinese 全部诊断文件的总字节上限。
 */
FOUNDATION_EXPORT unsigned long long const TSAudioDiagnosticStorageByteLimit;

/**
 * @brief Byte limit of queued deltas.
 * @chinese 待写增量的字节上限。
 */
FOUNDATION_EXPORT NSUInteger const TSAudioDiagnosticPendingByteLimit;

/**
 * @brief Unit limit of queued deltas.
 * @chinese 待写增量的单元数上限。
 */
FOUNDATION_EXPORT NSUInteger const TSAudioDiagnosticPendingUnitLimit;

/**
 * @brief Byte limit shared by all pending full inputs.
 * @chinese 所有待处理全量输入共享的字节上限。
 */
FOUNDATION_EXPORT NSUInteger const TSAudioDiagnosticFullSourceByteLimit;

/**
 * @brief Byte limit of one volume including its container.
 * @chinese 单卷含封装的字节上限。
 */
FOUNDATION_EXPORT unsigned long long const TSAudioDiagnosticVolumeByteLimit;

/**
 * @brief Lifecycle of one diagnostic capture
 * @chinese 单段诊断采音的生命周期
 */
typedef NS_ENUM(NSUInteger, TSAudioDiagnosticWriterState) {
    /// 等待首个有效单元
    TSAudioDiagnosticWriterStatePending,
    /// 写入中
    TSAudioDiagnosticWriterStateWriting,
    /// 换卷中
    TSAudioDiagnosticWriterStateRolling,
    /// 正常收尾中
    TSAudioDiagnosticWriterStateFinishing,
    /// 已归档
    TSAudioDiagnosticWriterStateComplete,
    /// 本段跳过，没有文件
    TSAudioDiagnosticWriterStateSkipped,
    /// 已停止，只保留已写前缀
    TSAudioDiagnosticWriterStateInterrupted
};

/**
 * @brief Internal logging state used to control local audio diagnostics.
 * @chinese 控制音频诊断本地保存的内部日志状态。
 */
@interface TSLogPrinter ()

/**
 * @brief Token for the current capture generation, or nil unless both switches are active.
 * @chinese 当前采集代次的标识，日志和音频诊断开关未同时生效时为 nil。
 */
@property (atomic, strong, readonly, nullable) NSUUID *audioCaptureToken;

@end

/**
 * @brief Internal state and operations for managing audio captures and local files.
 * @chinese 管理音频采集与本地诊断文件的内部状态和操作。
 */
@interface TSAudioDiagnosticManager ()

/**
 * @brief Serial queue for file handles, file groups, cleanup and storage accounting.
 * @chinese 串行管理文件句柄、文件组、清理任务和存储用量的队列。
 */
@property (nonatomic, strong) dispatch_queue_t fileQueue;

/**
 * @brief Lock protecting writer registration, input closure and resource reservations.
 * @chinese 仅用于保护写入器登记、输入关闭和资源预留的锁。
 */
@property (nonatomic, strong) NSLock *admissionLock;

/**
 * @brief Writers that have not closed, keyed by capture identifier.
 * @chinese 按采音标识索引的未关闭写入器。
 */
@property (nonatomic, strong) NSMutableDictionary<NSUUID *, TSAudioDiagnosticWriter *> *activeWriters;

/**
 * @brief File manager for creating directories, renaming files and removing files.
 * @chinese 用于创建目录、重命名和删除文件的文件管理器。
 */
@property (nonatomic, strong) NSFileManager *fileManager;

/**
 * @brief Documents directory containing the diagnostic directories.
 * @chinese 存放全部诊断目录的 Documents 目录。
 */
@property (nonatomic, copy) NSURL *documentsURL;

/**
 * @brief Clock used to determine capture start times and file retention.
 * @chinese 用于确定采音开始时间和文件保留期限的时钟。
 */
@property (nonatomic, copy) NSDate *(^nowProvider)(void);

/**
 * @brief Legacy directories relative to Documents that no longer receive writes and can be cleaned.
 * @chinese 已停止写入且可参与清理的旧目录，路径相对 Documents。
 */
@property (nonatomic, copy) NSSet<NSString *> *retiredLegacyDirectories;

/**
 * @brief Total bytes reserved for queued audio increments.
 * @chinese 待写增量音频预留的总字节数。
 */
@property (nonatomic, assign) NSUInteger pendingDeltaBytes;

/**
 * @brief Number of queued audio increments.
 * @chinese 待写增量音频的单元数。
 */
@property (nonatomic, assign) NSUInteger pendingDeltaCount;

/**
 * @brief Bytes reserved for pending full audio inputs.
 * @chinese 待处理的全量音频输入预留的字节数。
 */
@property (nonatomic, assign) NSUInteger pendingFullSourceBytes;

/**
 * @brief Total size in bytes of known diagnostic files, accessed only on the file queue.
 * @chinese 已知诊断文件的总字节数，仅在文件队列访问。
 */
@property (nonatomic, assign) unsigned long long storedByteCount;

/**
 * @brief Whether the stored byte count is based on a file system scan.
 * @chinese 已用字节数是否基于实际文件扫描。
 */
@property (nonatomic, assign) BOOL inventoryReady;

/**
 * @brief Create a manager without accessing the file system during initialization.
 * @chinese 使用指定依赖创建管理器，初始化时不访问文件系统。
 *
 * @param documentsURL
 * EN: Documents directory for diagnostic files.
 * CN: 存放诊断文件的 Documents 目录。
 *
 * @param fileManager
 * EN: File manager for directory and file operations.
 * CN: 用于目录和文件操作的文件管理器。
 *
 * @param nowProvider
 * EN: Block that supplies the current time.
 * CN: 提供当前时间的回调。
 *
 * @return
 * EN: A manager using the supplied directory, file manager and clock.
 * CN: 使用指定目录、文件管理器和时钟的管理器实例。
 */
- (instancetype)initWithDocumentsURL:(NSURL *)documentsURL
                         fileManager:(NSFileManager *)fileManager
                         nowProvider:(NSDate *(^)(void))nowProvider;

/**
 * @brief Schedule the initial cleanup once, even if audio diagnostics are disabled.
 * @chinese 仅调度一次初始清理，关闭音频诊断时也会执行。
 */
- (void)scheduleInitialCleanup;

/**
 * @brief Stop accepting input for all writers of the retired capture generation and close them asynchronously.
 * @chinese 停止接收已撤销采集代次的输入，并异步关闭对应写入器。
 *
 * @param retiredToken
 * EN: Token identifying the retired capture generation.
 * CN: 已撤销的采集代次标识。
 */
- (void)invalidateWritersForCaptureToken:(NSUUID *)retiredToken;

/**
 * @brief Reserve one queued audio increment while holding admissionLock.
 * @chinese 在调用方持有 admissionLock 时为一个增量音频单元预留额度。
 *
 * @param byteCount
 * EN: Number of bytes to reserve.
 * CN: 待预留的字节数。
 *
 * @return
 * EN: YES if the byte and unit limits both allow the reservation.
 * CN: 字节数和单元数均未超限且预留成功时返回 YES。
 */
- (BOOL)reserveDeltaBytes:(NSUInteger)byteCount;

/**
 * @brief Release the reservation for a processed audio increment.
 * @chinese 归还已处理增量音频单元的预留额度。
 *
 * @param byteCount
 * EN: Number of bytes originally reserved for this unit.
 * CN: 此前为该单元预留的字节数。
 */
- (void)releaseDeltaBytes:(NSUInteger)byteCount;

/**
 * @brief Reserve a full audio input while holding admissionLock.
 * @chinese 在调用方持有 admissionLock 时为全量音频输入预留额度。
 *
 * @param length
 * EN: Original size of the full input in bytes.
 * CN: 全量输入的原始字节数。
 *
 * @return
 * EN: YES if the length is nonzero and fits in the remaining quota.
 * CN: 长度非零且剩余额度足够时返回 YES。
 */
- (BOOL)reserveFullSourceOfLength:(NSUInteger)length;

/**
 * @brief Release the reservation for a full audio input.
 * @chinese 归还全量音频输入的预留额度。
 *
 * @param length
 * EN: Original number of bytes reserved.
 * CN: 此前预留的原始字节数。
 */
- (void)releaseFullSourceOfLength:(NSUInteger)length;

/**
 * @brief Locate the capture directory and create it if needed.
 * @chinese 获取采音目录，按需创建。
 *
 * @param platform
 * EN: Device platform that supplied the audio.
 * CN: 提供音频的设备平台。
 *
 * @param scene
 * EN: Capture scene on that platform.
 * CN: 该平台的采音场景。
 *
 * @return
 * EN: The directory URL, or nil if it cannot be used safely.
 * CN: 目录地址，无法安全使用时返回 nil。
 */
- (nullable NSURL *)directoryForPlatform:(TSAudioDiagnosticPlatform)platform
                                   scene:(TSAudioDiagnosticScene)scene;

/**
 * @brief Check the storage quota and run cleanup if necessary.
 * @chinese 检查全局存储额度，必要时执行清理。
 *
 * @param bytes
 * EN: Number of bytes about to be written.
 * CN: 即将写入的字节数。
 *
 * @return
 * EN: YES if the additional bytes fit within the total storage limit.
 * CN: 剩余存储额度可以容纳待写数据时返回 YES。
 */
- (BOOL)makeRoomForAdditionalBytes:(unsigned long long)bytes;

/**
 * @brief Rescan files, remove expired groups and evict the oldest inactive groups as needed.
 * @chinese 重新扫描文件并清理过期组，空间不足时从最早的非活动组开始清理。
 *
 * @param bytes
 * EN: Additional bytes to accommodate after cleanup.
 * CN: 清理后需容纳的新增字节数。
 */
- (void)cleanExpiredGroupsAndReserveBytes:(unsigned long long)bytes;

/**
 * @brief Group recognized diagnostic files without following symbolic links.
 * @chinese 按标识归集已识别的诊断文件，不跟随符号链接。
 *
 * @return
 * EN: File URLs indexed by group identifier.
 * CN: 以分组标识为键的文件地址列表。
 */
- (NSDictionary<NSString *, NSArray<NSURL *> *> *)diagnosticFileGroups;

/**
 * @brief Determine the diagnostic group of a regular file.
 * @chinese 确定普通文件所属的诊断文件组。
 *
 * @param fileURL
 * EN: File to classify.
 * CN: 待识别的文件地址。
 *
 * @return
 * EN: The group key, or nil for unrecognized files and nonregular entries.
 * CN: 分组标识，无法识别或并非普通文件时返回 nil。
 */
- (nullable NSString *)groupKeyForRegularFile:(NSURL *)fileURL;

/**
 * @brief Check whether a writer is using a volume.
 * @chinese 检查指定分卷是否正在写入。
 *
 * @param fileURL
 * EN: Volume to inspect.
 * CN: 待检查的分卷地址。
 *
 * @return
 * EN: YES if an active writer owns the volume.
 * CN: 分卷正由活动写入器持有时返回 YES。
 */
- (BOOL)isActiveVolumeAtURL:(NSURL *)fileURL;

/**
 * @brief Remove the regular files of an inactive group.
 * @chinese 删除非活动组中的普通文件。
 *
 * @param fileURLs
 * EN: Files belonging to the group.
 * CN: 该组的文件地址列表。
 *
 * @return
 * EN: NO if an existing entry cannot be removed or must be retained.
 * CN: 存在无法删除或必须保留的文件时返回 NO。
 */
- (BOOL)removeInactiveGroup:(NSArray<NSURL *> *)fileURLs;

/**
 * @brief Unregister a closed writer and refresh storage usage if needed.
 * @chinese 注销已关闭的写入器，必要时重新统计存储用量。
 *
 * @param writer
 * EN: Writer that has finished closing.
 * CN: 已完成关闭操作的写入器。
 */
- (void)writerDidClose:(TSAudioDiagnosticWriter *)writer;

@end

/**
 * @brief Internal state and file operations for a single diagnostic audio capture.
 * @chinese 管理单段诊断音频的内部状态和分卷文件操作。
 */
@interface TSAudioDiagnosticWriter ()

/**
 * @brief Owning manager.
 * @chinese 所属管理器。
 */
@property (nonatomic, weak) TSAudioDiagnosticManager *manager;

/**
 * @brief Identifier of this capture.
 * @chinese 本段采音标识。
 */
@property (nonatomic, strong) NSUUID *captureIdentifier;

/**
 * @brief Token read when the capture began.
 * @chinese 采音开始时读取的代次。
 */
@property (nonatomic, strong) NSUUID *captureToken;

/**
 * @brief Platform of this capture.
 * @chinese 本段所属平台。
 */
@property (nonatomic, assign) TSAudioDiagnosticPlatform platform;

/**
 * @brief Scene of this capture.
 * @chinese 本段所属场景。
 */
@property (nonatomic, assign) TSAudioDiagnosticScene scene;

/**
 * @brief File format of this capture.
 * @chinese 本段文件格式。
 */
@property (nonatomic, assign) TSAudioDiagnosticFormat format;

/**
 * @brief Lifecycle state. Access only on the file queue.
 * @chinese 生命周期状态，仅在文件队列访问。
 */
@property (nonatomic, assign) TSAudioDiagnosticWriterState state;

/**
 * @brief Start time used in every volume name.
 * @chinese 各卷文件名共用的开始时间。
 */
@property (nonatomic, copy) NSDate *captureStartDate;

/**
 * @brief Number of the current volume, starting at 1.
 * @chinese 当前卷号，从 1 开始。
 */
@property (nonatomic, assign) NSUInteger volumeIndex;

/**
 * @brief No more input is accepted. Protected by admissionLock.
 * @chinese 不再接收输入，由 admissionLock 保护。
 */
@property (nonatomic, assign) BOOL inputSealed;

/**
 * @brief Queued work must be dropped. Protected by admissionLock.
 * @chinese 已排队任务须作废，由 admissionLock 保护。
 */
@property (nonatomic, assign) BOOL invalidated;

/**
 * @brief Volume being written.
 * @chinese 正在写入的卷。
 */
@property (nonatomic, copy, nullable) NSURL *fileURL;

/**
 * @brief Handle of the volume being written.
 * @chinese 正在写入的卷句柄。
 */
@property (nonatomic, strong, nullable) NSFileHandle *fileHandle;

/**
 * @brief Bytes written to the current volume.
 * @chinese 当前卷已写字节数。
 */
@property (nonatomic, assign) unsigned long long fileByteCount;

/**
 * @brief Payload bytes written in the whole capture.
 * @chinese 整段已写载荷字节数。
 */
@property (nonatomic, assign) uint64_t payloadByteCount;

/**
 * @brief Packets or blocks written in the whole capture.
 * @chinese 整段已写包数或块数。
 */
@property (nonatomic, assign) uint64_t writtenUnitCount;

/**
 * @brief Ogg stream serial of the current volume.
 * @chinese 当前卷的 Ogg 流序列号。
 */
@property (nonatomic, assign) uint32_t streamSerial;

/**
 * @brief Next Ogg page sequence of the current volume.
 * @chinese 当前卷的下一个 Ogg 页序号。
 */
@property (nonatomic, assign) uint32_t pageSequence;

/**
 * @brief Ogg granule position in the current volume.
 * @chinese 当前分卷的 Ogg 颗粒位置。
 */
@property (nonatomic, assign) uint64_t granulePosition;

/**
 * @brief File offset of the last audio page.
 * @chinese 最后一个音频页在文件中的偏移。
 */
@property (nonatomic, assign) unsigned long long lastPageOffset;

/**
 * @brief Bytes of the last audio page.
 * @chinese 最后一个音频页的内容。
 */
@property (nonatomic, copy, nullable) NSData *lastOggPage;

/**
 * @brief Create a writer for the manager to register.
 * @chinese 创建由管理器登记的诊断音频写入器。
 *
 * @param manager
 * EN: Manager that owns the writer.
 * CN: 持有该写入器的管理器。
 *
 * @param platform
 * EN: Device platform that provides the audio.
 * CN: 提供音频的设备平台。
 *
 * @param scene
 * EN: Scene in which the device captures audio.
 * CN: 设备采音的业务场景。
 *
 * @param format
 * EN: File format used for this capture.
 * CN: 本段采音的文件格式。
 *
 * @param captureIdentifier
 * EN: Unique identifier for this capture.
 * CN: 本段采音的唯一标识。
 *
 * @param captureToken
 * EN: Capture generation token obtained when recording started.
 * CN: 采音开始时读取的采集代次标识。
 *
 * @return
 * EN: A writer waiting for the first audio unit.
 * CN: 等待首个音频单元的写入器。
 */
- (instancetype)initWithManager:(TSAudioDiagnosticManager *)manager
                       platform:(TSAudioDiagnosticPlatform)platform
                          scene:(TSAudioDiagnosticScene)scene
                         format:(TSAudioDiagnosticFormat)format
              captureIdentifier:(NSUUID *)captureIdentifier
                   captureToken:(NSUUID *)captureToken;

/**
 * @brief Check on the file queue whether this capture may still write to disk.
 * @chinese 在文件队列上检查本段采音是否仍允许写入文件。
 *
 * @return
 * EN: YES if file writes are still permitted.
 * CN: 仍允许写入文件时返回 YES。
 */
- (BOOL)canSubmitWrite;

/**
 * @brief Get the size of the container header for one volume.
 * @chinese 获取单个分卷的封装头大小。
 *
 * @return
 * EN: Size of the header in bytes.
 * CN: 封装头占用的字节数。
 */
- (NSUInteger)volumeHeaderByteCount;

/**
 * @brief Close the capture once on the file queue.
 * @chinese 仅在文件队列中关闭本段采音，重复调用无效。
 *
 * @param completeInput
 * EN: YES for a normal end of input, NO for an interruption.
 * CN: 输入正常结束时传 YES，中断时传 NO。
 */
- (void)closeWithCompleteInput:(BOOL)completeInput;

@end

NS_ASSUME_NONNULL_END
