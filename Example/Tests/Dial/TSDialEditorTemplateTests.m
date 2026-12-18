//
//  TSDialEditorTemplateTests.m
//  TopStepComKit-Git_Tests
//

#import <XCTest/XCTest.h>
@import TopStepComKit;
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialEditorVC.h"
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialEditorState.h"
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialEditorSheet.h"
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialPreviewView.h"
#import "../../TopStepComKit-Git/Source/Device/PeripheralDial/TSDialTemplateSelectionView.h"

@interface TSDialEditorVC (TemplateTesting)
- (void)resolveStyleForTemplateURL:(NSURL *)url completion:(TSCustomDialStyleConstraintBlock)completion;
- (void)resolveImportedTemplate:(NSURL *)url name:(NSString *)name
                   confirmation:(TSDialEditorSheet *)confirmation generation:(NSUInteger)generation;
- (void)chooseTemplateSource;
- (void)closeSheet;
- (TSDialDraft *)installationDraftWithVideoURL:(NSURL *)videoURL;
- (UIImage *)composeInstallationPreview:(TSDialDraft *)draft videoURL:(NSURL *)videoURL renderTime:(BOOL)renderTime;
- (void)buildInstallationDraftWithVideoURL:(NSURL *)videoURL;
- (void)reviewBuiltTemplate;
- (BOOL)isInstalling;
- (void)installBuiltArtifact;
- (void)failInstallation:(NSString *)message;
@end

// 模拟允许叠加时间的设备能力。
@interface TSDialTemplatePreviewCapability : NSObject
@end
@implementation TSDialTemplatePreviewCapability
- (BOOL)supportsComponent { return YES; }
- (BOOL)shouldRenderTimeInPreview { return YES; }
@end

// 正常合成与草稿装配执行生产实现，仅替换失败结果并截获传输和错误。
@interface TSDialEditorTemplateFixtureVC : TSDialEditorVC
// 延迟返回布局，覆盖用户在请求期间退出确认的情况。
@property (nonatomic, copy) TSCustomDialStyleConstraintBlock pendingResolution;
// 是否发起传输及失败提示。
@property (nonatomic, assign) BOOL transmitted;
@property (nonatomic, copy) NSString *failureMessage;
// 仅替换预览合成结果，覆盖缺图及尺寸错误的停止条件。
@property (nonatomic, assign) BOOL usesPreviewOverride;
@property (nonatomic, strong, nullable) UIImage *previewOverride;
@end

@implementation TSDialEditorTemplateFixtureVC
- (void)resolveStyleForTemplateURL:(NSURL *)url completion:(TSCustomDialStyleConstraintBlock)completion {
    self.pendingResolution = completion;
}
- (void)installBuiltArtifact { self.transmitted = YES; }
- (void)failInstallation:(NSString *)message { self.failureMessage = message; }
// 缺图或尺寸错误通过替身注入，正常路径仍执行真实合成。
- (UIImage *)composeInstallationPreview:(TSDialDraft *)draft videoURL:(NSURL *)videoURL renderTime:(BOOL)renderTime {
    if (self.usesPreviewOverride) {
        return self.previewOverride;
    }
    return [super composeInstallationPreview:draft videoURL:videoURL renderTime:renderTime];
}
@end

@interface TSDialEditorTemplateTests : XCTestCase
// 本例专属目录与真实编辑状态。
@property (nonatomic, strong) NSURL *directoryURL;
@property (nonatomic, strong) TSDialEditorState *state;
@property (nonatomic, strong) TSDialEditorTemplateFixtureVC *editor;
@property (nonatomic, strong) UIImage *background;
@end

@implementation TSDialEditorTemplateTests

#pragma mark - 生命周期

