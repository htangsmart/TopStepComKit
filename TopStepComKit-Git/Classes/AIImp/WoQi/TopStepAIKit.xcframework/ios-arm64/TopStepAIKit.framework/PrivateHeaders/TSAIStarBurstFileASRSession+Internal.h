//
//  TSAIStarBurstFileASRSession+Internal.h
//  TopStepAIKit
//
//  星芒离线文件转写：上传整文件 → 建任务 → 轮询 → 一次性返回全文与说话人分段。
//  与 android-aikit `StarBurstFileAsrSession` 语义一致；SDK 行为依据 StarburstSdk.framework
//  `FileProcessingManager` / `FileResultTaskPoller` 反汇编核对，升级 SDK 时需复核失败消息前缀。
//

#import <Foundation/Foundation.h>
#import "TSAIDefines.h"

@class TSAIASRResult;

NS_ASSUME_NONNULL_BEGIN

FOUNDATION_EXTERN NSErrorDomain const TSAIStarBurstFileASRErrorDomain;

/** 会话内部失败类别，由 Provider 映射为 TSAIErrorDomain。 */
typedef NS_ENUM(NSInteger, TSAIStarBurstFileASRErrorCode) {
    /** 上传或建任务失败（`IFileTaskCreatedCallback onError`），userInfo 带厂商 code。 */
    TSAIStarBurstFileASRErrorCodeCreateFailed = 1,
    /** 业务码失败或连续 HTTP / 解析异常超过阈值。 */
    TSAIStarBurstFileASRErrorCodeTaskFailed = 2,
    /** 网络异常导致轮询停止，重新轮询次数耗尽。 */
    TSAIStarBurstFileASRErrorCodeNetworkLost = 3,
    /** 自开始起超过整体时限。 */
    TSAIStarBurstFileASRErrorCodeTimeout = 4,
};

/** 厂商建任务错误码（`onError:message:` 的 code）。 */
FOUNDATION_EXTERN NSString * const TSAIStarBurstFileASRVendorCodeKey;

/** SDK `SBAudioPiece` 的镜像，便于脱离 SDK 单测。speaker < 0 表示无说话人。 */
@interface TSAIStarBurstFilePiece : NSObject
@property (nonatomic, copy, nullable) NSString *text;
@property (nonatomic, assign) long long startTime;
@property (nonatomic, assign) long long endTime;
@property (nonatomic, assign) NSInteger speaker;
+ (instancetype)pieceWithText:(nullable NSString *)text startTime:(long long)startTime endTime:(long long)endTime speaker:(NSInteger)speaker;
@end

@interface TSAIStarBurstFileASRRequest : NSObject
@property (nonatomic, copy) NSURL *fileURL;
/** BCP-47，如 zh-CN（与 Android 建任务请求体一致）。 */
@property (nonatomic, copy) NSString *language;
@property (nonatomic, assign) BOOL speakerSplit;
@property (nonatomic, copy) NSString *format;
@property (nonatomic, copy) NSString *codec;
@property (nonatomic, assign) int sampleRate;

/** wav/pcm/opus(ogg) 之外返回 nil：调用方应回退既有流式路径。 */
+ (nullable instancetype)requestWithFileURL:(NSURL *)fileURL
                                   language:(NSString *)language
                                audioFormat:(TSAIAudioFormat)audioFormat
                               speakerSplit:(BOOL)speakerSplit;
@end

@protocol TSAIStarBurstFileTaskListener <NSObject>
- (void)fileTask:(NSString *)taskId didSucceedWithText:(nullable NSString *)text pieces:(NSArray<TSAIStarBurstFilePiece *> *)pieces;
- (void)fileTask:(NSString *)taskId isProcessingWithCode:(NSInteger)code;
- (void)fileTask:(NSString *)taskId didFailWithMessage:(nullable NSString *)message;
@end

/** `FileProcessingManager` 的最小抽象。 */
@protocol TSAIStarBurstFileTaskAPI <NSObject>
- (void)createTaskWithRequest:(TSAIStarBurstFileASRRequest *)request
                    onCreated:(void (^)(NSString *taskId))onCreated
                      onError:(void (^)(NSInteger code, NSString * _Nullable message))onError;
- (void)addQueryTaskId:(NSString *)taskId;
- (void)cancelQueryTaskId:(NSString *)taskId;
- (void)setListener:(id<TSAIStarBurstFileTaskListener>)listener;
@end

