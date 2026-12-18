//
//  TSUgreenVC.m
//  TopStepComKit_Example
//
//  Created by 磐石 on 2026/10/14.
//  Copyright © 2026 rd@hetangsmart.com. All rights reserved.
//

#import "TSUgreenVC.h"

#import <TopStepToolKit/TopStepToolKit.h>

#import "TSDeviceCoordinator.h"
#import "TSUgreenConfigSession.h"
#import "TSUgreenDisplay.h"
#import "TSUgreenOverlay.h"
#import "TSUgreenViews.h"

/** 接口日志里的方法名 */
static NSString *const kTSUgreenMethodSupport = @"isSupportConfig";
static NSString *const kTSUgreenMethodFetch = @"fetchConfig:";
static NSString *const kTSUgreenMethodSet = @"setConfig:completion:";

/** 三击提示在预览上停留的时长 */
static const NSTimeInterval kTSUgreenTripleOverlayDuration = 1.5;

/** 页面加载状态 */
typedef NS_ENUM(NSInteger, TSUgreenLoadState) {
    TSUgreenLoadStateLoading = 0,
    TSUgreenLoadStateLoaded,
    TSUgreenLoadStateFailed,
    TSUgreenLoadStateUnsupported,
    TSUgreenLoadStateWaiting,
};

/** 读取回调 */
typedef void (^TSUgreenFetchBlock)(TSUgreenConfigModel *_Nullable config, NSError *_Nullable error);

// 绿联页面的连接、读写和编辑状态。
@interface TSUgreenVC ()
// 当前加载状态。
@property (nonatomic, assign) TSUgreenLoadState loadState;
// 首次读取失败的原因。
@property (nonatomic, strong, nullable) NSError *loadError;
// 进入页面时的 isSupportConfig
@property (nonatomic, assign) BOOL supportsConfig;
// 比较编辑差异使用的设备配置。
@property (nonatomic, strong, nullable) TSUgreenConfigModel *baseModel;
// 当前页面编辑中的配置。
@property (nonatomic, strong, nullable) TSUgreenConfigModel *draftModel;
// 最近一次从设备读取的配置。
@property (nonatomic, strong, nullable) TSUgreenConfigModel *lastReadModel;
// 最近一次成功读取的时间。
@property (nonatomic, strong, nullable) NSDate *lastReadAt;
// 最近一次确认设备与页面一致的时间。
@property (nonatomic, strong, nullable) NSDate *syncedAt;
// 写后结果不确定时，要求重新读取的提示。
@property (nonatomic, copy, nullable) NSString *pendingReadMessage;
// 回读实值与请求存在差异。
@property (nonatomic, assign) BOOL readbackDiffers;
// 当前预览页面。
@property (nonatomic, assign) TSUgreenPreviewPage previewPage;
// 三击功能预览提示。
@property (nonatomic, strong, nullable) NSNumber *tripleOverlay;
// 三击提示的显示序号。
@property (nonatomic, assign) NSUInteger tripleToken;
// 合并时保留的设备改动。
@property (nonatomic, copy, nullable) NSArray<NSNumber *> *mergeKeptFields;
// 合并时被本次编辑覆盖的设备改动。
@property (nonatomic, copy, nullable) NSArray<NSNumber *> *mergeOverrodeFields;
// 保存前读取的最新配置，供合并提示展示。
@property (nonatomic, strong, nullable) TSUgreenConfigModel *mergeLatestModel;
// 防止过期的读取回调覆盖页面
@property (nonatomic, assign) NSUInteger loadToken;
// 保存 / 重新读取进行中
@property (nonatomic, assign, getter=isBusy) BOOL busy;
// 当前读写的进度遮罩。
@property (nonatomic, strong, nullable) TSUgreenHUD *hud;
// 当前设备配置所属的连接快照。
@property (nonatomic, strong, nullable) TSDeviceConnectionSnapshot *sessionSnapshot;
// 开始读取时取得的绿联接口，连接期间必须保持一致。
@property (nonatomic, strong, nullable) id<TSUgreenInterface> sessionInterface;
// 本页的配置读写及同一连接内的保存队列。
@property (nonatomic, strong, nullable) TSUgreenConfigSession *configSession;
// 当前尚未完成的接口日志。
@property (nonatomic, strong, nullable) TSHsdCallLogEntry *activeCall;
// 页面退出后丢弃迟到回调并停止后续读写。
@property (nonatomic, assign) BOOL pageClosed;
// 输入校验时更新颜色编辑框的确认按钮。
@property (nonatomic, weak, nullable) UIAlertAction *confirmColorAction;
@end

@implementation TSUgreenVC

#pragma mark - 生命周期

// 初始化页面并监听连接和解绑事件。
- (void)initData {
    [super initData];
    self.title = TSLocalizedString(@"ugreen.title");
    self.hue = [TSUgreenDisplay hue];
    self.usesDock = YES;
    self.previewPage = TSUgreenPreviewPageLyrics;
    self.loadState = TSUgreenLoadStateLoading;
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(ts_connectionChanged:)
                                                 name:TSDeviceConnectionSnapshotDidChangeNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(ts_connectionChanged:)
                                                 name:TSDeviceBindingDidClearNotification object:nil];
}

// 配置保存条和还原动作。
- (void)setupViews {
    [super setupViews];
    self.dock.compact = YES;
    self.dock.secondaryTitle = TSLocalizedString(@"ugreen.dock.revert");
    __weak typeof(self) weakSelf = self;
    self.dock.onSecondaryTap = ^{ [weakSelf ts_revert]; };
}

// 从其他页面返回时重新核对连接，禁止跨会话使用旧草稿。
- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    if (self.sessionSnapshot && ![self ts_sessionIsCurrent]) {
        [self ts_invalidateSession];
    } else {
        [self ts_checkReloadRequirement];
    }
}

