//
//  TSAudioDiagnosticManager.h
//  TopStepToolKit
//
//  Created by 磐石 on 2026/12/30.
//

#import <Foundation/Foundation.h>
#import "TSAudioDiagnosticWriter.h"

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief Admission, storage limits and cleanup for device Opus diagnostic files
 * @chinese 设备 Opus 诊断文件的准入、存储限额与清理
 *
 * @discussion
 * [EN]: Diagnostic audio is captured only while both the SDK logging switch and the audio
 *       diagnostics switch are effective. Files live under
 *       `Documents/TopStepComKit/AudioDiagnostics/`, each file is at most 10 MB, the total
 *       is at most 100 MB and files are kept for 72 hours. Diagnostic failures never
 *       affect the business audio path.
 * [CN]: 只有 SDK 日志开关和音频诊断开关同时生效时才采集诊断音频。文件位于
 *       `Documents/TopStepComKit/AudioDiagnostics/`，单个文件最多 10 MB，合计最多 100 MB，
 *       保留 72 小时。诊断失败不影响业务音频链路。
 */
@interface TSAudioDiagnosticManager : NSObject

/**
 * @brief Direct initialization is unavailable.
 * @chinese 不支持直接创建管理器，请使用 sharedManager。
 *
 * @return
 * EN: No instance can be obtained through this method.
 * CN: 此方法不可用，无法通过它获取实例。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Direct creation is unavailable.
 * @chinese 不支持直接创建管理器，请使用 sharedManager。
 *
 * @return
 * EN: No instance can be obtained through this method.
 * CN: 此方法不可用，无法通过它获取实例。
 */
+ (instancetype)new NS_UNAVAILABLE;

/**
 * @brief Shared manager of the process
 * @chinese 进程内共享的管理器
 *
 * @return
 * EN: The shared manager
 * CN: 共享的管理器实例
 */
+ (instancetype)sharedManager;

/**
 * @brief Snapshot of the current capture token
 * @chinese 读取当前采集代次的快照
 *
 * @discussion
 * [EN]: Read it once when a capture begins, before the begin event is dispatched
 *       asynchronously, and pass the same value to beginWriterForPlatform. Never refill
 *       it later from the current state.
 * [CN]: 在采音开始、开始事件首次异步派发之前读取一次，并把同一个值传给
 *       beginWriterForPlatform。禁止事后用当前状态回填。
 *
 * @return
 * EN: A token while both switches are effective, otherwise nil
 * CN: 两个开关同时生效时返回代次，否则返回 nil
 */
+ (nullable NSUUID *)currentCaptureToken;

/**
 * @brief Register one device audio capture and get its writer
 * @chinese 登记一段设备采音并取得写入器
 *
 * @discussion
 * [EN]: Call it once per capture. No directory or file is created until the first valid
 *       unit is written. The platform must finish the writer on every end, failure and
 *       reset path.
 * [CN]: 每段采音只调用一次。首个有效单元写入之前不创建目录或文件。平台必须在结束、
 *       失败和重置的所有路径上结束写入器。
 *
 * @param platform
 * EN: Device platform of the capture
 * CN: 采音所属的设备平台
 *
 * @param scene
 * EN: Business scene; must be allowed for the platform
 * CN: 业务场景，必须是该平台允许的场景
 *
 * @param format
 * EN: File format chosen from the verified protocol of this scene
 * CN: 依据该场景已验证的协议选定的文件格式
 *
 * @param captureIdentifier
 * EN: Unique identifier of this capture
 * CN: 本段采音的唯一标识
 *
 * @param captureToken
 * EN: The token read when the capture began; nil skips the capture
 * CN: 采音开始时读取的代次，为 nil 时跳过本段
 *
 * @return
 * EN: A writer, or nil when the capture must be skipped
 * CN: 写入器；本段需要跳过时返回 nil
 */
- (nullable TSAudioDiagnosticWriter *)beginWriterForPlatform:(TSAudioDiagnosticPlatform)platform
                                                       scene:(TSAudioDiagnosticScene)scene
                                                      format:(TSAudioDiagnosticFormat)format
                                           captureIdentifier:(NSUUID *)captureIdentifier
                                                captureToken:(nullable NSUUID *)captureToken;

@end

NS_ASSUME_NONNULL_END
