//
//  TSDialEditorState.h
//  TopStepComKit_Example
//

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Audio selection applied by the Demo while exporting a prepared video
 * @chinese Demo 导出成品视频时使用的音轨选择
 *
 * @discussion
 * [EN]: This is App editing state, not an SDK build option. Automatic preserves
 *       the first source audio track only when the selected requirements allow audio.
 * [CN]: 这是 App 编辑状态，不是 SDK 造包参数。自动模式只在当前成品要求允许音轨时
 *       保留源文件首条音轨；无音轨源文件仍可导出。
 */
typedef NS_ENUM(NSInteger, TSDialEditorVideoAudioSelection) {
    TSDialEditorVideoAudioSelectionAutomatic = 0,
    TSDialEditorVideoAudioSelectionMuted = 1,
    TSDialEditorVideoAudioSelectionPreserveFirstTrack = 2
};

/**
 * @brief Editing session for one watch face type, with in-memory drafts for AI watch faces.
 * @chinese 管理单种表盘的编辑状态与草稿，AI 表盘草稿仅在内存中保留。
 *
 * @discussion
 * [EN]: Images use name/image/source/crop. Confirmed video records also retain
 *       videoCanvasSize/videoCanvasShape/videoCanvasRadius. Missing values require crop confirmation.
 *       Text items retain text/color/size/speed/position/right/gif for conversion to SDK models at build time.
 * [CN]: 图片保留名称、成品、原图和归一化裁切区域。视频另保留已确认画布的像素尺寸、形状、圆角，
 *       旧记录缺失时须重新确认。弹幕保留可编辑文字与各项设置，造包时再转换为 SDK 模型。
 */
@interface TSDialEditorState : NSObject <NSCopying>

/**
 * @brief Immutable session type.
 * @chinese 会话表盘类型。
 */
@property (nonatomic, assign, readonly) TSDialDraftType draftType;
/**
 * @brief Background records containing the original image, cropped image and crop region.
 * @chinese 背景图记录，包含原图、裁切后的图片和裁切区域。
 */
@property (nonatomic, copy) NSArray<NSDictionary *> *images;

/**
 * @brief DanMu records.
 * @chinese 弹幕记录。
 */
@property (nonatomic, copy) NSArray<NSDictionary *> *textItems;

/**
 * @brief Selected material.
 * @chinese 当前选择素材。
 */
@property (nonatomic, assign) NSUInteger selectedImage;

/**
 * @brief Selected DanMu item.
 * @chinese 当前选择弹幕。
 */
@property (nonatomic, assign) NSUInteger selectedText;
/**
 * @brief Time style identifier shared by the draft and its preview.
 * @chinese 草稿与预览共用的时间样式标识。
 */
@property (nonatomic, assign) TSDialTimeStyle timeStyle;
/**
 * @brief Time position selected for the current draft and its preview.
 * @chinese 当前草稿和预览使用的时间位置。
 */
@property (nonatomic, assign) TSDialTimePosition timePosition;

/**
 * @brief Opaque HEX color.
 * @chinese 不透明 HEX 颜色。
 */
@property (nonatomic, copy) NSString *timeColor;

/**
 * @brief Custom color selection.
 * @chinese 自定义颜色选中状态。
 */
@property (nonatomic, assign) BOOL customTimeColor;

/**
 * @brief Time visibility.
 * @chinese 时间可见状态。
 */
@property (nonatomic, assign) BOOL showsTime;

/**
 * @brief Slideshow interval in seconds.
 * @chinese 轮播间隔秒数。
 */
@property (nonatomic, assign) NSInteger interval;

/**
 * @brief Selected build quality; Default preserves the Provider policy.
 * @chinese 造包画质，Default 保持 Provider 默认策略。
 */
@property (nonatomic, assign) TSDialQuality quality;
/**
 * @brief Audio selection for the next App export
 * @chinese 下次 App 导出使用的音轨选择
 *
 * @discussion
 * [EN]: Defaults to Automatic. Stored independently of SDK enums. Devices that
 *       do not accept audio always receive a silent prepared video.
 * [CN]: 默认自动，与 SDK 枚举独立保存。不接受音轨的设备始终收到无音轨成品视频。
 */
@property (nonatomic, assign) TSDialEditorVideoAudioSelection videoAudioSelection;
/**
 * @brief Owned local source video
 * @chinese App 持有的源视频
 *
 * @discussion
 * [EN]: Editable source, never an installation export cache. Each installation
 *       exports a separate temporary file; cancelling it must not delete this source.
 * [CN]: 这是可再次编辑的源素材，不是安装用成品缓存；每次安装单独导出临时文件，
 *       取消任务不能删除此源文件。
 */
@property (nonatomic, strong, nullable) NSURL *videoURL;

/**
 * @brief Video name.
 * @chinese 视频名称。
 */
@property (nonatomic, copy) NSString *videoName;

/**
 * @brief Full source duration.
 * @chinese 原片时长。
 */
@property (nonatomic, assign) NSTimeInterval videoDuration;

/**
 * @brief Selected clip start.
 * @chinese 片段开始秒数。
 */
@property (nonatomic, assign) NSTimeInterval videoStart;