// 页面移出导航栈即停止后续步骤，已提交的蓝牙操作等回调后再交还队列。
- (void)didMoveToParentViewController:(nullable UIViewController *)parent {
    [super didMoveToParentViewController:parent];
    if (parent) {
        return;
    }
    self.pageClosed = YES;
    [self ts_cancelActiveLog];
    [self ts_hideHUD];
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

// 清理直接展示页面等没有导航栈回调时注册的通知。
- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

#pragma mark - 基类钩子

// 业务会话和底层蓝牙连接均需就绪。
- (BOOL)connected {
    return [TSDeviceCoordinator sharedInstance].snapshot.isReady && [[TopStepComKit sharedInstance].bleConnector isConnected];
}

/** 进入页面：先判断能力，支持才读取 */
- (void)reload {
    if (self.pageClosed || self.isBusy) { return; }
    if (!self.connected) {
        [self ts_invalidateSession];
        return;
    }
    self.sessionSnapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    id<TSUgreenInterface> ugreen = [self ts_ugreen];
    self.sessionInterface = ugreen;
    self.supportsConfig = ugreen && [ugreen isSupportConfig];
    if (ugreen) {
        TSHsdCallLogEntry *entry = [self beginCall:kTSUgreenMethodSupport params:nil];
        [self finishCall:entry success:YES error:nil result:self.supportsConfig ? @"YES" : @"NO"];
    }
    if (!self.supportsConfig) {
        self.loadState = TSUgreenLoadStateUnsupported;
        [self render];
        return;
    }
    TSDeviceConnectionSnapshot *snapshot = self.sessionSnapshot;
    __weak typeof(self) weakSelf = self;
    self.configSession = [[TSUgreenConfigSession alloc] initWithInterface:ugreen
        generation:snapshot.connectionGeneration isCurrent:^BOOL{
            __strong typeof(weakSelf) strongSelf = weakSelf;
            return strongSelf && strongSelf.sessionSnapshot == snapshot &&
                !strongSelf.isMovingFromParentViewController && !strongSelf.isBeingDismissed &&
                !strongSelf.navigationController.isBeingDismissed && [strongSelf ts_sessionIsCurrent];
        }];
    [self ts_loadConfig];
}

// 同步编辑状态并刷新页面控件。
- (void)render {
    self.dirty = [self ts_changedFields].count > 0;
    [super render];
    self.reloadItem.enabled = [self ts_canReload];
}

// 按读取状态组装预览、编辑区或状态提示。
- (NSArray<UIView *> *)buildBlocks {
    self.chips = !self.sessionInterface ? @[@"comKit.ugreen", [TSUgreenDisplay platformName]] :
        @[@"comKit.ugreen", [TSUgreenDisplay platformName], self.supportsConfig ? @"isSupportConfig = YES" : @"isSupportConfig = NO"];
    NSMutableIndexSet *hueIndexes = [NSMutableIndexSet indexSetWithIndex:0];
    if (self.supportsConfig) { [hueIndexes addIndex:2]; }
    self.chipHueIndexes = hueIndexes;
    switch (self.loadState) {
        case TSUgreenLoadStateWaiting:     return @[[self ts_waitingCard]];
        case TSUgreenLoadStateUnsupported: return [self ts_unsupportedBlocks];
        case TSUgreenLoadStateLoading:     return @[[self loadingBlock:TSLocalizedString(@"ugreen.loading")]];
        case TSUgreenLoadStateFailed:      return @[[self ts_errorCard]];
        case TSUgreenLoadStateLoaded:      return [self ts_contentBlocks];
    }
    return @[];
}

// 仅在有可保存的编辑时显示保存条。
- (TSHsdDockState)dockState {
    return [self ts_changedFields].count > 0 ? TSHsdDockStateDirty : TSHsdDockStateHidden;
}

// 保存操作的标题。
- (NSString *)dockButtonTitle {
    return TSLocalizedString(@"ugreen.dock.save");
}

// 提示整包写入或连接中断。
- (nullable NSString *)dockSmall {
    return self.connected ? TSLocalizedString(@"ugreen.dock.small") : TSLocalizedString(@"ugreen.dock.offline_small");
}

// 按可编辑状态和待保存项数更新保存条。
- (void)refreshDock {
    [super refreshDock];
    NSUInteger count = [self ts_changedFields].count;
    self.dock.message = self.connected ? [NSString stringWithFormat:TSLocalizedString(@"ugreen.dock.dirty_format"), (unsigned long)count]
                                       : TSLocalizedString(@"ugreen.dock.offline");
    self.dock.buttonEnabled = [self ts_canEdit];
}

/** 返回：有未保存修改时先确认 */
- (void)handleBack {
    NSUInteger count = [self ts_changedFields].count;
    if (count == 0) {
        [self.navigationController popViewControllerAnimated:YES];
        return;
    }
    __weak typeof(self) weakSelf = self;
    TSUgreenAlertAction *keep = [TSUgreenAlertAction actionWithTitle:TSLocalizedString(@"general.continue_editing")
                                                               style:TSUgreenAlertActionStyleNormal handler:nil];
    TSUgreenAlertAction *discard = [TSUgreenAlertAction actionWithTitle:TSLocalizedString(@"general.discard")
                                                                  style:TSUgreenAlertActionStyleDestructive handler:^{
        weakSelf.dirty = NO;
        [weakSelf.navigationController popViewControllerAnimated:YES];
    }];
    [self ts_presentAlertWithSymbol:@"exclamationmark.triangle" tint:[TSHsdDisplay statusWarn]
                              title:TSLocalizedString(@"ugreen.discard.title")
                            message:[NSString stringWithFormat:TSLocalizedString(@"ugreen.discard.message_format"), (unsigned long)count]
                               code:nil actions:@[keep, discard]];
}

/** 右上角「重新读取」：有未保存修改时先确认 */
- (void)handleReload {
    if (![self ts_canReload]) { return; }
    NSUInteger count = [self ts_changedFields].count;
    if (count == 0) {
        [self ts_doReload];
        return;
    }
    __weak typeof(self) weakSelf = self;
    TSUgreenAlertAction *cancel = [TSUgreenAlertAction actionWithTitle:TSLocalizedString(@"general.cancel")
                                                                 style:TSUgreenAlertActionStyleNormal handler:nil];
    TSUgreenAlertAction *confirm = [TSUgreenAlertAction actionWithTitle:TSLocalizedString(@"ugreen.reload.confirm")
                                                                  style:TSUgreenAlertActionStyleStrong handler:^{ [weakSelf ts_doReload]; }];
    [self ts_presentAlertWithSymbol:@"arrow.clockwise" tint:self.hue
                              title:TSLocalizedString(@"ugreen.reload.title")
                            message:[NSString stringWithFormat:TSLocalizedString(@"ugreen.reload.message_format"), (unsigned long)count]
                               code:nil actions:@[cancel, confirm]];
}

/** 右上角「接口日志」：底部面板列出本页的 SDK 调用 */
- (void)openCallLog {
    NSSet<NSString *> *methods = [NSSet setWithObjects:kTSUgreenMethodSupport, kTSUgreenMethodFetch, kTSUgreenMethodSet, nil];
    NSMutableArray<UIView *> *rows = [NSMutableArray array];
    for (TSHsdCallLogEntry *entry in [TSHsdCallLog shared].entries) {
        if (![methods containsObject:entry.method]) { continue; }
        TSUgreenLogRowView *row = [[TSUgreenLogRowView alloc] init];
        [row configureWithEntry:entry];
        [rows addObject:row];
    }
    if (!rows.count) {
        [rows addObject:[self emptyWithSymbol:@"terminal" title:TSLocalizedString(@"ugreen.log.empty") text:nil code:nil]];
    }
    TSHsdSheet *sheet = [TSHsdSheet sheetWithTitle:TSLocalizedString(@"ugreen.log.title") buttonTitle:@""
                                            blocks:@[[self card:rows], [self foot:TSLocalizedString(@"ugreen.log.foot")]] onButton:nil];
    sheet.showsCloseButton = YES;
    [sheet presentFrom:self];
}

// 保存全程由同一连接的配置会话串行执行。
- (void)save {
    if (![self ts_checkSession] || ![self ts_canEdit] || ![self ts_changedFields].count) {
        return;
    }
    self.busy = YES;
    self.syncedAt = nil;
    self.readbackDiffers = NO;
    [self ts_clearMergeNotice];
    [self refreshDock];
    self.reloadItem.enabled = NO;
    NSUInteger token = ++self.loadToken;
    [self ts_showHUD:TSLocalizedString(@"ugreen.hud.waiting") detail:nil];
    __weak typeof(self) weakSelf = self;
    [self.configSession saveFrom:self.baseModel to:self.draftModel progress:^(TSUgreenSaveStep step, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || token != strongSelf.loadToken || ![strongSelf ts_checkSession]) {
            return;
        }
        [strongSelf ts_saveStep:step error:error];
    }];
}

