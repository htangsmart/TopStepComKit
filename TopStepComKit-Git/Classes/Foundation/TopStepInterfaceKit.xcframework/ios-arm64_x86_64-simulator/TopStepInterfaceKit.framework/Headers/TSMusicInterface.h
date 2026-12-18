//
//  TSMusicInterface.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2025/12/2.
//

#import "TSKitBaseInterface.h"
#import "TSMusicModel.h"
#import "TSFileTransferDefines.h"
#import "TSStorageInterface.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Music list callback block type
 * @chinese 音乐列表回调块类型
 *
 * @param musics
 * EN: Array of music models, empty array if retrieval fails
 * CN: 音乐模型数组，获取失败时为空数组
 *
 * @param error
 * EN: Error information if failed, nil if successful
 * CN: 获取失败时的错误信息，成功时为nil
 */
typedef void (^TSMusicListBlock)(NSArray<TSMusicModel *> *_Nullable musics, NSError *_Nullable error);

/**
 * @brief Media action requested by the peripheral for the phone.
 * @chinese 外设请求手机执行的媒体动作。
 */
typedef NS_ENUM(NSInteger, TSMediaControlAction) {
    TSMediaControlActionSetVolume = 0,       ///< Set absolute volume / 设置绝对音量
    TSMediaControlActionIncreaseVolume,      ///< Increase volume / 增加音量
    TSMediaControlActionDecreaseVolume,      ///< Decrease volume / 降低音量
    TSMediaControlActionMuteCall,            ///< Mute an active call / 通话静音
    TSMediaControlActionUnmuteCall,          ///< Unmute an active call / 退出通话静音
    TSMediaControlActionPlay,                ///< Play / 播放
    TSMediaControlActionPause,               ///< Pause / 暂停
    TSMediaControlActionPreviousTrack,       ///< Previous track / 上一首
    TSMediaControlActionNextTrack,           ///< Next track / 下一首
};

/**
 * @brief Callback for a peripheral-originated phone media request.
 * @chinese 外设发起的手机媒体控制请求回调。
 *
 * @param action
 * EN: Requested action. The app is responsible for executing it.
 * CN: 请求执行的动作，由 App 负责实际执行。
 *
 * @param volume
 * EN: Absolute volume in 0 through 100 for SetVolume; zero and unused for other actions.
 * CN: SetVolume 时为 0 至 100 的绝对音量；其他动作时为 0，不使用。
 */
typedef void (^TSMediaControlActionBlock)(TSMediaControlAction action, NSInteger volume);

/**
 * @brief Callback for peripheral media playback status changes.
 * @chinese 外设媒体播放状态变化回调。
 *
 * @param isPlaying
 * EN: YES when the peripheral is actively playing media audio; NO otherwise.
 * CN: 外设正在播放媒体音频时为 YES，否则为 NO。
 */
typedef void (^TSMediaPlayStatusDidChangedBlock)(BOOL isPlaying);

/**
 * @brief Watch device music management interface
 * @chinese 手表设备音乐管理接口
 *
 * @discussion
 * [EN]: This interface defines all operations related to music management on the watch device, including:
 *       1. Fetch music list and storage information
 *       2. Push music to device
 *       3. Delete one or all music tracks from device
 *       4. Cancel music push operation
 *       5. Synchronize phone media volume and receive peripheral-originated phone media requests
 * [CN]: 该接口定义了与手表设备音乐管理相关的所有操作，包括：
 *       1. 获取音乐列表与存储空间信息
 *       2. 向设备推送音乐
 *       3. 从设备删除单首或全部音乐
 *       4. 取消音乐推送操作
 *       5. 同步手机媒体音量并接收外设控制手机媒体的请求
 */
@protocol TSMusicInterface <TSKitBaseInterface>

#pragma mark - Capability Check / 能力检查

/**
 * @brief Check if the device supports music push
 * @chinese 检查设备是否支持音乐推送
 *
 * @return
 * [EN]: YES if the device supports pushing music files from the phone to the watch, NO otherwise
 * [CN]: 如果设备支持从手机向手表推送音乐文件返回YES，否则返回NO
 *
 * @discussion
 * [EN]: Music push refers to the ability to transfer local music files from the phone to the watch device for offline playback.
 *       Use this method to check whether the connected device can receive, store and manage
 *       music files before invoking fetchMusicStorageSpace:, fetchAllMusics:,
 *       pushMusic:progress:success:failure:,
 *       deleteMusic:completion: or deleteAllMusicsWithCompletion:.
 * [CN]: 音乐推送指的是将手机本地音乐文件传输到手表设备以供离线播放的能力。
 *       在调用 fetchMusicStorageSpace:、fetchAllMusics:、pushMusic:progress:success:failure:、
 *       deleteMusic:completion: 或 deleteAllMusicsWithCompletion: 之前，
 *       使用此方法检查连接的设备是否具有接收、存储和管理音乐文件的能力。
 */
