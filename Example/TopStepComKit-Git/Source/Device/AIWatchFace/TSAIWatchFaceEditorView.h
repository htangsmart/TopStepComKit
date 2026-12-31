#import <UIKit/UIKit.h>

@class TSDialPreviewView, TSDialTimePositionView;

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Provides controls for creating a watch face, editing its background and positioning the time.
 * @chinese 在手机上创作表盘、调整背景和设置时间位置的编辑面板。
 */
@interface TSAIWatchFaceEditorView : UIScrollView

/**
 * @brief Live preview of the selected draft.
 * @chinese 当前草稿的实时表盘预览。
 */
@property (nonatomic, strong, readonly) TSDialPreviewView *preview;

/**
 * @brief Sample watch face shown before the first draft is created.
 * @chinese 首次创作前展示的表盘示例。
 */
@property (nonatomic, strong, readonly) TSDialPreviewView *example;

/**
 * @brief Time position selector limited to options supported by the watch.
 * @chinese 按手表支持的布局显示选项的时间位置选择器。
 */
@property (nonatomic, strong, readonly) TSDialTimePositionView *positions;

/**
 * @brief Text field for the image description.
 * @chinese 输入画面描述的文本框。
 */
@property (nonatomic, strong, readonly) UITextField *prompt;

/**
 * @brief Button for recording a spoken image description.
 * @chinese 录制语音描述的按钮。
 */
@property (nonatomic, strong, readonly) UIButton *recordButton;

/**
 * @brief Button for generating an image from the description.
 * @chinese 根据描述生成图片的按钮。
 */
@property (nonatomic, strong, readonly) UIButton *generateButton;

/**
 * @brief Button for cancelling the current creation task.
 * @chinese 取消当前创作任务的按钮。
 */
@property (nonatomic, strong, readonly) UIButton *cancelButton;

/**
 * @brief Button for choosing a background from the photo library.
 * @chinese 从相册选择背景图的按钮。
 */
@property (nonatomic, strong, readonly) UIButton *photoButton;

/**
 * @brief Button for cropping the current background.
 * @chinese 裁切当前背景图的按钮。
 */
@property (nonatomic, strong, readonly) UIButton *cropButton;

/**
 * @brief Label showing creation progress or an error.
 * @chinese 显示创作进度或错误提示的标签。
 */
@property (nonatomic, strong, readonly) UILabel *status;

/**
 * @brief Button for retrying a failed time layout request.
 * @chinese 时间布局加载失败后的重试按钮。
 */
@property (nonatomic, strong, readonly) UIButton *retryButton;

/**
 * @brief Called with the slot index of the selected inspiration or background.
 * @chinese 选中灵感或背景时触发的回调，参数为对应的槽位索引。
 */
@property (nonatomic, copy, nullable) void (^onSelection)(NSUInteger index);

/**
 * @brief Built-in sample backgrounds and prompts for the first creation.
 * @chinese 首次创作时可选的内置背景和提示词。
 */
@property (nonatomic, copy, readonly) NSArray<NSDictionary *> *inspirations;

/**
 * @brief Refresh the editing controls, background thumbnails and selection.
 * @chinese 更新创作控件、背景缩略图和选中状态。
 *
 * @param drafts
 * EN: Background records in display order, one for each of the four slots.
 * CN: 按显示顺序排列的四个背景记录，每个槽位对应一条。
 *
 * @param selected
 * EN: Selected draft, or nil to show the initial inspirations.
 * CN: 当前选中的草稿，传入 nil 时显示初始灵感。
 *
 * @param editable
 * EN: Whether the user can select a background or time position.
 * CN: 是否允许选择背景和时间位置。
 *
 * @param busy
 * EN: Whether to show the cancel button in place of the creation controls.
 * CN: 创作任务进行中时传入 YES，隐藏输入控件并显示取消按钮。
 */
- (void)updateDrafts:(NSArray<NSDictionary *> *)drafts selected:(nullable NSDictionary *)selected
            editable:(BOOL)editable busy:(BOOL)busy;
@end

NS_ASSUME_NONNULL_END
