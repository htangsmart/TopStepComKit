#import "TSBudsKitInit.h"
#import <TopStepInterfaceKit/TSDeviceAICoordination.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, TSBudsAIBridgeErrorCode) {
    TSBudsAIBridgeErrorCodeNotReady = 2001,
    TSBudsAIBridgeErrorCodeInvalidConfiguration = 2002,
    TSBudsAIBridgeErrorCodeCancelled = 2003,
    TSBudsAIBridgeErrorCodeAuthorizationFailed = 2004,
    TSBudsAIBridgeErrorCodeAuthorizationTimeout = 2005,
    TSBudsAIBridgeErrorCodeManagedTransport = 2006,
    TSBudsAIBridgeErrorCodeUnsupportedRoute = 2007,
    TSBudsAIBridgeErrorCodeInvalidRequest = 2008,
    TSBudsAIBridgeErrorCodeBusy = 2009,
    TSBudsAIBridgeErrorCodeSessionTimeout = 2010,
    TSBudsAIBridgeErrorCodeTransportFailed = 2011,
    TSBudsAIBridgeErrorCodeAudioInterrupted = 2012,
    TSBudsAIBridgeErrorCodeGlassesAuthorizationTimeout = 2013,
};

// 仅返回稳定错误，不携带原始授权载荷。
static inline NSError *TSBudsAIBridgeError(TSBudsAIBridgeErrorCode code, NSString *description) {
    return [NSError errorWithDomain:@"TSBudsAIBridgeErrorDomain" code:code
                           userInfo:@{NSLocalizedDescriptionKey: description}];
}

typedef void (^TSBudsAICommandCompletion)(BOOL success, NSError * _Nullable error);

// 仅管理一个原生请求的命令与物理占用，不承担 AIKit 的业务编排。
@interface TSBudsAIChatBinding : NSObject
// Core 负责连接事实与跨桥独占权。
@property (nonatomic, strong) TSBudsKitInit *core;
// 命令绑定的原生设备。
@property (nonatomic, strong) id<AIBudsDeviceConvertible> device;
// 创建绑定时的连接代次。
@property (nonatomic, assign) NSUInteger epoch;
// 不可复用的物理占用标识。
@property (nonatomic, strong) NSUUID *owner;
// 保留原请求对象身份。
@property (nonatomic, strong) TSAIDeviceCoordination *coordination;
// 启动前已入队控制事件的分界。
@property (nonatomic, assign) NSUInteger eventBoundary;
// 接纳前已入队音频的分界。
@property (nonatomic, assign) NSUInteger audioBoundary;
// 事件出口与激活标识冻结在原绑定上，迟到的帧不能找到新代理。
@property (nonatomic, copy, nullable) void (^pcmHandler)(NSData *pcm);
// 仅 Opus 启动期间使用，队列中的帧已经通过原请求序号和解码格式校验。
@property (nonatomic, strong, nullable) NSMutableArray<NSData *> *pendingStartPCM;
@property (nonatomic, assign) NSUInteger pendingStartPCMBytes;
// 区分待接受请求与已发送启动命令。
@property (nonatomic, assign) BOOL startSent;
// 原生启动尚未收到最终回执。
@property (nonatomic, assign) BOOL startInFlight;
// 进入关闭后禁止再次启动。
@property (atomic, assign) BOOL ending;
// 原生停止尚未收到最终回执。
@property (nonatomic, assign) BOOL stopInFlight;
// 区分停止重试与旧命令的重复回执。
@property (nonatomic, strong, nullable) NSUUID *stopOperation;
// 取消后立即封闭原请求音频。
@property (atomic, assign) BOOL inputSealed;
// 仅无初始通道的本次眼镜请求通过系统端口验证播放目标。
@property (nonatomic, assign) BOOL requiresHostOutputCheck;
@property (atomic, assign) BOOL verifiedHostOutput;
// 已确认物理占用可释放。
@property (atomic, assign) BOOL closed;
// 防止重复通知业务终态。
@property (nonatomic, assign) BOOL endEventDelivered;
// 启动完成回调只消费一次。
@property (nonatomic, copy, nullable) TSBudsAICommandCompletion startCompletion;
// 合并同请求的结束等待者。
@property (nonatomic, copy, nullable) NSArray<TSBudsAICommandCompletion> *endCompletions;
// 可由无设备测试驱动的启动期限。
@property (nonatomic, copy, nullable) dispatch_block_t startDeadline;
// 可由无设备测试驱动的结束期限。
@property (nonatomic, copy, nullable) dispatch_block_t endDeadline;
// 防止旧计时器结束新的停止等待。
@property (nonatomic, strong, nullable) NSUUID *endDeadlineIdentity;
- (void)startWithCompletion:(nullable TSBudsAICommandCompletion)completion;
- (void)endWithCompletion:(nullable TSBudsAICommandCompletion)completion;
- (void)deviceDidEnd;
- (void)sealInput;
- (BOOL)receivePCM:(NSData *)pcm;
@end


NS_ASSUME_NONNULL_END