/**
 * @brief Selected clip end.
 * @chinese 片段结束秒数。
 */
@property (nonatomic, assign) NSTimeInterval videoEnd;
/**
 * @brief Target watch screen size in pixels.
 * @chinese 当前素材适配的手表屏幕像素尺寸。
 */
@property (nonatomic, assign) CGSize screenSize;
/**
 * @brief Owned local template file, or nil for SDK automatic selection.
 * @chinese App 持有的本地模板文件；nil 表示由 SDK 自动选择。
 * @discussion EN: Imported files are immutable inputs shared by installation snapshots.
 * CN: 导入的文件作为不可变输入，由安装快照共享；保存时使用自有目录的相对文件名。
 * @note EN: A missing file remains selected until explicitly replaced. CN: 文件丢失时保留选择，不自动改用默认模板。
 */
@property (nonatomic, strong, nullable) NSURL *templateFileURL;
/**
 * @brief Original display name of the selected template.
 * @chinese 所选模板的原始显示名称。
 * @discussion EN: Independent of the unique filename used for storage. CN: 与存储时使用的唯一文件名分开保留。
 * @note EN: Nil in automatic mode. CN: 自动模式下为 nil。
 */
@property (nonatomic, copy, nullable) NSString *templateName;

/**
 * @brief Create an editing session or restore a saved draft.
 * @chinese 创建编辑会话或恢复已保存的草稿。
 *
 * @param type
 * EN: The draft type to edit.
 * CN: 要编辑的草稿类型。
 *
 * @return
 * EN: The new or restored editing session.
 * CN: 新建或恢复的编辑会话。
 */
+ (instancetype)stateForType:(TSDialDraftType)type;

/**
 * @brief Create an in-memory AI watch face session without reading or replacing saved custom watch face drafts.
 * @chinese 在内存中创建 AI 表盘单图编辑会话，不读取或覆盖普通自定义表盘草稿。
 *
 * @return
 * EN: A session with no background and the first time style positioned at the top.
 * CN: 初始无背景的单图会话，时间使用第一种样式并位于顶部。
 */
+ (instancetype)aiWatchFaceState;

/**
 * @brief List types with a saved local draft without creating default sessions.
 * @chinese 列出已保存的本地草稿类型，不创建默认会话。
 *
 * @return
 * EN: Saved draft type numbers.
 * CN: 已保存的草稿类型编号。
 */
+ (NSArray<NSNumber *> *)savedDraftTypes;

/**
 * @brief Read a small background thumbnail from a saved draft on a worker queue.
 * @chinese 在工作队列读取已保存草稿的背景缩略图。
 *
 * @param type
 * EN: Saved draft type.
 * CN: 已保存的草稿类型。
 *
 * @return
 * EN: Background thumbnail, or nil.
 * CN: 背景缩略图，无图时为 nil。
 */
+ (nullable UIImage *)savedThumbnailForType:(TSDialDraftType)type;

/**
 * @brief Create default DanMu.
 * @chinese 创建默认弹幕。
 *
 * @return
 * EN: Record.
 * CN: 记录。
 */
+ (NSDictionary *)defaultText;

/**
 * @brief Available background resources.
 * @chinese 内置背景资源。
 *
 * @return
 * EN: Image records.
 * CN: 图片记录。
 */
+ (NSArray<NSDictionary *> *)backgrounds;

/**
 * @brief Save the draft atomically. AI watch face drafts are kept in memory only.
 * @chinese 原子保存草稿。AI 表盘草稿仅在内存中保留，不支持保存。
 *
 * @param error
 * EN: Receives the reason if saving fails.
 * CN: 保存失败时接收错误原因。
 *
 * @return
 * EN: YES if the draft was saved, or NO for an in-memory draft or a write failure.
 * CN: 保存成功时返回 YES，内存草稿或写入失败时返回 NO。
 */
- (BOOL)saveWithError:(NSError **)error;

/**
 * @brief Copy a picked file before access to its URL expires.
 * @chinese 在选择器返回的地址失效前复制文件。
 *
 * @param url
 * EN: The file URL returned by the picker.
 * CN: 选择器返回的文件地址。
 *
 * @param error
 * EN: Receives the error if copying fails.
 * CN: 复制失败时接收错误原因。
 *
 * @return
 * EN: The local copy’s URL, or nil on failure.
 * CN: 本地副本的地址，失败时为 nil。
 */
+ (nullable NSURL *)importFile:(NSURL *)url error:(NSError **)error;

/**
 * @brief Import a nonempty regular template file with coordinated access.
 * @chinese 通过文件协调访问导入非空的普通模板文件。
 *
 * @param url
 * EN: The local file URL returned by the picker.
 * CN: 选择器返回的本地文件地址。
 *
 * @param error
 * EN: Receives the error if the import fails.
 * CN: 导入失败时接收错误原因。
 *
 * @return
 * EN: The local copy’s URL or nil on failure. The SDK checks compatibility when building the watch face.
 * CN: 本地副本的地址，失败时为 nil。SDK 在制作表盘时校验设备兼容性。
 */
+ (nullable NSURL *)importTemplateAtURL:(NSURL *)url error:(NSError **)error;
@end

NS_ASSUME_NONNULL_END
