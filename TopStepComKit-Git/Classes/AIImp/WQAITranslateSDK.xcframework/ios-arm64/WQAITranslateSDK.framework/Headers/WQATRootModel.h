//
//  WQATRootModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface WQATRootModel : NSObject <NSCoding, NSCopying>

/// 存储到本地时的 key；loadFromLocal、saveSelfToLocal、removeSelfFromLocal 使用
+ (NSString *)localKey;
/// 从本地读取数据，读取不到时返回 nil
+ (nullable instancetype)loadFromLocal;
/// 将自身存储到本地
- (void)saveSelfToLocal;
/// 将自身从本地删除
- (void)removeSelfFromLocal;
/// 将自身转为可存储的 data
- (NSData *)archiveData;
/// 将 data 转换为实例对象
+ (nullable instancetype)unarchiveData:(NSData *)data;

@end

NS_ASSUME_NONNULL_END