- (BOOL)isSupportMusicPush;

/**
 * @brief Check if the device supports music playback control
 * @chinese 检查设备是否支持音乐播放控制
 *
 * @return
 * [EN]: YES if the device supports controlling music playback (play/pause/next/previous and volume), NO otherwise
 * [CN]: 如果设备支持控制音乐播放（播放/暂停/上一首/下一首及音量）返回YES，否则返回NO
 *
 * @discussion
 * [EN]: Checks App-to-device playback and volume control.
 *       This does not gate peripheral-originated phone media requests or phone volume synchronization.
 *       Use this method to check whether the connected device can receive playback control commands
 *       before invoking playMusic:, pauseMusic:, playNextMusic:, playPreviousMusic: or device-volume control methods.
 * [CN]: 查询 App 向设备发送播放和音量控制指令的能力。
 *       此查询不限制设备控制手机媒体的监听及手机音量同步。
 *       在调用 playMusic:、pauseMusic:、playNextMusic:、playPreviousMusic: 或设备音量控制方法之前，
 *       使用此方法检查连接的设备是否具有接收播放控制指令的能力。
 */
- (BOOL)isSupportMusicControl;


#pragma mark - Music File Management / 音乐文件管理

/**
 * @brief Fetch music storage information from the device
 * @chinese 获取设备音乐存储空间信息
 *
 * @param completion
 * EN: Completion callback containing total and available storage space in bytes.
 *     The callback is invoked on the main thread. Pass nil to ignore the result.
 * CN: 完成回调，返回以字节为单位的总存储空间和可用存储空间。
 *     回调在主线程执行；传入nil表示忽略结果。
 *
 * @discussion
 * [EN]: This method returns the storage area available for music files.
 *       Some devices share this storage area with recordings or other media files.
 *       A zero available value is a valid successful result; use error to
 *       distinguish a full storage area from a query failure.
 * [CN]: 此方法返回可供音乐文件使用的存储区域信息。
 *       部分设备会与录音或其他媒体文件共享该存储区域。
 *       available为0是合法成功结果，请通过error区分空间已满和查询失败。
 */
- (void)fetchMusicStorageSpace:(nullable TSStorageSpaceResultBlock)completion;

/**
 * @brief Fetch all music list from the device
 * @chinese 获取设备上所有音乐列表
 *
 * @param completion
 * EN: Completion callback with array of all music models
 * CN: 完成回调，返回所有音乐模型数组
 *
 * @discussion
 * [EN]: This method retrieves information about all music tracks that are currently stored on the watch device.
 *       The callback will be called on the main thread.
 *       Returns an empty array if retrieval fails or no music is found.
 * [CN]: 此方法获取设备上所有当前存储的音乐曲目信息。
 *       回调将在主线程执行。
 *       如果获取失败或未找到音乐，则返回空数组。
 */
- (void)fetchAllMusics:(nonnull TSMusicListBlock)completion;

/**
 * @brief Delete a specific music from the device
 * @chinese 从设备删除指定音乐
 *
 * @param music
 * EN: Music model to delete. Its title must contain the complete device file name, including the extension.
 * CN: 要删除的音乐模型。其title必须包含带扩展名的完整设备文件名。
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the deletion was successful
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 删除操作是否成功
 *     - error: 删除失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: This method deletes a specific music track from the watch device.
 *       The music is identified by resolvedFileName from the provided TSMusicModel.
 *       The callback will be called on the main thread.
 * [CN]: 此方法从手表设备删除指定的音乐曲目。
 *       音乐通过提供的TSMusicModel中的resolvedFileName进行识别。
 *       回调将在主线程执行。
 *
 * @note
 * [EN]: - title is preferred; filePath.lastPathComponent is used when title is empty
 *       - The resolved file name must include the file extension
 *       - If the music is not found on the device, the operation will fail with an appropriate error
 * [CN]: - 优先使用title，title为空时使用filePath.lastPathComponent
 *       - 解析得到的文件名必须包含文件扩展名
 *       - 如果设备上未找到该音乐，操作将失败并返回相应错误
 */
- (void)deleteMusic:(TSMusicModel *)music completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Delete all music tracks from the device
 * @chinese 删除设备上的全部音乐
 *
 * @param completion
 * EN: Completion callback. When non-nil, it is invoked exactly once on the main thread.
 *     - success: YES only when no managed music tracks remain after the operation
 *     - error: Error information if the operation fails, nil if successful
 *     Pass nil to ignore the result; the deletion operation is still executed.
 * CN: 完成回调。非nil时保证在主线程且仅调用一次。
 *     - success: 仅当操作后不存在该接口管理的音乐曲目时为YES
 *     - error: 操作失败时的错误信息，成功时为nil
 *     传入nil表示忽略结果，删除操作仍会执行。
 */
