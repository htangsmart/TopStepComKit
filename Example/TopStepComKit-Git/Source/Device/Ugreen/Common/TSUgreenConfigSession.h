//
//  TSUgreenConfigSession.h
//  TopStepComKit_Example
//
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Fields included in every UGREEN configuration write and readback.
 * @chinese 绿联整包写入和回读核对的五项配置。
 */
typedef NS_ENUM(NSInteger, TSUgreenField) {
    /**
     * @brief Desktop mode switch.
     * @chinese 桌面模式开关。
     */
    TSUgreenFieldDesktopMode = 0,
    /**
     * @brief Triple-press action.
     * @chinese 三击触发的功能。
     */
    TSUgreenFieldTriplePress,
    /**
     * @brief Pages with the always-on display enabled.
     * @chinese 启用常亮显示的页面。
     */
    TSUgreenFieldAlwaysOnPages,
    /**
     * @brief Music player theme.
     * @chinese 音乐播放器主题。
     */
    TSUgreenFieldPlayerTheme,
    /**
     * @brief Shared color palette index for real-time danmaku.
     * @chinese 实时弹幕的全局色表索引。
     */
    TSUgreenFieldDanMuColorIndex,
};

/**
 * @brief Progress and final outcomes of one serialized settings transaction.
 * @chinese 一次绿联串行保存的执行阶段及最终结果。
 */
typedef NS_ENUM(NSInteger, TSUgreenSaveStep) {
    /**
     * @brief Reading the device configuration before merging edits.
     * @chinese 合并修改前正在读取设备配置。
     */
    TSUgreenSaveStepPrefetching,
    /**
     * @brief Writing the merged configuration.
     * @chinese 正在写入合并后的整包配置。
     */
    TSUgreenSaveStepWriting,
    /**
     * @brief Reading back all fields after a successful write.
     * @chinese 写入成功后正在回读全部字段。
     */
    TSUgreenSaveStepVerifying,
    /**
     * @brief All fields match the requested configuration.
     * @chinese 回读字段与请求值全部一致。
     */
    TSUgreenSaveStepVerified,
    /**
     * @brief One or more fields differ from the requested values.
     * @chinese 至少一项回读值与请求值不同。
     */
    TSUgreenSaveStepMismatch,
    /**
     * @brief The connection or configuration entry is no longer current.
     * @chinese 原连接或配置入口已失效。
     */
    TSUgreenSaveStepInvalidated,
    /**
     * @brief The initial read failed and no write was sent.
     * @chinese 预读失败，未发出写入指令。
     */
    TSUgreenSaveStepPrefetchFailed,
    /**
     * @brief Unrecognized values prevent a safe full write.
     * @chinese 存在无法识别的字段值，已停止整包写入。
     */
    TSUgreenSaveStepUnknownFields,
    /**
     * @brief The request was rejected before writing.
     * @chinese 请求在写入前被拒绝。
     */
    TSUgreenSaveStepRejected,
    /**
     * @brief The write outcome requires a fresh device read.
     * @chinese 写入结果不确定，需要重新读取设备。
     */
    TSUgreenSaveStepUncertain,
    /**
     * @brief The command succeeded but the verification read failed.
     * @chinese 写入指令成功，后续回读失败。
     */
    TSUgreenSaveStepVerificationFailed,
};

/**
 * @brief Reports the progress and final outcome of a save on the main thread.
 * @chinese 在主线程报告保存进度和最终结果。
 *
 * @param step
 * EN: A read, write or verification stage, followed by a single terminal outcome.
 * CN: 预读、写入或回读阶段，最后仅报告一次终态。
 *
 * @param error
 * EN: Original request error, or nil when the step produced no error.
 * CN: 请求返回的原始错误，本阶段无错误时为 nil。
 */
typedef void (^TSUgreenSaveProgressBlock)(TSUgreenSaveStep step, NSError *_Nullable error);

/**
 * @brief Coordinates one editor's reads and serializes saves for the entire connection.
 * @chinese 管理一个编辑页的读取，并在同一连接的全部页面之间串行保存。
 *
 * @discussion
 * [EN]: Use on the main thread. A failed verification or an uncertain write requires a fresh read.
 * [CN]: 在主线程使用。回读失败或写入结果不确定时，所有旧草稿都需要重新读取设备后再确认。
 */
