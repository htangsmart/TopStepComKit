//
//  WQATNormalTranslateRecordModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface WQATNormalTranslateRecordModel : NSObject

@property (nonatomic, copy, nullable) NSString *originalStr;
@property (nonatomic, copy, nullable) NSString *translateStr;
@property (nonatomic, copy, nullable) NSString *translateTimestamp;
@property (nonatomic, copy, nullable) NSString *sessionId;
@property (nonatomic, assign) uint64_t startTime;
@property (nonatomic, assign) uint32_t messageId;
@property (nonatomic, assign) BOOL isRight;
@property (nonatomic, copy, nullable) NSString *playAudioPath;

@end

NS_ASSUME_NONNULL_END
