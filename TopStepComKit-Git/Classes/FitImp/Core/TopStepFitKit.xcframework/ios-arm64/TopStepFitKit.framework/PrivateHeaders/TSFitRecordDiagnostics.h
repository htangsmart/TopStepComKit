#ifndef TSFitRecordDiagnostics_h
#define TSFitRecordDiagnostics_h

#import <Foundation/Foundation.h>
#import <math.h>

// 测试可替换输出边界，生产始终沿用 SDK 的 TSLog 配置和文件存储。
#ifndef TS_FIT_RECORD_LOG_LINE
#import <TopStepToolKit/TSLogPrinter.h>
#define TS_FIT_RECORD_LOG_LINE(line) TSLog(@"%@", (line))
#endif

/**
 * @brief Build the diagnostic payload for a recording event.
 * @chinese 构建录音事件的诊断数据。
 *
 * @param event
 * EN: Name of the recording event.
 * CN: 录音事件名称。
 *
 * @param fields
 * EN: Additional JSON-compatible fields. Reserved keys keep their original values.
 * CN: 可编码为 JSON 的附加字段，保留字段维持原值。
 *
 * @param error
 * EN: Optional error whose underlying causes are included in the payload.
 * CN: 可选错误，诊断数据包含其底层错误链。
 *
 * @return
 * EN: A dictionary containing event metadata, supported fields and the actual error chain.
 * CN: 包含事件信息、可编码字段和实际错误链的字典。
 */
static inline NSDictionary *TSFitRecordDiagnosticPayload(NSString *event,
                                                         NSDictionary *fields,
                                                         NSError *error) {
    NSMutableDictionary *payload = [@{
        @"schema": @"a08f-record-v1", @"layer": @"fit-sdk", @"event": event,
        @"pid": @(NSProcessInfo.processInfo.processIdentifier),
        @"wallMs": @((long long)(NSDate.date.timeIntervalSince1970 * 1000)),
        @"uptimeMs": @((long long)(NSProcessInfo.processInfo.systemUptime * 1000))
    } mutableCopy];
    [fields enumerateKeysAndObjectsUsingBlock:^(id key, id value, BOOL *stop) {
        if ([key isKindOfClass:NSString.class] && !payload[key] && [NSJSONSerialization isValidJSONObject:@[value]]) {
            payload[key] = value;
        }
    }];
    NSMutableArray *errors = [NSMutableArray array];
    NSHashTable *visited = [NSHashTable hashTableWithOptions:NSPointerFunctionsObjectPointerPersonality];
    while (error && ![visited containsObject:error]) {
        [visited addObject:error];
        [errors addObject:@{@"domain": error.domain ?: @"", @"code": @(error.code),
                            @"description": error.localizedDescription ?: @""}];
        id underlying = error.userInfo[NSUnderlyingErrorKey];
        error = [underlying isKindOfClass:NSError.class] ? underlying : nil;
    }
    if (errors.count) { payload[@"errors"] = errors; }
    return payload;
}

/**
 * @brief Write one JSON log entry per recording event for both file and delegate output.
 * @chinese 每个录音事件输出一条 JSON 日志，文件与代理收到相同内容。
 *
 * @param event
 * EN: Name of the recording event.
 * CN: 录音事件名称。
 *
 * @param fields
 * EN: Additional JSON-compatible fields. Reserved keys keep their original values.
 * CN: 可编码为 JSON 的附加字段，保留字段维持原值。
 *
 * @param error
 * EN: Optional error whose underlying causes are included in the payload.
 * CN: 可选错误，诊断数据包含其底层错误链。
 */
static inline void TSFitRecordDiagnostic(NSString *event, NSDictionary *fields, NSError *error) {
    NSDictionary *payload = TSFitRecordDiagnosticPayload(event, fields, error);
    NSData *data = [NSJSONSerialization dataWithJSONObject:payload options:NSJSONWritingSortedKeys error:NULL];
    if (!data) { return; }
    NSString *json = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
    TS_FIT_RECORD_LOG_LINE([@"[A08FRecord][FitSDK] " stringByAppendingString:json]);
}

/**
 * @brief Track the first nonempty audio chunks under the caller’s audio lock.
 * @chinese 在调用方持有的音频锁内记录首次收到非空音频的情况。
 *
 * @param observedMask
 * EN: In/out bit mask updated when audio arrives, regardless of file write success.
 * CN: 输入输出位掩码，收到音频即更新，与文件写入结果无关。
 *
 * @param opusBytes
 * EN: Opus byte count in this callback.
 * CN: 本次回调的 Opus 字节数。
 *
 * @param pcmBytes
 * EN: PCM byte count in this callback.
 * CN: 本次回调的 PCM 字节数。
 *
 * @return
 * EN: Mask of newly observed formats, using bit 0 for Opus and bit 1 for PCM.
 * CN: 本次首次出现的格式掩码，第 0 位表示 Opus，第 1 位表示 PCM。
 */
static inline NSUInteger TSFitRecordObserveFirstAudio(NSUInteger *observedMask,
                                                       NSUInteger opusBytes,
                                                       NSUInteger pcmBytes) {
    NSUInteger incoming = (opusBytes > 0 ? 1 : 0) | (pcmBytes > 0 ? 2 : 0);
    NSUInteger first = incoming & ~(*observedMask);
    *observedMask |= incoming;
    return first;
}

// 诊断状态由 Core 唯一持有；不参与连接或录音控制。
/**
 * @brief Update the connection state used by recording diagnostics.
 * @chinese 更新录音诊断使用的连接状态。
 *
 * @param connected
 * EN: YES when the connection is ready, NO when disconnected.
 * CN: 连接就绪时传 YES，断开时传 NO。
 */
FOUNDATION_EXPORT void TSFitRecordTraceConnection(BOOL connected);

/**
 * @brief Record the binding time for recording diagnostics.
 * @chinese 记录音频诊断使用的绑定时间。
 */
FOUNDATION_EXPORT void TSFitRecordTraceBound(void);

/**
 * @brief Reset audio counters for a new recording attempt.
 * @chinese 开始一次录音尝试并重置音频统计。
 *
 * @param requestId
 * EN: Identifier of the recording request.
 * CN: 录音请求标识。
 *
 * @param source
 * EN: Source of the recording request.
 * CN: 录音请求来源。
 *
 * @return
 * EN: Initial connection and audio counters for this attempt.
 * CN: 本次尝试的初始连接信息与音频计数快照。
 */
FOUNDATION_EXPORT NSDictionary *TSFitRecordTraceBegin(NSString *requestId, NSString *source);

/**
 * @brief Read the current recording diagnostic state.
 * @chinese 读取当前录音诊断状态。
 *
 * @return
 * EN: A snapshot of connection timing and the current recording counters, if any.
 * CN: 包含连接计时信息和当前已有录音计数的快照。
 */
FOUNDATION_EXPORT NSDictionary *TSFitRecordTraceSnapshot(void);

/**
 * @brief Accumulate callback and byte counts for one stage of the recording path.
 * @chinese 累计录音链路指定阶段的回调次数与音频字节数。
 *
 * @param stage
 * EN: Stage reporting the audio, such as vendor, publish or bridge.
 * CN: 上报音频的阶段，例如 vendor、publish 或 bridge。
 *
 * @param opus
 * EN: Opus byte count in this callback.
 * CN: 此次回调的 Opus 字节数。
 *
 * @param pcm
 * EN: PCM byte count in this callback.
 * CN: 此次回调的 PCM 字节数。
 */
FOUNDATION_EXPORT void TSFitRecordTraceAudio(NSString *stage, NSUInteger opus, NSUInteger pcm);

#endif