// 通过公开模型创建离线编辑输入，不依赖 Provider 内部类型。
- (void)setUp {
    [super setUp];
    self.continueAfterFailure = NO;
    self.directoryURL = [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString]];
    XCTAssertTrue([[NSFileManager defaultManager] createDirectoryAtURL:self.directoryURL
        withIntermediateDirectories:YES attributes:nil error:nil]);
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(16, 16)];
    self.background = [renderer imageWithActions:^(UIGraphicsImageRendererContext *context) {
        [UIColor.greenColor setFill];
        UIRectFill(CGRectMake(0, 0, 16, 16));
    }];
    self.state = [[TSDialEditorState alloc] init];
    [self.state setValue:@(TSDialDraftTypeSingleImage) forKey:@"draftType"];
    self.state.images = @[@{@"name":@"test", @"image":self.background, @"source":self.background}];
    self.state.templateFileURL = [self.directoryURL URLByAppendingPathComponent:@"template.bin"];
    self.state.templateName = @"template.bin";
    NSData *fileData = [@"fixture" dataUsingEncoding:NSUTF8StringEncoding];
    XCTAssertTrue([fileData writeToURL:self.state.templateFileURL atomically:YES]);
    XCTAssertTrue([fileData writeToURL:[self.directoryURL URLByAppendingPathComponent:@"package.bin"] atomically:YES]);
    self.editor = [[TSDialEditorTemplateFixtureVC alloc] initWithState:self.state];
    self.editor.view = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 390, 844)];
    TSCustomDialStyleConstraint *constraint = [[TSCustomDialStyleConstraint alloc]
        initWithScreenSize:CGSizeMake(16, 16) screenShape:eTSPeriphShapeSquare styles:@[] positions:@[] allowColorTint:NO];
    [self.editor setValue:constraint forKey:@"styleConstraint"];
    TSPeripheralScreen *screen = [[TSPeripheralScreen alloc] init];
    screen.screenSize = CGSizeMake(16, 16);
    screen.dialPreviewSize = CGSizeMake(8, 8);
    screen.shape = eTSPeriphShapeSquare;
    screen.screenBorderRadius = 1;
    [self.editor setValue:screen forKey:@"screen"];
    [self.editor setValue:[[TSDialEditorSheet alloc] init] forKey:@"sheet"];
    [self.editor setValue:[self.state copy] forKey:@"installationState"];
}

// 删除本例专属文件。
- (void)tearDown {
    self.editor = nil;
    [[NSFileManager defaultManager] removeItemAtURL:self.directoryURL error:nil];
    [super tearDown];
}

#pragma mark - 测试

