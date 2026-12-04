#import <XCTest/XCTest.h>
#import "../../TopStepComKit-Git/Source/Device/AIKit/Configuration/TSAIProviderSelection.h"

#if TS_BUDS_AI_INTEGRATION_AVAILABLE
@import TopStepAIKit;
@import TopStepComKit;

@interface TSAIProviderSelection (Testing)
- (NSError *)validationError;
+ (instancetype)selectionFromRecord:(NSDictionary *)record;
+ (instancetype)selectionForReportedVendor:(TSAIVendor)vendor projectSelection:(TSAIProviderSelection *)selection;
- (NSDictionary *)storageRecord;
@end

@interface TSAIProviderSelectionTests : XCTestCase
@end

@implementation TSAIProviderSelectionTests

// 配置快照只包含选定的 AI 服务，不指定设备平台。
- (void)testSelectionFreezesProviderConfiguration {
    TSAIBudsConfiguration *configuration = [TSAIBudsConfiguration configurationWithPreferredVendor:TSAIBudsVendorTypeStarBurst];
    configuration.starBurstAuthSDK = @4;
    configuration.starBurstProductId = @"original-product";
    TSAIProviderSelection *selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds
        configuration:configuration];
    configuration.starBurstProductId = @"changed-product";
    TSAIBudsConfiguration *readCopy = (id)selection.providerConfiguration;
    XCTAssertEqualObjects(readCopy.starBurstProductId, @"original-product");
    readCopy.starBurstProductId = @"changed-read-copy";
    TSAIContextConfiguration *context = selection.contextConfiguration;
    XCTAssertNil(context.platformIdentifier);
    XCTAssertEqual(context.providerType, TSAIProviderTypeAIBuds);
    XCTAssertEqualObjects([(TSAIBudsConfiguration *)context.providerConfiguration starBurstProductId], @"original-product");
}

// 空配置、组合厂商和无效 SDK 模式必须在连接前被识别。
- (void)testAIBudsSelectionRequiresExactExplicitConfiguration {
    TSAIBudsConfiguration *configuration = [TSAIBudsConfiguration configurationWithPreferredVendor:TSAIBudsVendorTypeStarBurst];
    TSAIProviderSelection *selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds
        configuration:configuration];
    XCTAssertNotNil([selection validationError]);
    configuration.starBurstProductId = @"product";
    configuration.starBurstAuthSDK = @4.5;
    selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds configuration:configuration];
    XCTAssertNotNil([selection validationError]);
    configuration.starBurstAuthSDK = @4;
    selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds configuration:configuration];
    XCTAssertNil([selection validationError]);
    configuration.preferredVendor = TSAIBudsVendorTypeAll;
    selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds configuration:configuration];
    XCTAssertNotNil([selection validationError]);
}

// WoQi 仅交给 AI Provider；连接参数中不能出现云端凭证或厂商选择。
- (void)testWoQiDoesNotAddNativeAuthenticationParameters {
    TSAIWoQiConfiguration *configuration = [[TSAIWoQiConfiguration alloc] init];
    configuration.appKey = @"fixture-key";
    configuration.appSecret = @"fixture-secret";
    TSAIProviderSelection *selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIWoQi
        configuration:configuration];
    XCTAssertNil([selection validationError]);
    TSPeripheralConnectParam *parameters = [TSPeripheralConnectParam paramWithUserId:@"fixture-user"];
    TSConnectExtraParam *originalParameters = parameters.extraParam;
    XCTAssertNil([selection prepareConnectionParameters:parameters]);
    XCTAssertEqual(parameters.extraParam, originalParameters);
    XCTAssertEqual(selection.contextConfiguration.providerType, TSAIProviderTypeAIWoQi);
    XCTAssertNil(selection.contextConfiguration.platformIdentifier);
    configuration.bundleIdentifier = @"different.bundle";
    selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIWoQi configuration:configuration];
    XCTAssertNotNil([selection validationError]);
}

