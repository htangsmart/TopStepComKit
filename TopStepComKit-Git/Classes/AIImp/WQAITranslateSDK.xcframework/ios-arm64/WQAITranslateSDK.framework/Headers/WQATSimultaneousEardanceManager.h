//
//  WQATSimultaneousEardanceManager.h
//  WQAITranslateSDK
//
//  同声传译（耳返，手机麦）。请通过 [WQATSDK simultaneousEardanceManagerWithLeftIndex:rightIndex:error:] 获取实例。
//

#import <Foundation/Foundation.h>
#import "WQATDefine.h"
#import "WQATSimultaneousEardanceRecordModel.h"
#import "WQATSimultaneousEardanceLanguageModel.h"

NS_ASSUME_NONNULL_BEGIN

typedef void(^WQATSimultaneousEardanceSendTranslateResultBlock)(NSString *translateText);

@interface WQATSimultaneousEardanceManager : NSObject

/// WebSocket 连接状态变化。参数为 WQATWebSocketState。
@property (nonatomic, copy, nullable) WQATIntegerBlock socketConnectStateBlock;
/// 长时间未识别到有效语音时回调（会话将结束）。
@property (nonatomic, copy, nullable) dispatch_block_t timeOutBlock;
/// 一句结束时的译文回调，便于宿主上报或落库。
@property (nonatomic, copy, nullable) WQATSimultaneousEardanceSendTranslateResultBlock sendTranslateResultBlock;
/// 单条记录更新。参数为 WQATSimultaneousEardanceRecordModel。
@property (nonatomic, copy, nullable) WQATIdBlock recordUpdatedBlock;
/// 本地记录列表变更。参数为 NSArray<WQATSimultaneousEardanceRecordModel *>。
@property (nonatomic, copy, nullable) WQATIdBlock recordsChangedBlock;
/// 音频路由变化。YES 表示当前有耳机或蓝牙输出，适合播放 TTS。
@property (nonatomic, copy, nullable) WQATBoolBlock audioRouteChangedBlock;
/// 是否允许播放 TTS。默认 YES；无耳机或蓝牙输出时 SDK 会暂缓播放并可继续缓存。
@property (nonatomic, assign) BOOL enableTTSPlayback;
/// 当前本地记录列表。
@property (nonatomic, copy, readonly) NSArray<WQATSimultaneousEardanceRecordModel *> *records;
/// 当前可选语种列表。
@property (nonatomic, copy, readonly) NSArray<WQATSimultaneousEardanceLanguageModel *> *languages;
/// 当前源语言 index。获取 Manager 时优先恢复本地缓存，无缓存才用入参默认值。
/// microsoftAbbr 可能重复，宿主请用本字段标识选中语言；接口参数由 manager 内部按 index 查表。
@property (nonatomic, assign, readonly) NSInteger leftIndex;
/// 当前目标语言 index。获取 Manager 时优先恢复本地缓存，无缓存才用入参默认值。
@property (nonatomic, assign, readonly) NSInteger rightIndex;
/// 当前源语言 microsoftAbbr（仅 socket 接口参数，勿作选中态）。
@property (nonatomic, copy, readonly) NSString *leftAbbr;
/// 当前目标语言 microsoftAbbr（仅 socket 接口参数，勿作选中态）。
@property (nonatomic, copy, readonly) NSString *rightAbbr;

/// 请通过 [WQATSDK simultaneousEardanceManagerWithLeftIndex:rightIndex:error:] 获取实例。
- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;

/// 更新语种 index 并持久化。
/// index 未变则忽略；index 变了会写缓存。仅当查到的 microsoftAbbr 也变了才重发 socket init。
- (void)updateLeftIndex:(NSInteger)leftIndex rightIndex:(NSInteger)rightIndex;

/// 兼容旧接口：按 microsoftAbbr 取列表中首次匹配的 index，再走 updateLeftIndex:rightIndex:。
- (void)updateLeftAbbr:(NSString *)leftAbbr rightAbbr:(NSString *)rightAbbr
    __attribute__((deprecated("Use updateLeftIndex:rightIndex: instead")));

/// 开始识别（手机麦克风）。completion 表示是否成功开始（含麦克风授权）。
- (void)start:(WQATBoolBlock)completion;
/// 结束录音与识别。
- (void)stop;
/// 恢复录音。
- (BOOL)resume;
/// 暂停录音。
- (void)pause;
/// 删除本地记录。
- (void)deleteRecords:(NSArray<WQATSimultaneousEardanceRecordModel *> *)records;
/// 重新加载可选语种列表。
- (NSArray<WQATSimultaneousEardanceLanguageModel *> *)reloadLanguages;

@end

NS_ASSUME_NONNULL_END
