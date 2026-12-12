//
//  WQATGlassesAIMessageModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>
#import "WQATGlassesAISocketResponseModel.h"

NS_ASSUME_NONNULL_BEGIN

@interface WQATGlassesAIMessageModel : WQATGlassesAISocketResponseModel

@property (nonatomic, copy) NSString *messageId;
@property (nonatomic, copy, nullable) NSString *text;
@property (nonatomic, copy, nullable) NSString *language;
@property (nonatomic, copy, nullable) NSString *targetText;
@property (nonatomic, copy, nullable) NSString *targetLanguage;
@property (nonatomic, copy, nullable) NSString *status;
@property (nonatomic, assign) NSUInteger startTime;
@property (nonatomic, assign) NSUInteger endTime;

- (BOOL)isEnd;

@end

NS_ASSUME_NONNULL_END