- (void)deleteAllMusicsWithCompletion:(nullable TSCompletionBlock)completion;

/**
 * @brief Push a music track to the device
 * @chinese 向设备推送一首音乐
 *
 * @param music
 * EN: Music model to push. Must contain filePath pointing to a valid music file.
 * CN: 要推送的音乐模型。必须包含指向有效音乐文件的filePath。
 *
 * @param progress
 * EN: Progress callback, returns current push progress (0-100)
 *     Called multiple times during the push process.
 *     Uses TSFileTransferStatus to indicate transfer state:
 *     - eTSFileTransferStatusStart: Transfer starting
 *     - eTSFileTransferStatusProgress: Transferring
 * CN: 进度回调，返回当前推送进度（0-100）
 *     在推送过程中会被多次调用。
 *     使用TSFileTransferStatus表示传输状态：
 *     - eTSFileTransferStatusStart: 开始传输
 *     - eTSFileTransferStatusProgress: 传输中
 *
 * @param success
 * EN: Success callback, called when push completes successfully
 *     Uses TSFileTransferStatusSuccess to indicate success
 * CN: 成功回调，推送成功完成时调用
 *     使用TSFileTransferStatusSuccess表示成功
 *
 * @param failure
 * EN: Failure callback, called when push fails or is canceled
 *     Uses TSFileTransferStatusFailed or TSFileTransferStatusCanceled to indicate failure
 * CN: 失败回调，推送失败或被取消时调用
 *     使用TSFileTransferStatusFailed或TSFileTransferStatusCanceled表示失败
 */
- (void)pushMusic:(TSMusicModel *)music
         progress:(nullable TSFileTransferProgressBlock)progress
          success:(nullable TSFileTransferSuccessBlock)success
          failure:(nullable TSFileTransferFailureBlock)failure;

/**
 * @brief Cancel ongoing music push operation
 * @chinese 取消正在推送的音乐
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the cancellation was successful
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 取消操作是否成功
 *     - error: 取消失败时的错误信息，成功时为nil
 *
 * @note
 * [EN]: - If no push operation is in progress, calling this method has no effect
 *       - Only one music push operation can be active at a time
 * [CN]: - 如果没有正在进行的推送操作，调用此方法不会有任何效果
 *       - 同时只能有一个音乐推送操作处于活动状态
 */
- (void)cancelPushMusic:(nullable TSCompletionBlock)completion;

#pragma mark - Music Playback Control / 音乐播放控制

/**
 * @brief Start music playback on the device
 * @chinese 控制设备开始播放音乐
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the play command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 播放指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a play command to the watch device to start or resume music playback.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送播放指令以开始或恢复音乐播放。
 *       回调将在主线程执行。
 */
- (void)playMusic:(nullable TSCompletionBlock)completion;

/**
 * @brief Pause music playback on the device
 * @chinese 控制设备暂停播放音乐
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the pause command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 暂停指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a pause command to the watch device to pause the current music playback.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送暂停指令以暂停当前正在播放的音乐。
 *       回调将在主线程执行。
 */
- (void)pauseMusic:(nullable TSCompletionBlock)completion;

/**
 * @brief Skip to next track on the device
 * @chinese 控制设备播放下一首音乐
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the next-track command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 下一首指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a next-track command to the watch device.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送切换至下一首的指令。
 *       回调将在主线程执行。
 */
- (void)playNextMusic:(nullable TSCompletionBlock)completion;

/**
 * @brief Skip to previous track on the device
 * @chinese 控制设备播放上一首音乐
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the previous-track command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 上一首指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a previous-track command to the watch device.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送切换至上一首的指令。
 *       回调将在主线程执行。
 */
- (void)playPreviousMusic:(nullable TSCompletionBlock)completion;

#pragma mark - Volume Control / 音量控制

/**
 * @brief Increase the device volume by one step
 * @chinese 提高设备音量一档
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the volume-up command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 增加音量指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a volume-up command to the watch device. The actual step size is
 *       determined by the device firmware.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送提高音量指令，每次提高的具体档位由设备固件决定。
 *       回调将在主线程执行。
 */
- (void)increaseVolume:(nullable TSCompletionBlock)completion;

/**
 * @brief Decrease the device volume by one step
 * @chinese 降低设备音量一档
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the volume-down command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 降低音量指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a volume-down command to the watch device. The actual step size is
 *       determined by the device firmware.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送降低音量指令，每次降低的具体档位由设备固件决定。
 *       回调将在主线程执行。
 */
- (void)decreaseVolume:(nullable TSCompletionBlock)completion;

