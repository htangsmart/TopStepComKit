#if DEBUG
#import "TSAIWatchFaceProbe.h"

#import <UIKit/UIKit.h>
#import <TopStepComKit/TopStepComKit.h>

#import "TSDeviceBindingStore.h"
#import "TSDeviceCoordinator.h"

// 管理本次启动的手表绑定核验与可选安装自检。
@interface TSAIWatchFaceProbe ()
// 仅本进程启动时的绑定可参与一次安装自检。
@property (nonatomic, strong) TSDeviceBindingRecord *launchBinding;
// 是否需要提交一次测试图片安装请求。
@property (nonatomic, assign) BOOL installRequested;
// 是否已在目标设备就绪后开始核验。
@property (nonatomic, assign) BOOL started;
// 本次自检是否已永久停止。
@property (nonatomic, assign) BOOL stopped;
// 是否已安排安装结束后的表盘回查。
@property (nonatomic, assign) BOOL verified;
// 自检开始时的连接代次，用于识别重连。
@property (nonatomic, assign) NSUInteger generation;
// 会话和设备标识仅用于内存中的对比。
@property (nonatomic, copy) NSString *sessionID;
// 安装前的表盘标识，仅用于内存中的对比。
@property (nonatomic, copy) NSString *originalDialID;
// 按发生顺序保存的脱敏自检事件。
@property (nonatomic, strong) NSMutableArray<NSDictionary *> *events;
// 用于生成自检事件时间戳的 ISO 8601 格式化器。
@property (nonatomic, strong) NSISO8601DateFormatter *clock;
// 串行写入本地自检记录的队列。
@property (nonatomic, strong) dispatch_queue_t writer;
@end

@implementation TSAIWatchFaceProbe

#pragma mark - 公开方法

// 只读取显式启动参数，不复用历史偏好设置。
+ (instancetype)launchProbe {
    NSArray<NSString *> *arguments = NSProcessInfo.processInfo.arguments;
    BOOL (^enabled)(NSString *) = ^BOOL(NSString *key) {
        NSUInteger index = [arguments indexOfObject:key];
        return index != NSNotFound && index + 1 < arguments.count &&
            [arguments[index + 1] isEqualToString:@"YES"];
    };
    if (!enabled(@"-TSAIWatchFaceValidation")) return nil;
    TSAIWatchFaceProbe *probe = self.new;
    probe.launchBinding = [TSDeviceBindingStore.new bindingRecord];
    probe.installRequested = probe.launchBinding && enabled(@"-TSAIWatchFaceInstallProbe");
    probe.events = NSMutableArray.array;
    probe.writer = dispatch_queue_create("com.topstep.demo.watchFace.validation", DISPATCH_QUEUE_SERIAL);
    probe.clock = NSISO8601DateFormatter.new;
    probe.clock.formatOptions = NSISO8601DateFormatWithInternetDateTime | NSISO8601DateFormatWithFractionalSeconds;
    [probe event:@"launch" values:@{@"bound": @(probe.launchBinding != nil),
                                  @"installRequested": @(probe.installRequested),
                                  @"platform": @(probe.launchBinding.sdkType)}];
    if (!probe.launchBinding) [probe stop];
    return probe;
}

// 同名设备不够，平台、连接的 MAC、持久化绑定和用户均须与启动时一致。
- (void)recordConnection:(TSDeviceConnectionSnapshot *)connection dial:(id<TSPeripheralDialInterface>)dial {
    if (self.stopped) return;
    [self event:@"connection" values:@{@"ready": @(connection.isReady), @"state": @(connection.connectionState),
                                       @"sdkState": @(connection.sdkState), @"error": @(connection.error.code)}];
    if (!connection.isReady) return;
    if (![self matches:connection]) {
        [self event:@"targetMismatch" values:@{}];
        [self stop];
        return;
    }
    TSPeripheral *device = connection.peripheral;
    TSDialCapability *capability = [dial respondsToSelector:@selector(dialCapability)] ? dial.dialCapability : nil;
    BOOL supportsWatch = (device.capability.aiAbility.deviceInitiatedScenes & TSPeripheralAISceneWatchFace) != 0;
    BOOL canSubmit = [dial respondsToSelector:@selector(installAIWatchFaceWithImage:options:completion:)];
    BOOL canObserve = [dial respondsToSelector:@selector(observeAIWatchFace:invalidated:)] &&
        [dial respondsToSelector:@selector(currentAIWatchFaceSnapshot)];
    NSString *platform = connection.activeSDKType == eTSSDKTypeFIT ? @"Fit" :
        (connection.activeSDKType == eTSSDKTypeTPB ? @"NPK" : @"other");
    [self event:@"targetMatched" values:@{@"platform": platform,
        @"firmware": device.projectInfo.firmVersion ?: @"", @"deviceAI": @(supportsWatch),
        @"custom": @(capability.supportsCustom), @"width": @(capability.screenWidth),
        @"height": @(capability.screenHeight), @"maxInstallCount": @(capability.maxInstallCount),
        @"observe": @(canObserve), @"directInstall": @(canSubmit),
        @"confirm": @([dial respondsToSelector:@selector(confirmAIWatchFaceWithImageID:completion:)])}];
    if (self.started || !canObserve) return;
    self.started = YES;
    self.generation = connection.connectionGeneration;
    // 让宿主先注册订阅，再读取表盘及安全检查。
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        if (![self validSession]) return;
        if (![self available:dial]) {
            [self event:@"watchBusyOrNotReady" values:@{}];
            return;
        }
        [self readCurrent:dial afterInstall:NO];
    });
}