// 新模板在解析成功后才切换，预览与冻结草稿都使用解析出的右侧区域。
- (void)testLocalTemplateLayoutAppliesToEditorAndInstallationAndCanBeRestored {
    TSPeripheralScreen *screen = [self.editor valueForKey:@"screen"];
    screen.screenSize = CGSizeMake(402, 256);
    screen.dialPreviewSize = CGSizeMake(268, 170);
    self.state.timePosition = eTSDialTimePositionRight;
    self.state.timeStyle = eTSDialTimeStyle4;
    self.state.timeColor = @"FF0000";
    NSURL *previousURL = self.state.templateFileURL;
    NSURL *localURL = [self.directoryURL URLByAppendingPathComponent:@"local.zip"];
    TSCustomDialStyleConstraint *automatic = [self constraintWithRightFrame:CGRectMake(114, 28, 278, 200)];
    TSCustomDialStyleConstraint *local = [self constraintWithRightFrame:CGRectMake(202, 76, 180, 105)];
    [self.editor setValue:automatic forKey:@"automaticStyleConstraint"];
    [self.editor setValue:automatic forKey:@"styleConstraint"];
    [self.editor setValue:@{@(self.state.timeStyle):self.background} forKey:@"styleImages"];
    [self.editor setValue:[[TSDialTemplatePreviewCapability alloc] init] forKey:@"capability"];
    [self.editor setValue:@YES forKey:@"editorReady"];
    TSDialEditorSheet *confirmation = [self.editor valueForKey:@"sheet"];
    TSDialTemplateSelectionView *selection = [[TSDialTemplateSelectionView alloc] initWithFrame:CGRectZero];
    [confirmation.contentView addSubview:selection];
    [self.editor setValue:selection forKey:@"templateSelectionView"];
    [self.editor resolveImportedTemplate:localURL name:@"local.zip" confirmation:confirmation generation:0];
    XCTAssertEqualObjects(self.state.templateFileURL, previousURL);
    XCTAssertEqual([self.editor valueForKey:@"styleConstraint"], automatic);
    self.editor.pendingResolution(local, nil);
    XCTAssertEqualObjects(self.state.templateFileURL, localURL);
    TSDialPreviewView *preview = [self.editor valueForKey:@"previewView"];
    preview.frame = CGRectMake(0, 0, 390, 260);
    [preview layoutIfNeeded];
    UIImageView *timeView = [preview valueForKey:@"timeView"];
    XCTAssertFalse(timeView.hidden);
    CGSize canvas = timeView.superview.bounds.size;
    XCTAssertGreaterThan(canvas.width, 0);
    XCTAssertEqualWithAccuracy(timeView.frame.origin.x, 202 * canvas.width / 402, 0.01);
    XCTAssertEqualWithAccuracy(timeView.frame.origin.y, 76 * canvas.height / 256, 0.01);
    XCTAssertEqualWithAccuracy(timeView.frame.size.width, 180 * canvas.width / 402, 0.01);
    XCTAssertEqualWithAccuracy(timeView.frame.size.height, 105 * canvas.height / 256, 0.01);
    [self.editor setValue:[self.state copy] forKey:@"installationState"];
    self.state.timePosition = eTSDialTimePositionLeft;
    TSDialDraft *draft = [self.editor installationDraftWithVideoURL:nil];
    XCTAssertEqualObjects(draft.templateFilePath, localURL.path);
    XCTAssertTrue(CGRectEqualToRect(draft.items.firstObject.time.timeRect, CGRectMake(202, 76, 180, 105)));
    XCTAssertEqual(draft.items.firstObject.time.timePosition, eTSDialTimePositionRight);
    XCTAssertTrue([self preview:draft.previewImage containsRedAt:CGPointMake(193, 84)]);
    XCTAssertFalse([self preview:draft.previewImage containsRedAt:CGPointMake(90, 32)]);
    [self.editor chooseTemplateSource];
    TSDialEditorSheet *templateSheet = [self.editor valueForKey:@"templateSheet"];
    XCTAssertNotNil(templateSheet.onSecondary);
    templateSheet.onSecondary();
    XCTAssertNil(self.state.templateFileURL);
    XCTAssertEqual([self.editor valueForKey:@"styleConstraint"], automatic);
    XCTAssertEqual([preview valueForKey:@"constraint"], automatic);
}

// 退出后才回调的解析结果不能覆盖原模板或留下暂存文件。
- (void)testLateLocalTemplateLayoutDoesNotChangeCurrentSelection {
    NSURL *previousURL = self.state.templateFileURL;
    NSURL *pendingURL = [self.directoryURL URLByAppendingPathComponent:@"pending.zip"];
    XCTAssertTrue([[NSFileManager defaultManager] copyItemAtURL:previousURL toURL:pendingURL error:nil]);
    TSDialEditorSheet *confirmation = [self.editor valueForKey:@"sheet"];
    TSCustomDialStyleConstraint *original = [self.editor valueForKey:@"styleConstraint"];
    [self.editor resolveImportedTemplate:pendingURL name:@"pending.zip" confirmation:confirmation generation:0];
    [self.editor closeSheet];
    self.editor.pendingResolution([self constraintWithRightFrame:CGRectMake(202, 76, 180, 105)], nil);
    XCTAssertEqualObjects(self.state.templateFileURL, previousURL);
    XCTAssertEqual([self.editor valueForKey:@"styleConstraint"], original);
    XCTAssertFalse([[NSFileManager defaultManager] fileExistsAtPath:pendingURL.path]);
}