#pragma mark - 私有方法 · 保存进度

// 每个阶段仅展示本次请求的设备数据，并分别记录写指令与回读结果。
- (void)ts_saveStep:(TSUgreenSaveStep)step error:(nullable NSError *)error {
    TSUgreenConfigSession *session = self.configSession;
    if (step == TSUgreenSaveStepInvalidated) {
        [self ts_invalidateSession];
        return;
    }
    BOOL prefetch = step == TSUgreenSaveStepWriting || step == TSUgreenSaveStepUnknownFields;
    [self ts_finishLogWithConfig:prefetch ? session.latest : session.actual error:error];
    switch (step) {
        case TSUgreenSaveStepPrefetching:
            [self.hud updateText:TSLocalizedString(@"ugreen.hud.prefetch")
                          detail:[@"1/3 " stringByAppendingString:kTSUgreenMethodFetch]];
            self.activeCall = [self beginCall:kTSUgreenMethodFetch params:TSLocalizedString(@"ugreen.log.prefetch")];
            return;
        case TSUgreenSaveStepWriting:
            self.lastReadModel = [session.latest copy];
            self.lastReadAt = [NSDate date];
            [self.hud updateText:TSLocalizedString(@"ugreen.hud.write")
                          detail:[@"2/3 " stringByAppendingString:kTSUgreenMethodSet]];
            self.activeCall = [self beginCall:kTSUgreenMethodSet params:session.sent.description];
            return;
        case TSUgreenSaveStepVerifying:
            [self.hud updateText:TSLocalizedString(@"ugreen.hud.readback")
                          detail:[@"3/3 " stringByAppendingString:kTSUgreenMethodFetch]];
            self.activeCall = [self beginCall:kTSUgreenMethodFetch params:TSLocalizedString(@"ugreen.log.readback")];
            return;
        case TSUgreenSaveStepVerified:
        case TSUgreenSaveStepMismatch:
            [self ts_applyVerification:session];
            return;
        case TSUgreenSaveStepUnknownFields:
            [self ts_adopt:session.latest];
            break;
        case TSUgreenSaveStepRejected:
            if (session.latest && session.sent) {
                self.baseModel = [session.latest copy];
                self.draftModel = [session.sent copy];
            }
            break;
        case TSUgreenSaveStepUncertain:
            self.pendingReadMessage = TSLocalizedString(@"ugreen.save.uncertain");
            break;
        case TSUgreenSaveStepVerificationFailed:
            self.pendingReadMessage = TSLocalizedString(@"ugreen.alert.readback_failed");
            break;
        case TSUgreenSaveStepPrefetchFailed:
        case TSUgreenSaveStepInvalidated:
            break;
    }
    [self ts_finishBusy];
    if (error) {
        NSString *title = step == TSUgreenSaveStepPrefetchFailed ?
            TSLocalizedString(@"ugreen.alert.prefetch_failed") : self.pendingReadMessage;
        [self ts_alertError:error title:title];
    }
}

#pragma mark - 私有方法 · 读写

/** 绿联接口（非 FitCloud / NPK / Persimwear 为 nil） */
- (nullable id<TSUgreenInterface>)ts_ugreen {
    return [TopStepComKit sharedInstance].ugreen;
}

/** 页面相对设备改过的字段 */
- (NSArray<NSNumber *> *)ts_changedFields {
    if (self.loadState != TSUgreenLoadStateLoaded || !self.baseModel || !self.draftModel ||
        self.pendingReadMessage || [self.baseModel doesModelHasError]) { return @[]; }
    return [TSUgreenDisplay changedFieldsFrom:self.baseModel to:self.draftModel];
}

// 仅允许编辑本次连接已读取且可无损写回的配置。
- (BOOL)ts_canEdit {
    return self.loadState == TSUgreenLoadStateLoaded && self.baseModel && self.draftModel &&
        !self.isBusy && !self.pendingReadMessage && ![self.baseModel doesModelHasError] &&
        ![self.draftModel doesModelHasError] && !self.configSession.requiresReload && [self ts_sessionIsCurrent];
}

/** 「重新读取」是否可用 */
- (BOOL)ts_canReload {
    return self.connected && !self.isBusy && (self.loadState == TSUgreenLoadStateWaiting ||
        (self.supportsConfig && self.loadState == TSUgreenLoadStateLoaded));
}

/** 进入页面时读取 */
- (void)ts_loadConfig {
    self.loadState = TSUgreenLoadStateLoading;
    self.loadError = nil;
    [self render];
    __weak typeof(self) weakSelf = self;
    [self ts_fetchWithNote:TSLocalizedString(@"ugreen.log.enter") completion:^(TSUgreenConfigModel *config, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf) { return; }
        if (!config) {
            strongSelf.loadState = TSUgreenLoadStateFailed;
            strongSelf.loadError = error;
            [strongSelf render];
            return;
        }
        [strongSelf ts_adopt:config];
        strongSelf.loadState = TSUgreenLoadStateLoaded;
        [strongSelf render];
    }];
}

