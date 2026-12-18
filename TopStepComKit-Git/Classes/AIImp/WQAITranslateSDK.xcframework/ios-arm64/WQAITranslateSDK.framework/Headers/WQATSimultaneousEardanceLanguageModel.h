//
//  WQATSimultaneousEardanceLanguageModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN


@interface WQATSimultaneousEardanceLanguageModel : NSObject

@property (nonatomic, copy) NSString *localeKey;
@property (nonatomic, copy) NSString *trueName;
@property (nonatomic, copy) NSString *microsoftAbbr;
@property (nonatomic, assign) NSInteger index;

@end

NS_ASSUME_NONNULL_END
