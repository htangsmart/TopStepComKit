//
//  NSObject+WQATAudioSession.h
//  AFNetworking
//
//  Created by yown on 2024/11/15.
//

#import <Foundation/Foundation.h>
#import <AVFoundation/AVFoundation.h>

typedef NS_ENUM(NSUInteger, WQATAudioRoute) {
    kWQATDefaultAudioRoute = 0,// 默认
    kWQATIPhoneAudioRoute,// 手机
    kWQATHeadphoneAudioRoute,// 耳机
};

#define WQATAudioSampleRate 16000
#define WQATAudioChannelCount 1
#define WQATAudioPCMFormat AVAudioPCMFormatInt16
#define WQATAudioBufferSize 1024
#define WQATAudioBufferDuration 0.1

@interface NSObject (WQATAudioSession)

/// 请求麦克风权限
+ (void)wqat_requestMicrophonePermission:(void (^)(BOOL granted))completion;

/// 设置音频输入通道(默认是AVAudioSessionCategoryPlayAndRecord，AVAudioSessionModeVideoRecording)
/// - Parameter route: 默认/手机/耳机
+ (BOOL)wqat_selectAudioInputDevice:(WQATAudioRoute)route;

/// 设置音频输入通道(默认是AVAudioSessionModeVideoRecording)
/// - Parameters:
///   - route: WQATAudioRoute 类型
///   - category: AVAudioSessionCategory类型
+ (BOOL)wqat_selectAudioInputDevice:(WQATAudioRoute)route category:(AVAudioSessionCategory)category;

/// 设置音频输入通道(默认是AVAudioSessionModeVideoRecording)
/// - Parameters:
///   - route: WQATAudioRoute 类型
///   - category: AVAudioSessionCategory类型
///   - mode: AVAudioSessionMode类型
+ (BOOL)wqat_selectAudioInputDevice:(WQATAudioRoute)route category:(AVAudioSessionCategory)category mode:(AVAudioSessionMode)mode;

/// 设置音频输入通道(默认是AVAudioSessionModeVideoRecording)
/// - Parameters:
///   - route: WQATAudioRoute 类型
///   - category: AVAudioSessionCategory类型
///   - mode:  AVAudioSessionMode类型
///   - options: AVAudioSessionCategoryOptions类型
+ (BOOL)wqat_selectAudioInputDevice:(WQATAudioRoute)route
                      category:(AVAudioSessionCategory)category
                          mode:(AVAudioSessionMode)mode
                       options:(AVAudioSessionCategoryOptions)options;

/// 设置音频输出通道(同时录，同时播)
+ (void)wqat_selectAudioOutputDevice:(WQATAudioRoute)route;

/// 当前是否存在 HFP 或 A2DP 蓝牙输出。
+ (AVAudioSessionPortDescription *)wqat_currentHFPOrA2DPPortDescription;

@end

