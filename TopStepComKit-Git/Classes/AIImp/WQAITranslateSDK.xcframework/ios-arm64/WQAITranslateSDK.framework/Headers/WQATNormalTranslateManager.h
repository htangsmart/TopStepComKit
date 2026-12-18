//
//  WQATNormalTranslateManager.h
//  WQAITranslateSDK
//
//  对话翻译（翻译机）。请通过 [WQATSDK normalTranslateManagerWithLeftIndex:rightIndex:transMode:error:] 获取实例。
//

#import "WQATDefine.h"

#import <Foundation/Foundation.h>
#import "WQATNormalTranslateRecordModel.h"

NS_ASSUME_NONNULL_BEGIN

@interface WQATNormalTranslateManager : NSObject

/// WebSocket 连接状态变化。参数为 WQATWebSocketState。
@property (nonatomic, copy, nullable) WQATIntegerBlock socketConnectStateBlock;
/// 网络状态变化回调。
@property (nonatomic, copy, nullable) WQATIntegerBlock socketNetStateBlock;
/// 单条翻译记录更新。参数为 WQATNormalTranslateRecordModel。
@property (nonatomic, copy, nullable) WQATIdBlock recordUpdatedBlock;
/// 本地记录列表变更。参数为 NSArray<WQATNormalTranslateRecordModel *>。
@property (nonatomic, copy, nullable) WQATIdBlock recordsChangedBlock;
/// 服务端通知停止录音。
@property (nonatomic, copy, nullable) dispatch_block_t recordingStoppedBlock;
/// 业务错误回调。参数为 NSError。
@property (nonatomic, copy, nullable) WQATIdBlock errorBlock;
/// 媒体按键事件。参数为 UIEventSubtypeRemoteControl 的 rawValue。
/// 翻译机模式下一般无需接入；Manager 仅透传，不会据此自动开始或停止录音。
@property (nonatomic, copy, nullable) WQATIntegerBlock remoteControlReceivedBlock;
/// 当前本地记录列表。
@property (nonatomic, copy, readonly) NSArray<WQATNormalTranslateRecordModel *> *records;
/// 当前左侧语言 index。获取 Manager 时优先恢复本地缓存，无缓存才用入参默认值。
/// microsoftAbbr 可能重复，宿主请用本字段标识选中语言；接口参数由 manager 内部按 index 查表。
@property (nonatomic, assign, readonly) NSInteger leftIndex;
/// 当前右侧语言 index。获取 Manager 时优先恢复本地缓存，无缓存才用入参默认值。
@property (nonatomic, assign, readonly) NSInteger rightIndex;
/// 当前左侧语言 microsoftAbbr（仅 socket / 离线接口参数，勿作选中态）。
@property (nonatomic, copy, readonly) NSString *leftAbbr;
/// 当前右侧语言 microsoftAbbr（仅 socket / 离线接口参数，勿作选中态）。
@property (nonatomic, copy, readonly) NSString *rightAbbr;

/// 请通过 [WQATSDK normalTranslateManagerWithLeftIndex:rightIndex:transMode:error:] 获取实例。
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/// 更新左右语言 index，并按当前 transMode 持久化。
/// index 未变则忽略；index 变了会写缓存。仅当查到的 microsoftAbbr 也变了才重发 socket init。
- (void)updateLeftIndex:(NSInteger)leftIndex rightIndex:(NSInteger)rightIndex;

/// 兼容旧接口：按 microsoftAbbr 取列表中首次匹配的 index，再走 updateLeftIndex:rightIndex:。
- (void)updateLeftAbbr:(NSString *)leftAbbr rightAbbr:(NSString *)rightAbbr
    __attribute__((deprecated("Use updateLeftIndex:rightIndex: instead")));

/// 开始识别。
/// @param isRight YES 表示以右侧语种为源语言；NO 表示以左侧语种为源语言。
/// @param completion 是否成功开始（含麦克风授权结果）
- (void)startIsRight:(BOOL)isRight completion:(WQATBoolBlock)completion;
/// 结束录音与识别。
- (void)stop;
/// 删除本地记录。
- (void)deleteRecords:(NSArray<WQATNormalTranslateRecordModel *> *)records;
/// 播放指定历史记录的 TTS。
- (BOOL)playRecord:(WQATNormalTranslateRecordModel *)record;
/// 停止 TTS 播放。
- (void)stopPlayback;

/// 重新加载可选语种列表。每项含 microsoftAbbr / localeKey / trueName / index。
- (NSArray<NSDictionary *> *)reloadLanguages;

/// 按 index 取展示用语言项（microsoftAbbr / localeKey / trueName / index）。找不到返回 nil。
- (nullable NSDictionary *)languageDictionaryForIndex:(NSInteger)index;

/// 进选语言页的选中 index。selectingRight=YES 用 rightIndex，NO 用 leftIndex。
/// 该侧在当前列表里找不到时返回 NSNotFound。
- (NSInteger)selectionIndexForLanguagePickerSelectingRight:(BOOL)selectingRight;

/// 进选语言页的禁用 index。selectingRight=YES 返回 leftIndex，NO 返回 rightIndex。
- (NSInteger)disabledIndexForLanguagePickerSelectingRight:(BOOL)selectingRight;

@end

NS_ASSUME_NONNULL_END