/** 用户点「重新读取」 */
- (void)ts_doReload {
    if (![self ts_canReload]) { return; }
    if (self.loadState == TSUgreenLoadStateWaiting) { [self reload]; return; }
    if (![self ts_checkSession]) { return; }
    self.busy = YES;
    self.syncedAt = nil;
    [self render];
    [self ts_showHUD:TSLocalizedString(@"ugreen.hud.reload") detail:kTSUgreenMethodFetch];
    __weak typeof(self) weakSelf = self;
    [self ts_fetchWithNote:TSLocalizedString(@"ugreen.log.reload") completion:^(TSUgreenConfigModel *config, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf) { return; }
        if (!config) {
            [strongSelf ts_finishBusy];
            [strongSelf ts_alertError:error title:TSLocalizedString(@"ugreen.alert.reload_failed")];
            return;
        }
        [strongSelf ts_adopt:config];
        [strongSelf ts_clearMergeNotice];
        [strongSelf ts_finishBusy];
        if (![config doesModelHasError]) { [strongSelf ts_toast:TSLocalizedString(@"ugreen.toast.reloaded") bad:NO]; }
    }];
}

// 预读和写后回读产生的差异都只用于提示，不再重复写入。
- (void)ts_applyVerification:(TSUgreenConfigSession *)session {
    NSArray<NSNumber *> *changed = [self ts_changedFields];
    NSArray<NSNumber *> *deviceChanged = [TSUgreenDisplay changedFieldsFrom:self.baseModel to:session.latest];
    NSMutableArray<NSNumber *> *kept = [NSMutableArray array];
    NSMutableArray<NSNumber *> *overrode = [NSMutableArray array];
    for (NSNumber *field in deviceChanged) {
        if (![changed containsObject:field]) {
            [kept addObject:field];
        } else if (![[TSUgreenDisplay compareValueOfField:field.integerValue model:session.latest]
                     isEqualToString:[TSUgreenDisplay compareValueOfField:field.integerValue model:session.sent]]) {
            [overrode addObject:field];
        }
    }
    [self ts_adopt:session.actual];
    BOOL merged = kept.count + overrode.count > 0;
    self.mergeKeptFields = merged ? kept : nil;
    self.mergeOverrodeFields = merged ? overrode : nil;
    self.mergeLatestModel = merged ? [session.latest copy] : nil;
    NSArray<NSNumber *> *differences = [TSUgreenDisplay changedFieldsFrom:session.sent to:session.actual];
    if (differences.count) {
        self.readbackDiffers = YES;
        self.syncedAt = nil;
    }
    [self ts_finishBusy];
    if (merged) {
        [self.scrollView setContentOffset:CGPointMake(0, -self.scrollView.adjustedContentInset.top) animated:YES];
    }
    if (differences.count) {
        [self ts_presentDiffSent:session.sent read:session.actual fields:differences];
    } else {
        [self ts_toast:TSLocalizedString(@"ugreen.toast.saved") bad:NO];
    }
}

// 完成当前请求的接口日志，页面失效时不采纳迟到的配置。
- (void)ts_finishLogWithConfig:(nullable TSUgreenConfigModel *)config error:(nullable NSError *)error {
    TSHsdCallLogEntry *entry = self.activeCall;
    self.activeCall = nil;
    if (!entry || entry.finished) {
        return;
    }
    if (config && !error) {
        entry.params = [NSString stringWithFormat:@"%@ → %@", entry.params, config.description];
    }
    NSString *result = [entry.method isEqualToString:kTSUgreenMethodSet] ? @"isSuccess = YES" : @"OK";
    [self finishCall:entry success:!error error:error result:error ? nil : result];
}

// 页面初次加载和用户主动重读共用同一入口，写入前的预读不能代替用户确认。
- (void)ts_fetchWithNote:(NSString *)note completion:(TSUgreenFetchBlock)completion {
    if (![self ts_checkSession]) {
        return;
    }
    NSUInteger token = ++self.loadToken;
    self.activeCall = [self beginCall:kTSUgreenMethodFetch params:note];
    __weak typeof(self) weakSelf = self;
    [self.configSession fetchConfig:^(TSUgreenConfigModel *config, NSError *error) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || token != strongSelf.loadToken || ![strongSelf ts_checkSession]) {
            return;
        }
        [strongSelf ts_finishLogWithConfig:config error:error];
        completion(config, error);
    }];
}

/** 以设备值为准刷新页面 */
- (void)ts_adopt:(TSUgreenConfigModel *)model {
    self.baseModel = [model copy];
    self.draftModel = [model copy];
    self.lastReadModel = [model copy];
    self.lastReadAt = [NSDate date];
    self.syncedAt = [model doesModelHasError] ? nil : self.lastReadAt;
    self.readbackDiffers = NO;
    self.pendingReadMessage = nil;
}

/** 结束保存 / 重读 */
- (void)ts_finishBusy {
    self.busy = NO;
    [self ts_hideHUD];
    [self render];
}

/** 还原为设备上的值 */
- (void)ts_revert {
    if (![self ts_checkSession] || ![self ts_canEdit]) { return; }
    self.draftModel = [self.baseModel copy];
    [self render];
    [self ts_toast:TSLocalizedString(@"ugreen.toast.reverted") bad:NO];
}

/** 修改草稿并切到对应的预览视图 */
- (void)ts_editDraft:(void (^)(TSUgreenConfigModel *draft))edit page:(TSUgreenPreviewPage)page {
    if (![self ts_checkSession] || ![self ts_canEdit]) { return; }
    edit(self.draftModel);
    self.previewPage = page;
    [self render];
}

/** 选三击功能：预览上闪一下目标功能 */
- (void)ts_selectTriple:(TSUgreenTriplePressFunction)function {
    if (![self ts_checkSession] || ![self ts_canEdit]) { return; }
    self.draftModel.triplePressFunction = function;
    self.tripleOverlay = @(function);
    NSUInteger token = ++self.tripleToken;
    [self render];
    __weak typeof(self) weakSelf = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(kTSUgreenTripleOverlayDuration * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        __strong typeof(weakSelf) strongSelf = weakSelf;
        if (!strongSelf || strongSelf.pageClosed || token != strongSelf.tripleToken) { return; }
        strongSelf.tripleOverlay = nil;
        [strongSelf render];
    });
}