@interface TSUgreenConfigSession : NSObject

/**
 * @brief Settings fetched immediately before writing.
 * @chinese 保存前预读到的配置。
 *
 * @discussion
 * [EN]: The merge uses this snapshot as the source of all unedited fields.
 * [CN]: 合并时从这份快照保留所有未编辑字段。
 *
 * @note
 * [EN]: Nil until the prefetch succeeds. Treat this snapshot as immutable.
 * [CN]: 预读成功前为 nil。请勿修改此快照。
 */
@property (nonatomic, strong, readonly, nullable) TSUgreenConfigModel *latest;

/**
 * @brief Complete configuration submitted to the device.
 * @chinese 向设备提交的完整配置。
 *
 * @discussion
 * [EN]: Contains only the user's changes merged into the latest device data.
 * [CN]: 在预读值上仅覆盖用户修改的字段，用于逐项核对回读。
 *
 * @note
 * [EN]: Nil until the write stage. Treat this snapshot as immutable.
 * [CN]: 进入写入阶段前为 nil。请勿修改此快照。
 */
@property (nonatomic, strong, readonly, nullable) TSUgreenConfigModel *sent;

/**
 * @brief Actual settings returned by the verification read.
 * @chinese 写入后回读到的设备实值。
 *
 * @discussion
 * [EN]: The editor adopts these values even when they differ from the submitted values.
 * [CN]: 即使与请求不一致，编辑页也应采用这里的设备实值。
 *
 * @note
 * [EN]: Nil until verification returns a configuration. Treat this snapshot as immutable.
 * [CN]: 回读成功前为 nil。请勿修改此快照。
 */
@property (nonatomic, strong, readonly, nullable) TSUgreenConfigModel *actual;

/**
 * @brief Whether a successful fresh read is required before saving.
 * @chinese 是否必须重新读取设备才能保存。
 *
 * @discussion
 * [EN]: A write with unknown outcome invalidates drafts from every editor on this connection.
 * [CN]: 同一连接任一页面的写入结果不确定时，其他页面原有的草稿也不能继续提交。
 *
 * @note
 * [EN]: Initially YES. Only a successful explicit read of supported fields can clear it.
 * [CN]: 初始为 YES。主动读取成功且配置字段可写后才允许保存。
 */
@property (nonatomic, assign, readonly) BOOL requiresReload;

/**
 * @brief Bind an editor to a connection and the corresponding device entry.
 * @chinese 将编辑页绑定到当前连接及该连接的绿联入口。
 *
 * @param interface
 * EN: UGREEN entry for this device.
 * CN: 当前设备的绿联配置入口。
 *
 * @param generation
 * EN: Connection generation shared by all editors of the same device session.
 * CN: 同一次设备连接的所有编辑页共用的代次。
 *
 * @param isCurrent
 * EN: Checks that the page, device and entry still belong to this connection.
 * CN: 检查页面、设备和入口是否仍属于原连接。
 *
 * @return
 * EN: An editor session that needs an initial read.
 * CN: 需要首次读取配置的编辑会话。
 */
- (instancetype)initWithInterface:(id<TSUgreenInterface>)interface
                       generation:(NSUInteger)generation
                        isCurrent:(BOOL (^)(void))isCurrent NS_DESIGNATED_INITIALIZER;

/**
 * @brief A connection and a validity check are required.
 * @chinese 创建编辑会话时需要提供连接信息和有效性检查。
 *
 * @return
 * EN: Unavailable. Use initWithInterface:generation:isCurrent: instead.
 * CN: 此方法不可用，请使用 initWithInterface:generation:isCurrent:。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Read the settings for initial display or explicit revalidation.
 * @chinese 首次读取或手动重新核对配置。
 *
 * @param completion
 * EN: Called once on the main thread with the actual settings or an error.
 * CN: 主线程回调一次，返回设备实值或错误。
 */
- (void)fetchConfig:(TSUgreenConfigResultBlock)completion;

