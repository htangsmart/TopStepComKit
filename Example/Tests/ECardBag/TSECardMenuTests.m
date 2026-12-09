#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Ble/TSDeviceCoordinator.h"
#import "../../TopStepComKit-Git/Source/Device/DeviceRootVC/TSDeviceMenuBuilder.h"
#import "../../TopStepComKit-Git/Source/Device/ECardBag/TSECardBagVC.h"

// 旧 Provider 只暴露钱包和名片的能力查询。
@interface TSMenuCardCapabilities : NSObject
@property (nonatomic, assign, getter=isSupportPaymentCard) BOOL payment;
@property (nonatomic, assign, getter=isSupportBusinessCard) BOOL business;
@end
@implementation TSMenuCardCapabilities
@end

#ifdef TS_ECARD_HAS_TITAN_QR_API
// 可选能力查询及读写方法齐备时，Titan 才能独立启用菜单。
@interface TSMenuTitanCapabilities : TSMenuCardCapabilities
@property (nonatomic, assign, getter=isSupportTitanQRCode) BOOL titan;
@end
@implementation TSMenuTitanCapabilities
- (void)getAllTitanQRCodesCompletion:(void (^)(NSArray<TSECardModel *> *, NSError *))completion {
    completion(@[], nil);
}
- (void)setTitanQRCode:(TSECardModel *)card completion:(TSCompletionBlock)completion {
    completion(YES, nil);
}
@end
#endif

@interface TSECardMenuTests : XCTestCase
@property (nonatomic, strong) TSMenuCardCapabilities *capabilities;
@property (nonatomic, strong) TSTableViewCell *cell;
@end

@implementation TSECardMenuTests

- (void)setUp {
    [super setUp];
    self.capabilities = [TSMenuCardCapabilities new];
    self.cell = [[TSTableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:nil];
    self.cell.frame = CGRectMake(0, 0, 390, 60);
}

- (void)testDisconnectedKeepsEntryDisabled {
    self.capabilities.payment = YES;
    [self assertEntryForState:eTSBleStateDisconnected sessionReady:NO enabled:NO];
}

- (void)testConnectedBeforeSessionReadyKeepsEntryDisabled {
    self.capabilities.business = YES;
    [self assertEntryForState:eTSBleStateConnected sessionReady:NO enabled:NO];
}

- (void)testReadyWithoutCardSupportKeepsEntryDisabled {
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:NO];
}

- (void)testWalletAloneEnablesEntry {
    self.capabilities.payment = YES;
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:YES];
}

- (void)testBusinessAloneEnablesEntry {
    self.capabilities.business = YES;
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:YES];
}

#ifdef TS_ECARD_HAS_TITAN_QR_API
- (void)testTitanAloneEnablesEntry {
    TSMenuTitanCapabilities *capabilities = [TSMenuTitanCapabilities new];
    capabilities.titan = YES;
    self.capabilities = capabilities;
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:YES];
}
#endif

- (void)testReusedRowFollowsDisconnectAndReconnect {
    self.capabilities.payment = YES;
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:YES];
    [self assertEntryForState:eTSBleStateDisconnected sessionReady:NO enabled:NO];
    [self assertEntryForState:eTSBleStateConnected sessionReady:YES enabled:YES];
}

#pragma mark - 私有方法

// 调用设备页使用的菜单构造器，仅在同步调用期间替换卡包 Provider。
- (NSArray<TSValueModel *> *)featuresForSnapshot:(TSDeviceConnectionSnapshot *)snapshot {
    TopStepComKit *sdk = TopStepComKit.sharedInstance;
    id<TSECardBagInterface> original = sdk.eCardBag;
    @try {
        [sdk setValue:self.capabilities forKey:@"eCardBag"];
        return [TSDeviceMenuBuilder sectionDataWithSnapshot:snapshot].firstObject;
    } @finally {
        [sdk setValue:original forKey:@"eCardBag"];
    }
}

- (UILabel *)labelDisplayingText:(NSString *)text {
    for (UIView *view in self.cell.contentView.subviews) {
        if ([view isKindOfClass:UILabel.class] && [((UILabel *)view).text isEqualToString:text]) {
            return (UILabel *)view;
        }
    }
    return nil;
}

// 检查设备功能分组、跳转目标及真实菜单单元格的点击与箭头状态。
- (void)assertEntryForState:(TSBleConnectionState)state sessionReady:(BOOL)ready enabled:(BOOL)enabled {
    TSPeripheral *peripheral = state == eTSBleStateDisconnected ? nil : [TSPeripheral new];
    TSDeviceConnectionSnapshot *snapshot = [TSDeviceConnectionSnapshot snapshotWithSDKState:TSDemoSDKStateReady
                                                                              activeSDKType:eTSSDKTypeTPB
                                                                            connectionState:state
                                                                                 peripheral:peripheral
                                                                                      error:nil
                                                                                 hasBinding:YES
                                                                               sessionReady:ready
                                                                       connectionGeneration:1];
    NSArray<TSValueModel *> *features = [self featuresForSnapshot:snapshot];
    NSString *title = NSLocalizedString(@"ecard.title", nil);
    NSArray<TSValueModel *> *entries =
        [features filteredArrayUsingPredicate:[NSPredicate predicateWithFormat:@"valueName == %@", title]];
    XCTAssertEqual(entries.count, 1u, @"设备功能中应始终只有一个电子卡包入口");
    TSValueModel *entry = entries.firstObject;
    if (!entry) {
        return;
    }
    XCTAssertEqual(NSClassFromString(entry.vcName), TSECardBagVC.class);
    XCTAssertEqual(entry.enabled, enabled);
    [self.cell reloadCellWithModel:entry];
    [self.cell layoutIfNeeded];
    XCTAssertEqual(self.cell.userInteractionEnabled, enabled);
    UITableViewCellAccessoryType accessory =
        enabled ? UITableViewCellAccessoryDisclosureIndicator : UITableViewCellAccessoryNone;
    XCTAssertEqual(self.cell.accessoryType, accessory);
    UILabel *titleLabel = [self labelDisplayingText:title];
    XCTAssertNotNil(titleLabel);
    XCTAssertFalse(titleLabel.hidden);
    if (@available(iOS 13.0, *)) {
        UIColor *expected = enabled ? TSColor_TextPrimary : TSColor_Gray;
        XCTAssertEqualObjects([titleLabel.textColor resolvedColorWithTraitCollection:self.cell.traitCollection],
                              [expected resolvedColorWithTraitCollection:self.cell.traitCollection]);
    }
    UILabel *tip = [self labelDisplayingText:NSLocalizedString(@"general.not_supported", nil)];
    XCTAssertNotNil(tip);
    XCTAssertEqual(tip.hidden, enabled);
    UIView *hit = [self.cell hitTest:CGPointMake(50, 30) withEvent:nil];
    XCTAssertEqual(hit != nil, enabled);
}

@end