// 仅记录脱敏后的状态字段，省略图片、标识和服务端文本。
- (void)recordSnapshot:(TSAIWatchFaceSnapshot *)snapshot {
    if (!self.started || self.stopped) return;
    BOOL ours = [self.sessionID isEqualToString:snapshot.sessionID];
    [self event:@"snapshot" values:@{@"sequence": @(snapshot.sequence), @"state": @(snapshot.state),
        @"source": @(snapshot.source), @"outcome": @(snapshot.outcome), @"error": @(snapshot.error.code),
        @"stage": @(snapshot.failedStage), @"progress": snapshot.progress ?: NSNull.null,
        @"hasPreview": @(snapshot.previewImage != nil), @"canConfirm": @(snapshot.canConfirm),
        @"hasDeadline": @(snapshot.confirmationDeadline != nil), @"probeSession": @(ours)}];
    if (!ours || self.verified ||
        (snapshot.state != TSAIWatchFaceStateSucceeded && snapshot.state != TSAIWatchFaceStateFailed &&
         snapshot.state != TSAIWatchFaceStateCancelled && snapshot.state != TSAIWatchFaceStateRejected)) return;
    self.verified = YES;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        if ([self validSession]) [self readCurrent:TopStepComKit.sharedInstance.dial afterInstall:YES];
    });
}

// 失效后不追随新设备，不尝试重启安装。
- (void)stop {
    if (self.stopped) return;
    self.stopped = YES;
    self.launchBinding = nil;
    self.originalDialID = nil;
    self.sessionID = nil;
    [self event:@"stopped" values:@{}];
}

#pragma mark - 私有方法

// 同时校验持久化绑定和当前已连接的真实外设。
- (BOOL)matches:(TSDeviceConnectionSnapshot *)connection {
    TSDeviceBindingRecord *current = [TSDeviceBindingStore.new bindingRecord];
    TSPeripheralSystem *system = connection.peripheral.systemInfo;
    return connection.isReady && self.launchBinding.macAddress.length &&
        connection.activeSDKType == self.launchBinding.sdkType && current.sdkType == self.launchBinding.sdkType &&
        [current.userIdentifier isEqualToString:self.launchBinding.userIdentifier] &&
        [current.macAddress isEqualToString:self.launchBinding.macAddress] &&
        [system.mac isEqualToString:self.launchBinding.macAddress] &&
        [system.bleName isEqualToString:@"TI_S6603_4218"];
}

// 整个自检不得跨越重连或换绑。
- (BOOL)validSession {
    if (self.stopped) return NO;
    TSDeviceConnectionSnapshot *connection = TSDeviceCoordinator.sharedInstance.snapshot;
    if (connection.connectionGeneration == self.generation && [self matches:connection]) return YES;
    [self event:@"connectionChanged" values:@{}];
    return NO;
}

// 只从空闲或确定的历史终态开始测试，绝不抢占真实业务。
- (BOOL)available:(id<TSPeripheralDialInterface>)dial {
    TSAIWatchFaceSnapshot *current = [dial currentAIWatchFaceSnapshot];
    return current && current.outcome != TSAIWatchFaceInstallOutcomeUnknown &&
        (current.state == TSAIWatchFaceStateIdle || current.state == TSAIWatchFaceStateSucceeded ||
         current.state == TSAIWatchFaceStateFailed || current.state == TSAIWatchFaceStateRejected ||
         current.state == TSAIWatchFaceStateCancelled);
}

