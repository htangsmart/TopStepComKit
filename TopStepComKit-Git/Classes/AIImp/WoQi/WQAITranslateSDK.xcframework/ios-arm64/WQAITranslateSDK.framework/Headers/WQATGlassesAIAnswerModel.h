//
//  WQATGlassesAIAnswerModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>
#import "WQATGlassesAISocketResponseModel.h"

NS_ASSUME_NONNULL_BEGIN

@interface WQATGlassesAIAnswerModel : WQATGlassesAISocketResponseModel

@property (nonatomic, copy, nullable) NSString *text;
@property (nonatomic, copy, nullable) NSString *messageId;
@property (nonatomic, copy, nullable) NSString *status;
@property (nonatomic, copy, nullable) NSString *role;
@property (nonatomic, assign) NSUInteger startTime;

- (BOOL)isEnd;

@end

NS_ASSUME_NONNULL_END