// 旧记录中保留的 PCM 开关不会影响 Provider 恢复，设备格式由连接上的桥提供。
- (void)testSavedProviderRestoresWithOrWithoutLegacyPCMField {
    TSAIBudsConfiguration *configuration = [TSAIBudsConfiguration configurationWithPreferredVendor:TSAIBudsVendorTypeStarBurst];
    configuration.starBurstAuthSDK = @4;
    configuration.starBurstProductId = @"fixture-product";
    TSAIProviderSelection *original = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds
        configuration:configuration];
    NSMutableDictionary *record = [original.storageRecord mutableCopy];
    XCTAssertNil(record[@"chatPCMFormat"]);
    XCTAssertEqual([TSAIProviderSelection selectionFromRecord:record].providerType, original.providerType);
    record[@"chatPCMFormat"] = @1;
    TSAIProviderSelection *restored = [TSAIProviderSelection selectionFromRecord:record];
    XCTAssertEqual(restored.providerType, original.providerType);
    XCTAssertEqualObjects(restored.storageRecord, original.storageRecord);
}

// 启动时按设备上报的方案选取凭证，旧项目配置不能改变当前设备的 Provider。
- (void)testReportedVendorRestrictsProjectCredentials {
    TSAIWoQiConfiguration *configuration = [[TSAIWoQiConfiguration alloc] init];
    configuration.appKey = @"fixture-key";
    configuration.appSecret = @"fixture-secret";
    TSAIProviderSelection *woqi = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIWoQi
        configuration:configuration];
    XCTAssertEqual([TSAIProviderSelection selectionForReportedVendor:TSAIVendorWoQi projectSelection:woqi], woqi);
    XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorWoQi projectSelection:nil]);
    XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorUnknown projectSelection:woqi]);
    XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorTopStep projectSelection:woqi]);
    XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorStarBurst projectSelection:woqi]);
    for (NSNumber *reported in @[@(TSAIVendorStarBurst), @(TSAIVendorMltCloud)]) {
        BOOL starBurst = reported.integerValue == TSAIVendorStarBurst;
        TSAIBudsConfiguration *buds = [TSAIBudsConfiguration configurationWithPreferredVendor:
            starBurst ? TSAIBudsVendorTypeStarBurst : TSAIBudsVendorTypeMltCloud];
        TSAIProviderSelection *selection = [[TSAIProviderSelection alloc] initWithProviderType:TSAIProviderTypeAIBuds
            configuration:buds];
        XCTAssertEqual([TSAIProviderSelection selectionForReportedVendor:reported.integerValue projectSelection:selection], selection);
        TSAIVendor otherVendor = starBurst ? TSAIVendorMltCloud : TSAIVendorStarBurst;
        XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:otherVendor projectSelection:selection]);
        XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorWoQi projectSelection:selection]);
    }
}

#if TS_YANJIE_AI_AVAILABLE
// 只有上报 XKSmart 才启用岩界，由设备桥在激活时提供 MAC。
- (void)testXKSmartUsesDeviceBridgeMAC {
    TSPeripheralConnectParam *parameters = [TSPeripheralConnectParam paramWithUserId:@"fixture-user"];
    XCTAssertNil([TSAIProviderSelection prepareBudsConnectionParameters:parameters projectIdentifier:nil]);
    [TSAIProviderSelection finishBudsConnectionForProjectIdentifier:nil preferredVendor:TSAIVendorXKSmart];
    TSAIProviderSelection *selection = [TSAIProviderSelection currentSelection];
    XCTAssertEqual(selection.contextConfiguration.providerType, TSAIProviderTypeAIYanJie);
    TSAIYanJieConfiguration *configuration = (id)selection.contextConfiguration.providerConfiguration;
    XCTAssertEqual(configuration.userIdentifier.length, 0u);
    XCTAssertNil([TSAIProviderSelection selectionForReportedVendor:TSAIVendorWoQi projectSelection:selection]);
    [TSAIProviderSelection finishBudsConnectionForProjectIdentifier:nil preferredVendor:TSAIVendorUnknown];
    XCTAssertNil([TSAIProviderSelection currentSelection]);
}
#endif
@end
#endif