// 解析失败时恢复操作入口，并保留先前选中的文件和布局。
- (void)testInvalidLocalTemplateKeepsPreviousFileAndLayout {
    NSURL *previousURL = self.state.templateFileURL;
    NSURL *invalidURL = [self.directoryURL URLByAppendingPathComponent:@"invalid.zip"];
    XCTAssertTrue([[NSFileManager defaultManager] copyItemAtURL:previousURL toURL:invalidURL error:nil]);
    TSDialEditorSheet *confirmation = [self.editor valueForKey:@"sheet"];
    TSCustomDialStyleConstraint *original = [self.editor valueForKey:@"styleConstraint"];
    [self.editor setValue:@YES forKey:@"importingTemplate"];
    [self.editor resolveImportedTemplate:invalidURL name:@"invalid.zip" confirmation:confirmation generation:0];
    self.editor.pendingResolution(nil, [NSError errorWithDomain:NSCocoaErrorDomain code:NSFileReadCorruptFileError
                                                      userInfo:@{NSLocalizedDescriptionKey:@"模板损坏"}]);
    XCTAssertFalse([[self.editor valueForKey:@"importingTemplate"] boolValue]);
    XCTAssertEqualObjects(self.state.templateFileURL, previousURL);
    XCTAssertEqual([self.editor valueForKey:@"styleConstraint"], original);
    XCTAssertFalse([[NSFileManager defaultManager] fileExistsAtPath:invalidURL.path]);
    XCTAssertTrue([[NSFileManager defaultManager] fileExistsAtPath:previousURL.path]);
}

// 本地模板保留冻结路径，新合成的同一张预览同时交给 SDK 和手机显示。
- (void)testDraftUsesFrozenLocalTemplateAndIncludesComposedPreview {
    NSURL *frozenURL = self.state.templateFileURL;
    self.state.templateFileURL = nil;
    [self.editor setValue:self.background forKey:@"installationPreview"];
    TSDialDraft *draft = [self.editor installationDraftWithVideoURL:nil];
    XCTAssertEqualObjects(draft.templateFilePath, frozenURL.path);
    XCTAssertEqual(draft.items.count, 1);
    XCTAssertNotNil(draft.items.firstObject.image);
    UIImage *preview = [self.editor valueForKey:@"installationPreview"];
    XCTAssertNotNil(preview);
    XCTAssertNotEqual(preview, self.background, @"不能复用先前缓存的旧预览");
    XCTAssertTrue(CGSizeEqualToSize(preview.size, CGSizeMake(8, 8)));
    XCTAssertEqual(draft.previewImage, preview, @"草稿必须传入手机显示使用的同一张成品预览");
}

// 合成失败时停止造包，不能不传预览而悄悄交由 SDK 重做。
- (void)testMissingComposedPreviewStopsBeforeBuilding {
    self.editor.usesPreviewOverride = YES;
    self.editor.previewOverride = nil;
    [self.editor setValue:self.background forKey:@"installationPreview"];
    XCTAssertNil([self.editor installationDraftWithVideoURL:nil]);
    XCTAssertNil([self.editor valueForKey:@"installationPreview"]);
    [self.editor buildInstallationDraftWithVideoURL:nil];
    XCTAssertEqualObjects(self.editor.failureMessage, @"预览图生成失败，请返回编辑后重试");
    XCTAssertFalse(self.editor.transmitted);
}