// 同设备断开重连也必须重新读取，旧会话不可继续操作。
- (BOOL)ts_sessionIsCurrent {
    TSDeviceConnectionSnapshot *original = self.sessionSnapshot;
    TSDeviceConnectionSnapshot *current = [TSDeviceCoordinator sharedInstance].snapshot;
    return !self.pageClosed && original.isReady && self.connected &&
        original.connectionGeneration == current.connectionGeneration && original.activeSDKType == current.activeSDKType &&
        (original.peripheral == current.peripheral || [TSPeripheral isEqualPeripheral:original.peripheral another:current.peripheral]) &&
        self.sessionInterface == [self ts_ugreen];
}

// 其他页面发生不确定写入时，当前页面也必须重新核对设备实值。
- (void)ts_checkReloadRequirement {
    if (self.configSession.requiresReload && self.baseModel && !self.busy &&
        ![self.baseModel doesModelHasError] && !self.pendingReadMessage) {
        self.syncedAt = nil;
        self.pendingReadMessage = TSLocalizedString(@"ugreen.save.uncertain");
        [self render];
    }
}

// 读写前、回调后都核对入口和连接，终止失效操作。
- (BOOL)ts_checkSession {
    if (self.pageClosed || self.isBeingDismissed || self.navigationController.isBeingDismissed) {
        [self ts_cancelActiveLog];
        return NO;
    }
    if (self.isMovingFromParentViewController) {
        [self ts_invalidateSession];
        return NO;
    }
    if (self.supportsConfig && self.sessionInterface && [self ts_sessionIsCurrent] &&
        [self.sessionInterface isSupportConfig]) {
        [self ts_checkReloadRequirement];
        return YES;
    }
    [self ts_invalidateSession];
    return NO;
}

// 中断旧请求的日志记录，避免迟到结果改变新页面状态。
- (void)ts_cancelActiveLog {
    if (self.activeCall) {
        NSError *error = TSERROR_MESSAGE(kTSErrorDomainUgreenName, eTSErrorUnConnected, kEMsgUnConnectedName);
        [self ts_finishLogWithConfig:nil error:error];
    }
}

// 换设备或解除绑定后作废旧页面的数据，停止等待，明确要求重新读取。
- (void)ts_invalidateSession {
    ++self.loadToken;
    ++self.tripleToken;
    self.sessionSnapshot = nil;
    self.sessionInterface = nil;
    self.configSession = nil;
    [self ts_cancelActiveLog];
    self.supportsConfig = NO;
    self.loadState = TSUgreenLoadStateWaiting;
    self.loadError = nil;
    self.baseModel = nil;
    self.draftModel = nil;
    self.lastReadModel = nil;
    self.lastReadAt = nil;
    self.syncedAt = nil;
    self.pendingReadMessage = nil;
    self.readbackDiffers = NO;
    self.tripleOverlay = nil;
    UIViewController *presented = self.presentedViewController;
    if (self.confirmColorAction || [presented isKindOfClass:[TSUgreenAlertController class]] ||
        [presented isKindOfClass:[TSHsdSheet class]]) {
        [presented dismissViewControllerAnimated:NO completion:nil];
    }
    [self ts_clearMergeNotice];
    [self ts_finishBusy];
}

// 收到断连、切换设备或解绑通知时使已排队的保存失效。
- (void)ts_connectionChanged:(NSNotification *)notification {
    [self onMain:^{
        if (self.pageClosed) { return; }
        if ([notification.name isEqualToString:TSDeviceBindingDidClearNotification] ||
            ![self ts_sessionIsCurrent]) { [self ts_invalidateSession]; }
    }];
}

/** 清除合并说明 */
- (void)ts_clearMergeNotice {
    self.mergeKeptFields = nil;
    self.mergeOverrodeFields = nil;
    self.mergeLatestModel = nil;
}

#pragma mark - 私有方法 · 积木

// 设备或入口变化后只允许重新检查能力及读取，不重放保存请求。
- (UIView *)ts_waitingCard {
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceCoordinator sharedInstance].snapshot;
    BOOL ready = self.connected;
    BOOL preparing = [TSUgreenConfigSession isPreparingForTransition:snapshot.isTransitioning
        connected:snapshot.connectionState == eTSBleStateConnected ready:ready];
    NSString *title = ready ? TSLocalizedString(@"ugreen.session_changed") : TSLocalizedString(@"ugreen.dock.offline");
    NSString *text = TSLocalizedString(@"ugreen.offline_banner");
    if (preparing) {
        title = TSLocalizedString(@"ugreen.error.preparing.title");
        text = TSLocalizedString(@"ugreen.error.preparing.text");
    }
    TSHsdEmptyView *empty = [self emptyWithSymbol:@"arrow.clockwise" title:title text:text code:nil];
    empty.hue = [TSHsdDisplay statusWarn];
    empty.actionTitle = TSLocalizedString(@"ugreen.reload.confirm");
    empty.actionEnabled = ready;
    __weak typeof(self) weakSelf = self;
    empty.onAction = ^{ [weakSelf reload]; };
    return [self card:@[empty]];
}

// 缺少接口和设备未声明能力分别说明，均禁止读写。
- (NSArray<UIView *> *)ts_unsupportedBlocks {
    BOOL hasInterface = self.sessionInterface != nil;
    NSString *codeFormat = hasInterface ? TSLocalizedString(@"ugreen.unsupported.code_format") : TSLocalizedString(@"ugreen.unsupported.code_nil_format");
    NSString *text = hasInterface ? TSLocalizedString(@"ugreen.unsupported.text") : TSLocalizedString(@"ugreen.unsupported.nil_text");
    TSHsdEmptyView *empty = [self emptyWithSymbol:@"earbuds.case" title:TSLocalizedString(@"ugreen.unsupported.title")
                                             text:text
                                             code:[NSString stringWithFormat:codeFormat, [TSUgreenDisplay platformName]]];
    empty.hue = [TSHsdDisplay hueTools];
    return @[[self card:@[empty]], [self foot:TSLocalizedString(@"ugreen.unsupported.foot")]];
}

