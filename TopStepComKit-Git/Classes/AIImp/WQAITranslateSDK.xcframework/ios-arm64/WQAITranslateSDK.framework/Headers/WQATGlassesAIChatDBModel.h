//
//  WQATGlassesAIChatDBModel.h
//  WQAITranslateSDK
//
//  Created by jasen on 2026/7/17.
//

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSUInteger, WQATGlassesAIChatModelType) {
    kWQATGlassesAIChatModelTypeUser = 0,
    kWQATGlassesAIChatModelTypeAI,
    kWQATGlassesAIChatModelTypeTime,
    kWQATGlassesAIChatModelTypeMap,
    kWQATGlassesAIChatModelTypeLoading
};

@interface WQATGlassesAIChatDBModel : NSObject

///角色： 用户0/AI1/时间2/地图3/加载中4
@property (nonatomic, assign) WQATGlassesAIChatModelType roleType;
/// 播放文件的路径，示例：耳机手机模式translate_0/20250304152211.mp3
@property (nonatomic, copy, nullable) NSString *playAudioPath;
/// 用户问题/AI回复
@property (nonatomic, copy, nullable) NSString *content;
/// 图片路径, 示例：AIGlassesChat/1750667449828.png
@property (nonatomic, copy, nullable) NSString *imageSourcePath;

/// content-回答内容 reasoning-思考内容 error-错误
@property (nonatomic, copy, nullable) NSString *contentType;
/// done-结束 processing-处理中 error-错误
@property (nonatomic, copy, nullable) NSString *status;
/// 时间戳
@property (nonatomic, copy, nullable) NSString *timestamp;

/// 地图导航相关
/// 出行方式 walking, cycling, driving, train, bus, subway, and airplane
@property (nonatomic, copy, nullable) NSString *transport;
/// 目的地经纬度 --- "114.057939,22.543527"
@property (nonatomic, copy, nullable) NSString *destinationLanLon;
/// 出发点经纬度
@property (nonatomic, copy, nullable) NSString *originLanLon;
/// 目的地地名
@property (nonatomic, copy, nullable) NSString *destinationName;
/// 出发点地名
@property (nonatomic, copy, nullable) NSString *originName;

@end

NS_ASSUME_NONNULL_END
