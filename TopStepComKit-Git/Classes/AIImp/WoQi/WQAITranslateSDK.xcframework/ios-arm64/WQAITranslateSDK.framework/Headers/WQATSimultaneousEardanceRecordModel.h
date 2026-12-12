//
//  WQATSimultaneousEardanceRecordModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN


@interface WQATSimultaneousEardanceRecordModel : NSObject

/// 原文内容
@property (nonatomic, copy) NSString *originalStr;
/// 翻译后的内容
@property (nonatomic, copy) NSString *translateStr;
/// 时间戳，作为本地记录主键
@property (nonatomic, copy) NSString *translateTimestamp;
/// 服务端 sessionId
@property (nonatomic, copy) NSString *sessionId;
/// 服务端 startTime
@property (nonatomic, assign) uint64_t startTime;
/// 服务端 messageId
@property (nonatomic, assign) uint32_t messageId;

@end

NS_ASSUME_NONNULL_END