/** 读取失败：错误卡 + 重试 */
- (UIView *)ts_errorCard {
    NSError *error = self.loadError;
    TSHsdEmptyView *empty = [self emptyWithSymbol:@"exclamationmark.triangle"
                                            title:[NSString stringWithFormat:TSLocalizedString(@"ugreen.error.load_title_format"), [TSUgreenDisplay errorTitle:error]]
                                             text:[TSUgreenDisplay errorText:error]
                                             code:[NSString stringWithFormat:@"%@ · %@", kTSUgreenMethodFetch, [TSUgreenDisplay errorCode:error]]];
    empty.hue = [TSHsdDisplay statusBad];
    empty.actionSymbol = @"arrow.clockwise";
    empty.actionTitle = TSLocalizedString(@"general.retry");
    empty.actionEnabled = self.connected;
    __weak typeof(self) weakSelf = self;
    empty.onAction = ^{ [weakSelf reload]; };
    return [self card:@[empty]];
}

/** 已读取：完整页面 */
- (NSArray<UIView *> *)ts_contentBlocks {
    NSMutableArray<UIView *> *blocks = [NSMutableArray array];
    TSUgreenConfigModel *draft = self.draftModel;
    NSArray<NSNumber *> *changed = [self ts_changedFields];

    if (self.readbackDiffers) {
        [blocks addObject:[self banner:TSLocalizedString(@"ugreen.diff.intro") warn:YES]];
    }
    if (self.pendingReadMessage || [self.baseModel doesModelHasError]) {
        NSString *notice = self.pendingReadMessage ?: TSLocalizedString(@"ugreen.unknown_settings");
        [blocks addObject:[self banner:notice warn:YES]];
        [blocks addObjectsFromArray:[self ts_readbackBlocks]];
        return blocks;
    }
    if (!self.readbackDiffers && (self.mergeKeptFields.count || self.mergeOverrodeFields.count)) {
        [blocks addObject:[self ts_mergeBanner]];
    }
    [blocks addObject:[self ts_previewCardWithDirty:changed.count > 0]];

    // 所有弹幕共用设备色表索引，不根据编号推断实际颜色。
    [blocks addObject:[self ts_sec:TSLocalizedString(@"ugreen.field.danmu_color") right:@"danMuColorIndex"]];
    [blocks addObject:[self card:@[[self ts_colorIndexRow]]]];
    [blocks addObject:[self foot:TSLocalizedString(@"ugreen.danmu_color.hint")]];

    // 屏幕显示：桌搭模式
    [blocks addObject:[self ts_sec:TSLocalizedString(@"ugreen.sec.display") right:@"desktopModeEnabled"]];
    __weak typeof(self) weakSelf = self;
    TSHsdRowView *deskRow = [self ts_switchRowWithSymbol:@"display" title:TSLocalizedString(@"ugreen.field.desk")
                                                subtitle:TSLocalizedString(@"ugreen.desk.sub") on:draft.isDesktopModeEnabled
                                                deviceOn:self.baseModel.isDesktopModeEnabled onToggle:^(BOOL on) {
        [weakSelf ts_editDraft:^(TSUgreenConfigModel *model) { model.desktopModeEnabled = on; } page:TSUgreenPreviewPageStand];
    }];
    [blocks addObject:[self card:@[deskRow]]];
    [blocks addObject:[self foot:TSLocalizedString(@"ugreen.desk.foot")]];

    // 常亮页面
    [blocks addObject:[self ts_sec:TSLocalizedString(@"ugreen.sec.aon")
                             right:[NSString stringWithFormat:@"alwaysOnPages = 0x%02lX", (unsigned long)draft.alwaysOnPages]]];
    [blocks addObject:[self card:@[[self ts_alwaysOnRow:TSUgreenAlwaysOnPageMusicControl], [self ts_alwaysOnRow:TSUgreenAlwaysOnPageStatus]]]];
    [blocks addObject:[self foot:TSLocalizedString(@"ugreen.aon.foot")]];

    // 充电盒三击
    [blocks addObject:[self ts_sec:TSLocalizedString(@"ugreen.sec.triple")
                             right:[NSString stringWithFormat:@"triplePressFunction = %ld", (long)draft.triplePressFunction]]];
    TSUgreenTripleChoiceView *choices = [[TSUgreenTripleChoiceView alloc] init];
    choices.hue = self.hue;
    choices.selected = draft.triplePressFunction;
    choices.deviceValue = self.baseModel.triplePressFunction;
    choices.onSelect = ^(TSUgreenTriplePressFunction function) { [weakSelf ts_selectTriple:function]; };
    [choices reload];
    [blocks addObject:choices];
    [blocks addObject:[self foot:TSLocalizedString(@"ugreen.triple.foot")]];

    // 播放器主题
    [blocks addObject:[self ts_sec:TSLocalizedString(@"ugreen.sec.lyrics")
                             right:[NSString stringWithFormat:@"playerTheme = %ld", (long)draft.playerTheme]]];
    [blocks addObject:[self card:@[[self ts_lyricsPanel]]]];
    [blocks addObject:[self foot:TSLocalizedString(@"ugreen.lyrics.foot")]];

    [blocks addObjectsFromArray:[self ts_readbackBlocks]];
    return blocks;
}

// 展示上次真实读取的五项原值，只有确认一致后才显示同步标记。
- (NSArray<UIView *> *)ts_readbackBlocks {
    NSMutableArray<UIView *> *blocks = [NSMutableArray array];
    NSString *readAt = self.lastReadAt ? [NSString stringWithFormat:TSLocalizedString(@"ugreen.readback.time_format"),
                                          [TSUgreenDisplay clockSecondsString:self.lastReadAt]] : nil;
    [blocks addObject:[self sec:TSLocalizedString(@"ugreen.sec.readback") right:readAt]];
    TSUgreenCodeBlock *code = [[TSUgreenCodeBlock alloc] init];
    code.text = self.lastReadModel.description ?: @"";
    [blocks addObject:code];

    if (![self ts_changedFields].count && self.syncedAt && !self.pendingReadMessage && !self.readbackDiffers) {
        TSUgreenSyncedPill *synced = [[TSUgreenSyncedPill alloc] init];
        synced.text = [NSString stringWithFormat:TSLocalizedString(@"ugreen.synced_format"), [TSUgreenDisplay clockString:self.syncedAt]];
        [blocks addObject:synced];
    }
    return blocks;
}

