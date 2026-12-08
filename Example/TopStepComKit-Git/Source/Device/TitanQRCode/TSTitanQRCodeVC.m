#import "TSTitanQRCodeVC.h"

@implementation TSTitanQRCodeVC

#pragma mark - 生命周期

// 复用统一卡包的读写、编辑和异常处理。
- (instancetype)init {
    return [super initWithGroup:TSCardGroupTitan];
}
@end
