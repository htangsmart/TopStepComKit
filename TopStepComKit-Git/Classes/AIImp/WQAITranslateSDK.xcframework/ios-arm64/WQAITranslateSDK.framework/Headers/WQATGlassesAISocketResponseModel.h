//
//  WQATGlassesAISocketResponseModel.h
//  WQAITranslateSDK
//

#import <Foundation/Foundation.h>
#import "WQATRootModel.h"

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSUInteger, WQATGlassesAISpeechState) {
    kWQATGlassesAISpeechStateRecogning = 0,       ///< 持续识别中
    kWQATGlassesAISpeechStateEachSentenceEnd,     ///< 每次结束一个识别段落
    kWQATGlassesAISpeechStateAllSentenceEnd,      ///< 所属业务的完整结束
    kWQATGlassesAISpeechStateCancel,              ///< 取消识别
};

@interface WQATGlassesAISocketResponseModel : WQATRootModel

/// 服务端指令类型，如 configSet / speechStarted / speechStopped / transcribe / audio
@property (nonatomic, copy) NSString *type;
/// type 为 speechStopped 时的 startTimeId，用于与本地当前会话比对
@property (nonatomic, assign) NSUInteger startTimeId;

@end

NS_ASSUME_NONNULL_END
