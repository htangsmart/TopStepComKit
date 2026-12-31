#import <Foundation/Foundation.h>

/// 保留完整的 A08F 诊断字段，事件标识由诊断器统一提供。
static inline NSString *TSAIRecordDiagnosticLine(NSString *event, NSDictionary *fields, NSError *error) {
    @try {
        NSMutableDictionary *payload = [@{@"schema": @"a08f-record-v1", @"layer": @"ai-sdk", @"event": event} mutableCopy];
        [fields enumerateKeysAndObjectsUsingBlock:^(id key, id value, BOOL *__unused stop) {
            // 逐个校验，避免单个非法 JSON 值导致整条诊断丢失。
            if ([key isKindOfClass:NSString.class] && !payload[key] && [NSJSONSerialization isValidJSONObject:@[value]]) {
                payload[key] = value;
            }
        }];
        NSMutableArray *errors = [NSMutableArray array];
        NSHashTable *visited = [NSHashTable hashTableWithOptions:NSPointerFunctionsObjectPointerPersonality];
        while (error && ![visited containsObject:error]) {
            [visited addObject:error];
            [errors addObject:@{@"domain": error.domain, @"code": @(error.code),
                                @"description": error.localizedDescription ?: @""}];
            id next = error.userInfo[NSUnderlyingErrorKey];
            error = [next isKindOfClass:NSError.class] ? next : nil;
        }
        if (errors.count) payload[@"errors"] = errors;
        NSData *data = [NSJSONSerialization dataWithJSONObject:payload options:NSJSONWritingSortedKeys error:NULL];
        if (!data) return nil;
        return [@"[A08FRecord][AISDK] " stringByAppendingString:[[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding]];
    } @catch (__unused NSException *exception) { return nil; }
}