// 展示全局弹幕颜色索引，已编辑时附上原始设备值。
- (TSHsdRowView *)ts_colorIndexRow {
    NSString *title = TSLocalizedString(@"ugreen.danmu_color.index");
    NSString *value = [TSUgreenDisplay displayValueOfField:TSUgreenFieldDanMuColorIndex model:self.draftModel];
    __weak typeof(self) weakSelf = self;
    TSHsdRowView *row = [self valueRowWithSymbol:@"paintpalette" color:self.hue title:title value:value
                                          onTap:^{ [weakSelf ts_editColorIndex]; }];
    if (self.draftModel.danMuColorIndex != self.baseModel.danMuColorIndex) {
        row.attributedTitle = [TSUgreenDisplay title:title font:[UIFont systemFontOfSize:16.f weight:UIFontWeightMedium]
                                               color:[TSHsdDisplay ink] modifiedDotColor:self.hue];
        row.subtitle = [NSString stringWithFormat:TSLocalizedString(@"ugreen.was_format"), @(self.baseModel.danMuColorIndex)];
    }
    return row;
}

// 输入的是原始编码，只有通过范围校验后才转换为 UInt8。
- (void)ts_editColorIndex {
    if (![self ts_checkSession] || ![self ts_canEdit]) { return; }
    NSUInteger token = self.loadToken;
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"ugreen.field.danmu_color")
                                                                   message:TSLocalizedString(@"ugreen.danmu_color.hint")
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addTextFieldWithConfigurationHandler:^(UITextField *textField) {
        textField.keyboardType = UIKeyboardTypeNumberPad;
        textField.text = @(self.draftModel.danMuColorIndex).stringValue;
        textField.clearButtonMode = UITextFieldViewModeWhileEditing;
        [textField addTarget:self action:@selector(ts_colorInputChanged:) forControlEvents:UIControlEventEditingChanged];
    }];
    [alert addAction:[UIAlertAction actionWithTitle:TSLocalizedString(@"general.cancel") style:UIAlertActionStyleCancel handler:nil]];
    __weak typeof(self) weakSelf = self;
    UITextField *input = alert.textFields.firstObject;
    UIAlertAction *confirm = [UIAlertAction actionWithTitle:TSLocalizedString(@"general.confirm") style:UIAlertActionStyleDefault
                                                    handler:^(UIAlertAction *action) {
        __strong typeof(weakSelf) strongSelf = weakSelf;
        NSNumber *index = [TSUgreenDisplay colorIndexFromText:input.text];
        if (!index || token != strongSelf.loadToken) { return; }
        [strongSelf ts_editDraft:^(TSUgreenConfigModel *draft) {
            draft.danMuColorIndex = index.unsignedCharValue;
        } page:strongSelf.previewPage];
    }];
    self.confirmColorAction = confirm;
    [alert addAction:confirm];
    [self presentViewController:alert animated:YES completion:nil];
}

// 粘贴、清空或输入超范围的编号时禁止确认。
- (void)ts_colorInputChanged:(UITextField *)textField {
    self.confirmColorAction.enabled = [TSUgreenDisplay colorIndexFromText:textField.text] != nil;
}

/** 分组标题：右侧为等宽字段名 / 取值 */
- (TSHsdSecView *)ts_sec:(NSString *)title right:(NSString *)right {
    TSHsdSecView *sec = [self sec:title right:right];
    sec.rightMono = YES;
    return sec;
}

/** 屏端预览卡 */
- (TSUgreenPreviewCard *)ts_previewCardWithDirty:(BOOL)dirty {
    TSUgreenPreviewCard *preview = [[TSUgreenPreviewCard alloc] init];
    preview.spec = [TSUgreenScreenSpec currentSpec];
    preview.model = self.draftModel;
    preview.dirty = dirty;
    preview.page = self.previewPage;
    preview.tripleOverlay = self.tripleOverlay;
    __weak typeof(self) weakSelf = self;
    preview.onSelectPage = ^(TSUgreenPreviewPage page) {
        weakSelf.previewPage = page;
        [weakSelf render];
    };
    [preview reload];
    return preview;
}

/** 开关行：整行可点；改过时标题带圆点、副标题写出设备上的值 */
- (TSHsdRowView *)ts_switchRowWithSymbol:(NSString *)symbol title:(NSString *)title subtitle:(NSString *)subtitle
                                      on:(BOOL)on deviceOn:(BOOL)deviceOn onToggle:(void (^)(BOOL on))onToggle {
    TSHsdRowView *row = [self switchRowWithSymbol:symbol color:nil title:title subtitle:subtitle on:on onToggle:onToggle];
    BOOL modified = (on != deviceOn);
    UIFont *titleFont = [UIFont systemFontOfSize:16.f weight:UIFontWeightMedium];
    row.attributedTitle = [TSUgreenDisplay title:title font:titleFont color:[TSHsdDisplay ink] modifiedDotColor:modified ? self.hue : nil];
    NSMutableAttributedString *sub = [[NSMutableAttributedString alloc] initWithString:subtitle attributes:@{
        NSFontAttributeName: [UIFont systemFontOfSize:12.5f], NSForegroundColorAttributeName: [TSHsdDisplay textSecondary]}];
    if (modified) {
        NSString *value = deviceOn ? TSLocalizedString(@"ugreen.value.on") : TSLocalizedString(@"ugreen.value.off");
        [sub appendAttributedString:[[NSAttributedString alloc] initWithString:[NSString stringWithFormat:TSLocalizedString(@"ugreen.was_switch_format"), value]
                                                                    attributes:@{NSFontAttributeName: [UIFont systemFontOfSize:12.5f weight:UIFontWeightSemibold],
                                                                                 NSForegroundColorAttributeName: self.hue}]];
    }
    row.attributedSubtitle = sub;
    row.onTap = ^{ if (onToggle) { onToggle(!on); } };
    row.accessibilityLabel = title;
    return row;
}

/** 常亮页面的一行 */
- (TSHsdRowView *)ts_alwaysOnRow:(TSUgreenAlwaysOnPage)page {
    BOOL music = (page == TSUgreenAlwaysOnPageMusicControl);
    BOOL on = (self.draftModel.alwaysOnPages & page) != 0;
    BOOL deviceOn = (self.baseModel.alwaysOnPages & page) != 0;
    TSUgreenPreviewPage previewPage = music ? TSUgreenPreviewPageMusic : TSUgreenPreviewPageStatus;
    __weak typeof(self) weakSelf = self;
    return [self ts_switchRowWithSymbol:music ? @"music.note" : @"face.smiling"
                                  title:TSLocalizedString(music ? @"ugreen.page.music" : @"ugreen.page.status")
                               subtitle:TSLocalizedString(music ? @"ugreen.page.music.sub" : @"ugreen.page.status.sub")
                                     on:on deviceOn:deviceOn onToggle:^(BOOL value) {
        [weakSelf ts_editDraft:^(TSUgreenConfigModel *model) {
            model.alwaysOnPages = value ? (model.alwaysOnPages | page) : (model.alwaysOnPages & ~page);
        } page:previewPage];
    }];
}

