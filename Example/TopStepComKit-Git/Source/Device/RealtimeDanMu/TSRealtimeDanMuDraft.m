//
//  TSRealtimeDanMuDraft.m
//  TopStepComKit_Example
//

#import "TSRealtimeDanMuDraft.h"
#import "TSRootVC.h"

const NSUInteger kTSRealtimeDanMuMaxDraftCount = 5;
const NSUInteger kTSRealtimeDanMuMaxTextBytes = 128;
const NSInteger kTSRealtimeDanMuMinFontSize = 12;
const NSInteger kTSRealtimeDanMuMaxFontSize = 64;
const NSInteger kTSRealtimeDanMuMinSpeed = 10;
const NSInteger kTSRealtimeDanMuMaxSpeed = 200;

@implementation TSRealtimeDanMuDraft

#pragma mark - 生命周期

/** 默认值与 TSDanMuItem 的指定初始化保持一致 */
- (instancetype)init {
    self = [super init];
    if (self) {
        _text = @"";
        _type = TSDanMuTypeMine;
        _fontSize = 32;
        _speed = 60;
        _animation = TSDanMuAnimationNone;
        _yCoordinate = TSDanMuRandomYCoordinate;
    }
    return self;
}

#pragma mark - 公开方法

/** 创建空白草稿，保留 SDK 默认样式。 */
+ (instancetype)defaultDraft {
    return [[self alloc] init];
}

/** 按 UTF-8 字节计，与 TSDanMuItem 的 128 字节限制同口径 */
- (NSUInteger)textByteLength {
    return [self.text lengthOfBytesUsingEncoding:NSUTF8StringEncoding];
}

/** 判断草稿是否使用随机位置。 */
- (BOOL)isRandomPosition {
    return self.yCoordinate == TSDanMuRandomYCoordinate;
}

/** 重置为设备随机选位。 */
- (void)useRandomPosition {
    self.yCoordinate = TSDanMuRandomYCoordinate;
}

/** 收窄为 UInt8 前检查原始输入，防止负数或溢出值变成合法参数。 */
- (nullable TSDanMuItem *)danMuItem {
    NSInteger fontSize = self.fontSize;
    NSInteger speed = self.speed;
    if (fontSize < 1 || fontSize > UINT8_MAX || speed < 1 || speed > UINT8_MAX) {
        return nil;
    }

    TSDanMuItem *item = [TSDanMuItem itemWithText:self.text];
    item.type = self.type;
    item.fontSize = (UInt8)fontSize;
    item.speed = (UInt8)speed;
    item.animation = self.animation;
    item.yCoordinate = self.yCoordinate;
    return item;
}

/** 复用工具层的参数错误和弹幕模型的字段校验。 */
- (nullable NSError *)validate {
    TSDanMuItem *item = [self danMuItem];
    if (!item) {
        return TSERROR_MESSAGE(kTSErrorDomainRealtimeDanMuName, eTSErrorInvalidParam,
                               TSLocalizedString(@"realtime_danmu.invalid.style"));
    }
    return [item doesModelHasError];
}

#pragma mark - NSCopying

/** 复制完整草稿，保留尚未校验的输入值。 */
- (id)copyWithZone:(NSZone *)zone {
    TSRealtimeDanMuDraft *draft = [[[self class] allocWithZone:zone] init];
    draft.text = self.text;
    draft.type = self.type;
    draft.fontSize = self.fontSize;
    draft.speed = self.speed;
    draft.animation = self.animation;
    draft.yCoordinate = self.yCoordinate;
    return draft;
}

@end
