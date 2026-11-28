//
//  StarburstConfig.h
//  StarburstSdk
//
//  Created by liangshi on 2025/6/18.
//

#import <Foundation/Foundation.h>

typedef NS_OPTIONS(NSInteger,StarburstSdkType) {
    StarburstSdkType_Ble = 1,/// 设备鉴权+设备拾音（对话sdk内部封装耳机录音ble传输）
    StarburstSdkType_Phone = 2,/// 账号鉴权+手机拾音（对话sdk内部封装手机录音）
    StarburstSdkType_Mix = 3,/// 设备鉴权+手机拾音（对话sdk内部封装手机录音）
    StarburstSdkType_Glasses_Ble = 4,/// 眼镜板+设备鉴权（对话需要外部喂音频流）
    StarburstSdkType_Glasses_Account = 5,/// 眼镜板+账号鉴权（对话需要外部喂音频流）
};

typedef NS_ENUM(NSInteger, StarburstServiceRegion) {
    StarburstServiceRegion_Domestic = 0,/// 国内服务
    StarburstServiceRegion_Overseas = 1,/// 海外服务
};


@interface StarburstConfig : NSObject
@property (nonatomic, readonly)NSString *logs;/// 获取日志
@property (nonatomic, strong)void (^logCallback)(NSString *log);/// 日志输出回调
@property (nonatomic, assign)BOOL isDebug;/// 是否打印日志，默认false
@property (nonatomic, assign)NSInteger logLevel;/// 日志级别，0=debug,1=info,2=warn,3=error,4=none；默认warn
@property (nonatomic, assign)BOOL enableLogDesensitization;/// 日志是否脱敏，默认true
@property (nonatomic, strong)NSString *logPath;/// 日志路径，不设置不保存日志
@property (nonatomic, strong)NSString *sdkFolder;/// sdk路径，可以自定义
@property (nonatomic, strong)NSDictionary *debugInfo;/// 调试信息
@property (nonatomic, strong)NSString *user_custom_prompt_init;/// voicechat配置
@property (nonatomic, assign) CGFloat ttsSpeed;//默认1.0，范围[0.8,2]

@property (nonatomic, assign)BOOL enableEarbudsSwitchSync;/// 主从耳机切换是否同步sdk信息到耳机，默认false
@property (nonatomic, assign)BOOL enableTextSyncToDevice;/// 是否下发文字到耳机仓，默认false
/// 同传/录音转写文本下发到设备时，是否仅下发 definite=true 的结果。
/// 默认 NO：实时下发（definite=true 与 false 都下发，非 definite 且与上一句相同时自动忽略），
/// 降低单条延迟；YES：仅下发已确定(definite=true)的片段，下发更稀疏。
@property (nonatomic, assign)BOOL onlySyncDefiniteTextToDevice;
@property (nonatomic, assign)BOOL enableEmotionSyncToDevice;/// 耳机仓表情下发开关，默认false
@property (nonatomic, assign)BOOL enableSpeakerSeparate;/// 是否开启人话分离，默认false
@property (nonatomic, assign)NSInteger callRecordChannel;/// 通话录音声道数。1：单声道 ；2：⽴体声；默认单声道
@property (nonatomic, assign)StarburstServiceRegion serviceRegion;/// 服务区域，默认国内；请在注册或连接前设置
@property (nonatomic, copy, readonly)NSString *httpBaseURL;/// 当前区域的 HTTP 基地址
@property (nonatomic, copy, readonly)NSString *webSocketBaseURL;/// 当前区域的 WebSocket 基地址
//enableExternalOpusDecoder
@property (nonatomic, strong)NSString *appId;/// 分配的id
@property (nonatomic, readonly)StarburstSdkType sdkType;/// sdk类型

/// 单利
+ (instancetype)shared;

/// 切换sdk
- (void)switchTo:(StarburstSdkType)type;
@end