/** 歌词面板 */
- (TSUgreenLyricsPanel *)ts_lyricsPanel {
    TSUgreenLyricsPanel *panel = [[TSUgreenLyricsPanel alloc] init];
    panel.hue = self.hue;
    panel.theme = self.draftModel.playerTheme;
    panel.deviceTheme = self.baseModel.playerTheme;
    __weak typeof(self) weakSelf = self;
    panel.onSelectTheme = ^(TSUgreenPlayerTheme theme) {
        [weakSelf ts_editDraft:^(TSUgreenConfigModel *model) { model.playerTheme = theme; } page:TSUgreenPreviewPageLyrics];
    };
    [panel reload];
    return panel;
}

/** 保存时合并了设备端改动的说明条 */
- (TSUgreenNoticeBanner *)ts_mergeBanner {
    NSMutableString *text = [NSMutableString string];
    NSString *separator = TSLocalizedString(@"ugreen.list_separator");
    if (self.mergeKeptFields.count) {
        NSMutableArray<NSString *> *parts = [NSMutableArray array];
        for (NSNumber *field in self.mergeKeptFields) {
            TSUgreenField identifier = field.integerValue;
            NSString *value = self.mergeLatestModel ? [TSUgreenDisplay displayValueOfField:identifier model:self.mergeLatestModel] : @"";
            [parts addObject:[NSString stringWithFormat:TSLocalizedString(@"ugreen.merge.value_format"), [TSUgreenDisplay fieldName:identifier], value]];
        }
        [text appendFormat:TSLocalizedString(@"ugreen.merge.kept_format"), [parts componentsJoinedByString:separator]];
    }
    if (self.mergeOverrodeFields.count) {
        NSMutableArray<NSString *> *parts = [NSMutableArray array];
        for (NSNumber *field in self.mergeOverrodeFields) {
            [parts addObject:[NSString stringWithFormat:@"<b>%@</b>", [TSUgreenDisplay fieldName:field.integerValue]]];
        }
        [text appendFormat:TSLocalizedString(@"ugreen.merge.overrode_format"), [parts componentsJoinedByString:separator]];
    }
    TSUgreenNoticeBanner *banner = [[TSUgreenNoticeBanner alloc] init];
    banner.hue = self.hue;
    banner.symbol = @"square.stack.3d.up";
    banner.text = text;
    __weak typeof(self) weakSelf = self;
    banner.onClose = ^{
        [weakSelf ts_clearMergeNotice];
        [weakSelf render];
    };
    return banner;
}

#pragma mark - 私有方法 · 面板与提示

/** 回读差异面板 */
- (void)ts_presentDiffSent:(TSUgreenConfigModel *)sent read:(TSUgreenConfigModel *)read fields:(NSArray<NSNumber *> *)fields {
    NSMutableArray<TSHsdDiffItem *> *items = [NSMutableArray array];
    for (NSNumber *field in fields) {
        TSUgreenField identifier = field.integerValue;
        [items addObject:[TSHsdDiffItem itemWithField:[TSUgreenDisplay sdkFieldName:identifier]
                                                 sent:[TSUgreenDisplay sdkValueOfField:identifier model:sent]
                                                 read:[TSUgreenDisplay sdkValueOfField:identifier model:read]]];
    }
    TSHsdCTAButton *ok = [[TSHsdCTAButton alloc] init];
    [ok setTitle:TSLocalizedString(@"general.got_it") symbol:nil];
    TSHsdSheet *sheet = [TSHsdSheet sheetWithTitle:TSLocalizedString(@"ugreen.diff.title") buttonTitle:@""
                                            blocks:@[[self banner:TSLocalizedString(@"ugreen.diff.intro") warn:YES],
                                                     [TSHsdSheet diffTableCardWithItems:items], ok]
                                          onButton:nil];
    sheet.showsCloseButton = YES;
    __weak TSHsdSheet *weakSheet = sheet;
    ok.onTap = ^{ [weakSheet dismiss]; };
    [sheet presentFrom:self];
}

/** 错误弹窗：title 为空时用错误本身的标题 */
- (void)ts_alertError:(nullable NSError *)error title:(nullable NSString *)title {
    NSString *errorTitle = [TSUgreenDisplay errorTitle:error];
    NSString *errorText = [TSUgreenDisplay errorText:error];
    NSString *message = title ? [NSString stringWithFormat:TSLocalizedString(@"ugreen.error.join_format"), errorTitle, errorText] : errorText;
    TSUgreenAlertAction *ok = [TSUgreenAlertAction actionWithTitle:TSLocalizedString(@"general.got_it")
                                                             style:TSUgreenAlertActionStyleStrong handler:nil];
    [self ts_presentAlertWithSymbol:@"exclamationmark.triangle" tint:[TSHsdDisplay statusBad] title:title ?: errorTitle
                            message:message code:[TSUgreenDisplay errorCode:error] actions:@[ok]];
}

/** 弹窗 */
- (void)ts_presentAlertWithSymbol:(NSString *)symbol tint:(UIColor *)tint title:(NSString *)title message:(nullable NSString *)message
                             code:(nullable NSString *)code actions:(NSArray<TSUgreenAlertAction *> *)actions {
    TSUgreenAlertController *alert = [TSUgreenAlertController alertWithSymbol:symbol tint:tint title:title message:message code:code actions:actions];
    [alert presentFrom:self];
}

/** 提示与 HUD 的容器：盖住导航栏，与原型一致 */
- (UIView *)ts_overlayHost {
    return self.navigationController.view ?: self.view;
}

// 展示短时操作提示。
- (void)ts_toast:(NSString *)text bad:(BOOL)bad {
    [TSUgreenToast showText:text bad:bad inView:[self ts_overlayHost]];
}

// 展示当前的读写阶段并阻止重复操作。
- (void)ts_showHUD:(NSString *)text detail:(nullable NSString *)detail {
    [self.hud removeFromSuperview];
    self.hud = [TSUgreenHUD showInView:[self ts_overlayHost] text:text detail:detail hue:self.hue];
}

// 读写结束或页面退出时移除遮罩。
- (void)ts_hideHUD {
    [self.hud dismiss];
    self.hud = nil;
}

@end
