#ifndef TSFitRecordDiagnostics_h
#define TSFitRecordDiagnostics_h

#import <Foundation/Foundation.h>
#import <math.h>

// 测试可替换输出边界，生产始终沿用 SDK 的 TSLog 配置和文件存储。
#ifndef TS_FIT_RECORD_LOG_LINE
#import <TopStepToolKit/TSLogPrinter.h>
#define TS_FIT_RECORD_LOG_LINE(line) TSLog(@"%@", (line))
#endif

/// 保留可编码的业务字段，固定事件信息和实际错误链优先。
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

/// 每个事件输出一条完整的 JSON，保持文件和代理中的内容一致。
static inline void TSFitRecordDiagnostic(NSString *event, NSDictionary *fields, NSError *error) {
    NSDictionary *payload = TSFitRecordDiagnosticPayload(event, fields, error);
    NSData *data = [NSJSONSerialization dataWithJSONObject:payload options:NSJSONWritingSortedKeys error:NULL];
    if (!data) { return; }
    NSString *json = [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding];
    TS_FIT_RECORD_LOG_LINE([@"[A08FRecord][FitSDK] " stringByAppendingString:json]);
}

/// 首包标记只表示观察到数据，不依赖文件写入是否成功。调用方沿用原音频锁。
static inline NSUInteger TSFitRecordObserveFirstAudio(NSUInteger *observedMask,
                                                       NSUInteger opusBytes,
                                                       NSUInteger pcmBytes) {
    NSUInteger incoming = (opusBytes > 0 ? 1 : 0) | (pcmBytes > 0 ? 2 : 0);
    NSUInteger first = incoming & ~(*observedMask);
    *observedMask |= incoming;
    return first;
}

// 诊断状态由 Core 唯一持有；不参与连接或录音控制。
FOUNDATION_EXPORT void TSFitRecordTraceConnection(BOOL connected);
FOUNDATION_EXPORT void TSFitRecordTraceBound(void);
FOUNDATION_EXPORT NSDictionary *TSFitRecordTraceBegin(NSString *requestId, NSString *source);
FOUNDATION_EXPORT NSDictionary *TSFitRecordTraceSnapshot(void);
FOUNDATION_EXPORT void TSFitRecordTraceAudio(NSString *stage, NSUInteger opus, NSUInteger pcm);

#endif
