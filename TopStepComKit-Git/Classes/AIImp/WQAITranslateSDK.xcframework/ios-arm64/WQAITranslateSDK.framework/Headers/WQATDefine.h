//
//  WQATDefine.h
//  Pods
//
//  Created by yown on 2024/12/25.
//

#ifndef WQATDefine_h
#define WQATDefine_h

#import <Foundation/Foundation.h>

static NSString *const WQATRecordState = @"WQATRecordState";

typedef NS_ENUM(NSInteger, WQATTransModeType) {
    kWQATTransModeTypeTranslator = 2,            // 翻译机模式
    kWQATTransModeTypeSimultaneousTrans = 6,     // 同声传译模式(翻译机)
};

// ********************** 单例 **************************
#define WQATSingletonInterface() \
- (instancetype)init NS_UNAVAILABLE; \
+ (instancetype)new NS_UNAVAILABLE; \
- (id)copy NS_UNAVAILABLE; \
- (id)mutableCopy NS_UNAVAILABLE;\
+ (instancetype)sharedInstance;

#define WQATSingletonImplementation() \
+ (instancetype)sharedInstance { \
    static id sharedSingleton = nil; \
    static dispatch_once_t onceToken; \
    dispatch_once(&onceToken, ^{ \
        sharedSingleton = [[self alloc] init]; \
    }); \
    return sharedSingleton; \
}

// ********************** Block **************************
typedef void(^WQATIdBlock)(id value);
typedef void(^WQATIntegerBlock)(NSInteger value);
typedef void(^WQATBoolBlock)(BOOL value);

#define WQATSafeBlock(block, ...)\
if (block) {\
    block(__VA_ARGS__);\
}\

#define WQATSafeBlockOnMainQueue(block, ...)\
dispatch_async(dispatch_get_main_queue(), ^{\
    WQATSafeBlock(block, __VA_ARGS__)\
})

#define WQATAfterBlockOnMainQueue(second, block,...)\
dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(second * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{\
    WQATSafeBlock(block, __VA_ARGS__)\
});

// ********************** weak/strong **************************
#ifndef wqat_weakify
    #define wqat_weakify(object) autoreleasepool{} __weak __typeof__(object) weak##_##object = object
#endif
#ifndef wqat_strongify
    #define wqat_strongify(object) autoreleasepool{} __typeof__(object) object = weak##_##object
#endif

#endif /* WQATDefine_h */