// 尺寸不符同样停止，避免手机显示的图片与包内预览来源不同。
- (void)testWrongSizeComposedPreviewStopsBeforeBuilding {
    self.editor.usesPreviewOverride = YES;
    self.editor.previewOverride = self.background;
    [self.editor setValue:self.background forKey:@"installationPreview"];
    XCTAssertNil([self.editor installationDraftWithVideoURL:nil]);
    XCTAssertNil([self.editor valueForKey:@"installationPreview"]);
    [self.editor buildInstallationDraftWithVideoURL:nil];
    XCTAssertEqualObjects(self.editor.failureMessage, @"预览图生成失败，请返回编辑后重试");
    XCTAssertFalse(self.editor.transmitted);
}

// 已返回新预览也不能直接传输，必须保留在确认阶段。
- (void)testBuiltPreviewWaitsForExplicitConfirmation {
    NSURL *previewURL = [self.directoryURL URLByAppendingPathComponent:@"preview.png"];
    XCTAssertTrue([UIImagePNGRepresentation(self.background) writeToURL:previewURL atomically:YES]);
    TSDialArtifact *artifact = [[TSDialArtifact alloc] initWithDialType:eTSDialTypeCustomer dialId:@"test"
        filePath:[self.directoryURL URLByAppendingPathComponent:@"package.bin"].path previewFilePath:previewURL.path];
    [self.editor setValue:artifact forKey:@"builtArtifact"];
    [self.editor reviewBuiltTemplate];
    XCTAssertFalse(self.editor.transmitted);
    XCTAssertNil(self.editor.failureMessage);
    XCTAssertTrue([self.editor isInstalling]);
    XCTAssertNotNil([self.editor valueForKey:@"installationPreview"]);
    TSDialEditorSheet *sheet = [self.editor valueForKey:@"sheet"];
    XCTAssertEqualObjects(sheet.title, @"确认制作结果");
    XCTAssertFalse(sheet.allowsDismissal);
    XCTAssertNotNil(sheet.onPrimary);
    XCTAssertNotNil(sheet.onSecondary);
}

// SDK 没有可读取的预览时停止，不能复用旧预览继续安装。
- (void)testMissingPreviewFailsWithoutTransmitting {
    TSDialArtifact *artifact = [[TSDialArtifact alloc] initWithDialType:eTSDialTypeCustomer dialId:@"test"
        filePath:[self.directoryURL URLByAppendingPathComponent:@"package.bin"].path previewFilePath:nil];
    [self.editor setValue:artifact forKey:@"builtArtifact"];
    [self.editor reviewBuiltTemplate];
    XCTAssertFalse(self.editor.transmitted);
    XCTAssertTrue([self.editor.failureMessage containsString:@"预览"]);
}

#pragma mark - 私有方法

// 仅布局不同，预览素材和样式沿用同一份。
- (TSCustomDialStyleConstraint *)constraintWithRightFrame:(CGRect)frame {
    TSCustomDialStyleOption *style = [[TSCustomDialStyleOption alloc] initWithStyle:eTSDialTimeStyle4
        previewImageURL:[self.directoryURL URLByAppendingPathComponent:@"time.png"] size:frame.size];
    TSCustomDialPositionOption *position = [[TSCustomDialPositionOption alloc]
        initWithPosition:eTSDialTimePositionRight frame:frame];
    return [[TSCustomDialStyleConstraint alloc] initWithScreenSize:CGSizeMake(402, 256)
        screenShape:eTSPeriphShapeSquare styles:@[style] positions:@[position] allowColorTint:YES];
}

// 从合成成品里读取一个像素，验证时间层并未继续绘制在旧位置。
- (BOOL)preview:(UIImage *)preview containsRedAt:(CGPoint)point {
    uint8_t pixel[4] = {0};
    CGImageRef sample = CGImageCreateWithImageInRect(preview.CGImage, (CGRect){point, CGSizeMake(1, 1)});
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(pixel, 1, 1, 8, 4, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextDrawImage(context, CGRectMake(0, 0, 1, 1), sample);
    CGContextRelease(context);
    CGColorSpaceRelease(space);
    CGImageRelease(sample);
    return pixel[0] > 200 && pixel[1] < 50;
}

@end