/**
 * @brief Mute the device
 * @chinese 设备静音
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the mute command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 静音指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a mute command to the watch device. The current volume level
 *       is preserved and can be restored via unmute.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送静音指令，当前音量值会被保留，可通过取消静音恢复。
 *       回调将在主线程执行。
 */
- (void)muteVolume:(nullable TSCompletionBlock)completion;

/**
 * @brief Unmute the device
 * @chinese 取消设备静音
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the unmute command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 取消静音指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends an unmute command to the watch device, restoring the volume
 *       level that was active before muting.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送取消静音指令，恢复至静音前的音量值。
 *       回调将在主线程执行。
 */
- (void)unmuteVolume:(nullable TSCompletionBlock)completion;

/**
 * @brief Set the device volume to a specific value
 * @chinese 设置设备具体的音量值
 *
 * @param volume
 * EN: Target volume value, range [0, 100]. Values outside the range will be clamped.
 * CN: 目标音量值，取值范围 [0, 100]，超出范围的值将被截断。
 *
 * @param completion
 * EN: Completion callback
 *     - success: Whether the set-volume command was executed successfully
 *     - error: Error information if failed, nil if successful
 * CN: 完成回调
 *     - success: 设置音量指令是否执行成功
 *     - error: 执行失败时的错误信息，成功时为nil
 *
 * @discussion
 * [EN]: Sends a set-volume command to the watch device with the specified value.
 *       The callback will be called on the main thread.
 * [CN]: 向手表设备发送设置指定音量值的指令。
 *       回调将在主线程执行。
 */
- (void)setVolume:(NSInteger)volume completion:(nullable TSCompletionBlock)completion;

#pragma mark - Phone Media Synchronization / 手机媒体同步

/**
 * @brief Synchronize the phone's current media volume to the peripheral.
 * @chinese 将手机当前媒体音量同步给外设。
 *
 * @param volume
 * EN: Actual phone media volume in 0 through 100. Out-of-range values are clamped.
 * CN: 手机实际媒体音量，范围 0 至 100，越界时截断。
 *
 * @param completion
 * EN: Optional result delivered once on the main thread. Nil does not suppress transmission.
 * CN: 可选结果回调，在主线程调用一次；传 nil 仍会发送。
 *
 * @discussion
 * [EN]: Reports phone volume state; it does not change either player's output volume.
 *       Some devices support this even without music-file transfer. Success confirms transmission.
 *       An unsupported operation returns a Music-domain error.
 * [CN]: 仅同步手机音量状态，不改变手机或设备播放器的输出音量。
 *       部分设备即使不支持音乐文件传输也能同步音量。成功表示发送完成，不支持时返回 Music 错误域的错误。
 */
- (void)updatePeripheralMediaVolume:(NSInteger)volume completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Register phone media control requests from the peripheral.
 * @chinese 注册外设控制手机媒体的请求监听。
 *
 * @param mediaControlActionBlock
 * EN: Main-thread listener. Nil unregisters it; registering again replaces the previous listener.
 * CN: 主线程监听回调；传 nil 注销，重复注册替换原监听。
 *
 * @discussion
 * [EN]: The app executes received requests and reports its actual volume through
 *       updatePeripheralMediaVolume:completion:. Call mute/unmute actions apply to calls only.
 *       Devices may accept registration before connecting, independently of music-file transfer.
 *       Pending deliveries are invalidated on replacement, unregistration, clear, or disconnect;
 *       disconnect retains the listener for reconnection. Unsupported providers do not subscribe.
 * [CN]: App 执行收到的请求，并通过 updatePeripheralMediaVolume:completion: 同步实际音量。
 *       通话静音及恢复动作只针对通话。部分设备允许在连接前注册，监听能力与音乐文件传输相互独立。
 *       替换、注销、clear 或断连时取消尚未交付的事件；断连保留监听以供重连使用。
 *       不支持的平台不订阅此事件。
 */
- (void)registerMediaControledByDevice:(nullable TSMediaControlActionBlock)mediaControlActionBlock;

@optional

/**
 * @brief Whether the peripheral is currently playing media audio.
 * @chinese 外设当前是否正在播放媒体音频。
 */
- (BOOL)isMediaPlaying;

/**
 * @brief Register a listener for peripheral media playback status changes.
 * @chinese 注册外设媒体播放状态变化监听。
 *
 * @param mediaPlayStatusBlock
 * EN: Main-thread callback delivering the latest playing state; pass nil to unregister.
 * CN: 主线程回调最新播放状态；传 nil 注销监听。
 */
- (void)registerMediaPlayStatusDidChanged:(nullable TSMediaPlayStatusDidChangedBlock)mediaPlayStatusBlock;

@end

NS_ASSUME_NONNULL_END