// 真实回查当前表盘。相同槽位覆盖时 ID 可能不变，保留原始对比结果。
- (void)readCurrent:(id<TSPeripheralDialInterface>)dial afterInstall:(BOOL)afterInstall {
    if (![dial respondsToSelector:@selector(fetchCurrentDial:)]) {
        [self event:@"currentUnavailable" values:@{}];
        return;
    }
    [self event:afterInstall ? @"verifyRequested" : @"baselineRequested" values:@{}];
    [dial fetchCurrentDial:^(TSDialModel *model, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (![self validSession]) return;
            BOOL valid = !error && model.dialId.length > 0;
            BOOL comparable = valid && self.originalDialID.length;
            [self event:afterInstall ? @"verification" : @"baseline" values:@{
                @"read": @(valid), @"error": @(error.code), @"dialType": @(model.dialType),
                @"slot": @(model.locationIndex), @"current": @(model.isCurrent),
                @"idChanged": comparable ? @(![model.dialId isEqualToString:self.originalDialID]) : NSNull.null}];
            if (afterInstall || !self.installRequested || !valid) return;
            self.originalDialID = model.dialId;
            [self submitImage:dial];
        });
    }];
}

// 测试图完全由本机绘制，不访问相册、麦克风、账号数据或 AI 服务。
- (void)submitImage:(id<TSPeripheralDialInterface>)dial {
    self.installRequested = NO;
    if (![self validSession] || ![self available:dial] ||
        ![dial respondsToSelector:@selector(installAIWatchFaceWithImage:options:completion:)] ||
        ![dial respondsToSelector:@selector(dialCapability)]) {
        [self event:@"installUnavailable" values:@{}];
        return;
    }
    TSDialCapability *capability = dial.dialCapability;
    CGSize size = CGSizeMake(capability.screenWidth, capability.screenHeight);
    if (!capability.supportsCustom || size.width < 1 || size.height < 1 ||
        size.width > 2048 || size.height > 2048) {
        [self event:@"unsupportedScreen" values:@{}];
        return;
    }
    UIGraphicsImageRendererFormat *format = UIGraphicsImageRendererFormat.defaultFormat;
    format.scale = 1;
    format.opaque = YES;
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:size format:format];
    UIImage *image = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [[UIColor colorWithRed:0.04 green:0.12 blue:0.27 alpha:1] setFill];
        [context fillRect:(CGRect){CGPointZero, size}];
        [UIColor.systemTealColor setFill];
        [context fillRect:CGRectMake(0, size.height * 0.22, size.width, size.height * 0.12)];
        [UIColor.systemOrangeColor setFill];
        [context fillRect:CGRectMake(0, size.height * 0.36, size.width, size.height * 0.06)];
    }];
    [self event:@"installRequested" values:@{}];
    [dial installAIWatchFaceWithImage:image options:nil completion:^(NSString *sessionID, NSError *error) {
        if (self.stopped) return;
        self.sessionID = sessionID;
        [self event:@"command" values:@{@"accepted": @(sessionID.length > 0), @"error": @(error.code)}];
    }];
}

// 串行、原子写入，按事件产生次序留存。只记录白名单数据。
- (void)event:(NSString *)name values:(NSDictionary *)values {
    NSMutableDictionary *entry = values.mutableCopy;
    entry[@"event"] = name;
    entry[@"time"] = [self.clock stringFromDate:NSDate.date];
    [self.events addObject:entry.copy];
    TSLog(@"[AIWatchFaceProbe] %@ state=%@ code=%@", name, values[@"state"], values[@"error"]);
    NSArray *events = self.events.copy;
    dispatch_async(self.writer, ^{
        NSURL *directory = [NSFileManager.defaultManager URLsForDirectory:NSDocumentDirectory
                                                                inDomains:NSUserDomainMask].firstObject;
        NSURL *file = [directory URLByAppendingPathComponent:@"TSAIWatchFaceValidation.json"];
        NSData *data = [NSJSONSerialization dataWithJSONObject:@{@"events":events} options:0 error:nil];
        if (![data writeToURL:file options:NSDataWritingAtomic error:nil]) {
            TSLog(@"[AIWatchFaceProbe] 写入记录失败");
        }
    });
}

@end
#endif