/**
 * @brief Queue the user's edits and verify all five fields after writing.
 * @chinese 将用户修改排队，写入后核对全部五个字段。
 *
 * @param base
 * EN: Settings displayed before editing.
 * CN: 编辑前展示的设备配置。
 *
 * @param draft
 * EN: Settings submitted by the user. A copy is taken before queuing.
 * CN: 用户提交的草稿，加入队列前先复制。
 *
 * @param progress
 * EN: Main-thread progress and one terminal result. A rejected save sends no command.
 * CN: 主线程报告进度并返回一次终态。拒绝的请求不会发包。
 */
- (void)saveFrom:(TSUgreenConfigModel *)base
              to:(TSUgreenConfigModel *)draft
        progress:(TSUgreenSaveProgressBlock)progress;

/**
 * @brief Distinguish preparation from a disconnected or ready device.
 * @chinese 区分业务准备中、断连和连接就绪。
 *
 * @param transitioning
 * EN: Whether the SDK is initializing, connecting, authenticating or loading data.
 * CN: SDK 是否正在初始化、连接、认证或加载资料。
 *
 * @param connected
 * EN: Whether a physical connection has been reported.
 * CN: 是否已上报物理连接成功。
 *
 * @param ready
 * EN: Whether the application and SDK have completed preparation.
 * CN: 应用与 SDK 是否都已完成业务准备。
 *
 * @return
 * EN: YES while waiting for a usable connection.
 * CN: 正在等待业务就绪时返回 YES。
 */
+ (BOOL)isPreparingForTransition:(BOOL)transitioning connected:(BOOL)connected ready:(BOOL)ready;

#pragma mark - 字段

/**
 * @brief List the fields included in a configuration comparison.
 * @chinese 列出完整配置比对所需的字段。
 *
 * @return
 * EN: All five TSUgreenField values in a stable order.
 * CN: 按固定顺序排列的五个 TSUgreenField 值。
 */
+ (NSArray<NSNumber *> *)allFields;

/**
 * @brief Parse a decimal palette index before converting to UInt8.
 * @chinese 在转换为 UInt8 前校验十进制色表索引。
 *
 * @param text
 * EN: Decimal digits from the input field.
 * CN: 输入框中的十进制数字。
 *
 * @return
 * EN: The raw index in 0…255, or nil for empty, nonnumeric or out-of-range input.
 * CN: 0 至 255 的原始索引。输入为空、含非数字或越界时返回 nil。
 *
 * @note
 * [EN]: This parser checks only the UInt8 range. Valid device palette indices are 0 through 5.
 * [CN]: 此方法仅检查 UInt8 编码范围。设备色表的有效索引为 0 至 5（含两端）。
 */
+ (nullable NSNumber *)colorIndexFromText:(NSString *)text;

/**
 * @brief Get a stable representation for comparing two field values.
 * @chinese 获取用于比较两项配置的字段值。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param model
 * EN: Configuration containing the field.
 * CN: 包含目标字段的配置。
 *
 * @return
 * EN: Locale-independent numeric string.
 * CN: 不受语言环境影响的数值字符串。
 */
+ (NSString *)compareValueOfField:(TSUgreenField)field model:(TSUgreenConfigModel *)model;

/**
 * @brief Compare all five configuration fields.
 * @chinese 比较两份配置的全部五个字段。
 *
 * @param from
 * EN: Original configuration.
 * CN: 原始配置。
 *
 * @param to
 * EN: Configuration to compare with the original.
 * CN: 待比较的配置。
 *
 * @return
 * EN: Changed TSUgreenField values, empty when the configurations match.
 * CN: 有差异的 TSUgreenField 列表，一致时为空数组。
 */
+ (NSArray<NSNumber *> *)changedFieldsFrom:(TSUgreenConfigModel *)from to:(TSUgreenConfigModel *)to;

/**
 * @brief Copy one field without changing any other settings.
 * @chinese 只复制指定字段，保持目标配置的其他设置不变。
 *
 * @param field
 * EN: Configuration field to inspect or copy.
 * CN: 需要处理的配置字段。
 *
 * @param source
 * EN: Configuration to read from.
 * CN: 提供待复制字段的配置。
 *
 * @param target
 * EN: Configuration to update in place.
 * CN: 接收该字段的目标配置。
 */
+ (void)copyField:(TSUgreenField)field from:(TSUgreenConfigModel *)source to:(TSUgreenConfigModel *)target;

@end

NS_ASSUME_NONNULL_END
