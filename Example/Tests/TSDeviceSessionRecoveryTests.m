//
//  TSDeviceSessionRecoveryTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
#import <objc/runtime.h>
#import "../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"

// 通过协调器实际使用的连接状态入口驱动重连。
@interface TSDeviceCoordinator (SessionRecoveryTesting)
// 读取实际用于初始化指定平台的 Demo 配置。
- (TSKitConfigOptions *)configOptionsForSDKType:(TSSDKType)sdkType;
// 投递本次初始化对应的状态。
- (void)handleConnectionState:(TSBleConnectionState)state error:(NSError *)error sdkGeneration:(NSUInteger)generation;
@end

// 提供一条不依赖蓝牙的在线连接。
@interface TSRecoveryConnector : NSObject
@end

@implementation TSRecoveryConnector

// 控制器完成准备时始终可以访问设备。
- (BOOL)isConnected {
    return YES;
}

@end

// 不触碰应用单例，使用同一台设备并由测试决定各轮准备的完成顺序。
@interface TSRecoveryCoordinator : TSDeviceCoordinator
// 目标设备在重连前后保持不变。
@property (nonatomic, strong) TSPeripheral *device;
// 按发起顺序收集校时回调。
@property (nonatomic, strong) NSMutableArray<dispatch_block_t> *preparations;
@end

@implementation TSRecoveryCoordinator

#pragma mark - 生命周期

// 为每个测试创建独立实例，避免修改真实连接和监听。
+ (instancetype)allocWithZone:(struct _NSZone *)zone {
    return class_createInstance(self, 0);
}

#pragma mark - 私有方法

// 不向应用里的设备页面广播模拟状态。
- (void)postSnapshotDidChange {
}

// 保存回调供测试按指定顺序交付。
- (void)prepareDeviceWithCompletion:(dispatch_block_t)completion {
    [self.preparations addObject:[completion copy]];
}

// 重连时继续返回同一个对象，排除因设备标识变化而误通过。
- (TSPeripheral *)connectedPeripheralOrTarget:(TSPeripheral *)target {
    return self.device;
}

@end

// 验证同设备重连能让原弹幕索引与绿联配置使用的会话同时失效。
@interface TSDeviceSessionRecoveryTests : XCTestCase
// 独立协调器。
@property (nonatomic, strong) TSRecoveryCoordinator *coordinator;
@end

@implementation TSDeviceSessionRecoveryTests

#pragma mark - 生命周期

// 从 SDK 已经初始化且设备尚未就绪开始。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.coordinator = [[TSRecoveryCoordinator alloc] init];
    self.coordinator.device = [[TSPeripheral alloc] init];
    self.coordinator.preparations = [NSMutableArray array];
    TSDeviceConnectionSnapshot *initial = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                                                           activeSDKType:eTSSDKTypeFIT
                                                                         connectionState:eTSBleStateDisconnected
                                                                              peripheral:nil
                                                                                   error:nil
                                                                              hasBinding:NO
                                                                            sessionReady:NO
                                                                    connectionGeneration:0];
    [self.coordinator setValue:initial forKey:@"snapshot"];
    [self.coordinator setValue:[[TSRecoveryConnector alloc] init] forKey:@"connector"];
}

#pragma mark - 连接状态回归

// NPK 绑定确认等待十秒，物理建连和其他平台仍使用默认配置。
- (void)testNpkUsesTenSecondBindingConfirmation {
    TSKitConfigOptions *defaults = [[TSKitConfigOptions alloc] init];
    TSKitConfigOptions *npk = [self.coordinator configOptionsForSDKType:eTSSDKTypeTPB];
    TSKitConfigOptions *fit = [self.coordinator configOptionsForSDKType:eTSSDKTypeFIT];
    XCTAssertEqual(npk.defaultPairingConfirmationTimeout, 10);
    XCTAssertEqual(npk.defaultConnectTimeout, defaults.defaultConnectTimeout);
    XCTAssertEqual(fit.defaultPairingConfirmationTimeout, defaults.defaultPairingConfirmationTimeout);
    XCTAssertEqual(fit.defaultConnectTimeout, defaults.defaultConnectTimeout);
}

// 快速重连只收到认证中和已连接，也必须重新准备并递增业务连接序号。
- (void)testAuthenticationInvalidatesReadySessionForSameDevice {
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 1u);
    self.coordinator.preparations.firstObject();
    TSDeviceConnectionSnapshot *original = self.coordinator.snapshot;
    XCTAssertTrue(original.isReady);
    [self publish:eTSBleStateAuthenticating];
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.snapshot.peripheral, original.peripheral);
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, original.connectionGeneration + 1);
}

// 旧连接的迟到校时回调不占用新连接，也不能提前完成新一轮准备。
- (void)testOldCompletionCannotFinishOrBlockNewPreparation {
    [self publish:eTSBleStateConnected];
    [self publish:eTSBleStateDisconnected];
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    self.coordinator.preparations.firstObject();
    XCTAssertFalse(self.coordinator.snapshot.isReady);
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
    self.coordinator.preparations.lastObject();
    XCTAssertTrue(self.coordinator.snapshot.isReady);
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, 1u);
    self.coordinator.preparations.firstObject();
    self.coordinator.preparations.lastObject();
    [self publish:eTSBleStateConnected];
    XCTAssertEqual(self.coordinator.snapshot.connectionGeneration, 1u);
    XCTAssertEqual(self.coordinator.preparations.count, 2u);
}

#pragma mark - 私有方法

// 使用初始化后的第一代 SDK 投递连接事件。
- (void)publish:(TSBleConnectionState)state {
    [self.coordinator handleConnectionState:state error:nil sdkGeneration:0];
}

@end
