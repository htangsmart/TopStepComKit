#import <Foundation/Foundation.h>

/**
 * @brief Playback request for the translated voice of a single operation.
 * @chinese 针对原操作译文语音的播放指令。停止指令本身不代表设备已经释放。
 */
typedef NS_ENUM(NSInteger, TSAIDeviceVoicePlaybackState) {
    /// @brief Unrecognized command. @chinese 未识别的指令。
    TSAIDeviceVoicePlaybackStateUnknown = -1,
    /// @brief Stop playback. @chinese 停止播放。
    TSAIDeviceVoicePlaybackStateStopped = 0,
    /// @brief Start playback. @chinese 开始播放。
    TSAIDeviceVoicePlaybackStatePlaying = 1,
    /// @brief Pause playback. @chinese 暂停播放。
    TSAIDeviceVoicePlaybackStatePaused = 2,
    /// @brief Resume playback. @chinese 继续播放。
    TSAIDeviceVoicePlaybackStateResumed = 3,
};