/** 失败消息分类（依据 SDK 前缀）。 */
typedef NS_ENUM(NSInteger, TSAIStarBurstFileASRFailureKind) {
    /** 业务码失败 / 未知：SDK 已停止轮询。 */
    TSAIStarBurstFileASRFailureKindTerminal,
    /** `Error callback:` 网络异常：SDK 已 cancelTask，任务仍在服务端，可重新 addQueryTaskId。 */
    TSAIStarBurstFileASRFailureKindPollStopped,
    /** `HTTP error:` / `Parse error:` / `JSON parse error`：SDK 不停止轮询，5s 后会再次回调。 */
    TSAIStarBurstFileASRFailureKindTransient,
};
FOUNDATION_EXTERN TSAIStarBurstFileASRFailureKind TSAIStarBurstFileASRClassifyFailure(NSString * _Nullable message);

/**
 * 离线结果 → 公开最终结果：各句非空文本按 `\n` 拼接（与 TSAIFileTranscriptAccumulator 一致）；
 * speakerSplit 时 speakerSegments 为非 nil 列表，句序号为非空句下标，speaker < 0 的句子不产生分段。
 */
FOUNDATION_EXTERN TSAIASRResult *TSAIStarBurstFileASRMakeResult(NSString * _Nullable text,
                                                                NSArray<TSAIStarBurstFilePiece *> *pieces,
                                                                BOOL speakerSplit);

/** SDK 状态监听是进程级覆盖式单监听：只挂一次，按 taskId 分发，未登记任务的回调丢弃。 */
@interface TSAIStarBurstFileTaskDispatcher : NSObject <TSAIStarBurstFileTaskListener>
- (instancetype)initWithAPI:(id<TSAIStarBurstFileTaskAPI>)api NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;
- (void)registerTaskId:(NSString *)taskId listener:(id<TSAIStarBurstFileTaskListener>)listener;
- (void)unregisterTaskId:(NSString *)taskId;
@end

@protocol TSAIStarBurstFileASRTask <NSObject>
/** 静默结束：停止轮询、丢弃之后的回调，不再回调 completion。上传本身无法取消。 */
- (void)cancel;
@end

/** delay 秒后在任意线程执行 block；测试可替换为手动推进。 */
typedef void (^TSAIStarBurstFileASRScheduler)(NSTimeInterval delay, dispatch_block_t block);
/** 成功时 result 非 nil；失败时 error 属于 TSAIStarBurstFileASRErrorDomain。在会话队列回调。 */
typedef void (^TSAIStarBurstFileASRCompletion)(TSAIASRResult * _Nullable result, NSError * _Nullable error);

@interface TSAIStarBurstFileASRSession : NSObject

/** 自开始起整体上限，覆盖上传与服务端排队处理。 */
FOUNDATION_EXTERN const NSTimeInterval TSAIStarBurstFileASRDefaultTimeout;
/** 网络异常导致轮询停止后，最多连续重新轮询的次数（收到处理中即归零）。 */
FOUNDATION_EXTERN const NSInteger TSAIStarBurstFileASRMaxPollRestarts;
/** SDK 每 5s 轮询一次，连续 6 次 HTTP / 解析异常判失败。 */
FOUNDATION_EXTERN const NSInteger TSAIStarBurstFileASRMaxTransientFailures;
/** 5s、10s、20s… */
FOUNDATION_EXTERN NSTimeInterval TSAIStarBurstFileASRRestartDelay(NSInteger attempt);

- (instancetype)initWithAPI:(id<TSAIStarBurstFileTaskAPI>)api
                 dispatcher:(TSAIStarBurstFileTaskDispatcher *)dispatcher
                      queue:(dispatch_queue_t)queue
                  scheduler:(TSAIStarBurstFileASRScheduler)scheduler
                    timeout:(NSTimeInterval)timeout NS_DESIGNATED_INITIALIZER;
- (instancetype)init NS_UNAVAILABLE;

- (id<TSAIStarBurstFileASRTask>)startWithRequest:(TSAIStarBurstFileASRRequest *)request
                                      completion:(TSAIStarBurstFileASRCompletion)completion;
@end

/** 进程内共享的真实 SDK 会话（实现在 TSAIStarBurstSdkFileTaskAPI.m）。 */
FOUNDATION_EXTERN TSAIStarBurstFileASRSession *TSAIStarBurstDefaultFileASRSession(void);

NS_ASSUME_NONNULL_END
