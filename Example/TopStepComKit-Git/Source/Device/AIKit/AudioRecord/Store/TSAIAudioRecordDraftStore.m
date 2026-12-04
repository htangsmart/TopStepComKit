//
//  TSAIAudioRecordDraftStore.m
//  TopStepComKit-Git_Example
//

#import "TSAIAudioRecordDraftStore.h"

#import "TSAIAudioRecordDraft.h"
#import "TSAIAudioRecordPCMFileWriter.h"

NSErrorDomain const TSAIAudioRecordDemoErrorDomain = @"TSAIAudioRecordDemoErrorDomain";
NSNotificationName const TSAIAudioRecordHistoryDidChangeNotification = @"TSAIAudioRecordHistoryDidChangeNotification";
NSString * const TSAIAudioRecordHistoryChangedIdentifierUserInfoKey = @"TSAIAudioRecordHistoryChangedIdentifier";

@implementation TSAIAudioRecordDraftStore

#pragma mark - Public Methods

- (NSURL *)recordingsRootDirectory {
    NSArray<NSURL *> *applicationSupportDirectories = [[NSFileManager defaultManager]
        URLsForDirectory:NSApplicationSupportDirectory
        inDomains:NSUserDomainMask];
    NSURL *applicationSupportDirectory = applicationSupportDirectories.firstObject;
    NSURL *demoDirectory = [applicationSupportDirectory URLByAppendingPathComponent:@"TopStepComKitExample"
                                                                         isDirectory:YES];
    return [demoDirectory URLByAppendingPathComponent:@"AIAudioRecordings" isDirectory:YES];
}

- (BOOL)saveDraft:(TSAIAudioRecordDraft *)draft error:(NSError **)error {
    if (draft.recordIdentifier.length == 0) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeInvalidDraft
              description:@"The AI audio recording draft is invalid."];
        return NO;
    }

    NSURL *recordingDirectory = [[self recordingsRootDirectory]
        URLByAppendingPathComponent:draft.recordIdentifier
        isDirectory:YES];
    BOOL recordingDirectoryExisted = [[NSFileManager defaultManager]
        fileExistsAtPath:recordingDirectory.path];
    NSError *directoryError = nil;
    BOOL didCreateDirectory = [[NSFileManager defaultManager]
        createDirectoryAtURL:recordingDirectory
        withIntermediateDirectories:YES
        attributes:nil
        error:&directoryError];
    if (!didCreateDirectory) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeCreateDirectoryFailed
              description:directoryError.localizedDescription ?: @"Failed to create the recording directory."];
        return NO;
    }

    NSError *audioError = nil;
    BOOL didSaveAudio = [self copyAudioForDraft:draft
                              recordingDirectory:recordingDirectory
                                           error:&audioError];
    if (!didSaveAudio) {
        [self rollbackRecordingDirectory:recordingDirectory
                      directoryExisted:recordingDirectoryExisted];
        if (error != NULL) {
            *error = audioError;
        }
        return NO;
    }

    NSError *metadataError = nil;
    BOOL didSaveMetadata = [self writeMetadataForDraft:draft
                                    recordingDirectory:recordingDirectory
                                                 error:&metadataError];
    if (!didSaveMetadata) {
        [self rollbackRecordingDirectory:recordingDirectory
                      directoryExisted:recordingDirectoryExisted];
        if (error != NULL) {
            *error = metadataError;
        }
        return NO;
    }
    return YES;
}

/** 加载并按开始时间倒序排列本地录音元数据 */
- (NSArray<NSDictionary<NSString *, id> *> *)loadRecordingMetadata {
    NSArray<NSURL *> *recordingDirectories = [[NSFileManager defaultManager]
        contentsOfDirectoryAtURL:[self recordingsRootDirectory]
        includingPropertiesForKeys:nil
        options:NSDirectoryEnumerationSkipsHiddenFiles
        error:nil];
    NSMutableArray<NSDictionary<NSString *, id> *> *metadataList = [NSMutableArray array];
    for (NSURL *recordingDirectory in recordingDirectories) {
        NSURL *metadataURL = [recordingDirectory URLByAppendingPathComponent:@"metadata.json"];
        NSData *metadataData = [NSData dataWithContentsOfURL:metadataURL];
        if (metadataData.length == 0) {
            continue;
        }
        NSDictionary<NSString *, id> *metadata = [NSJSONSerialization JSONObjectWithData:metadataData
                                                                                   options:0
                                                                                     error:nil];
        if ([metadata isKindOfClass:NSDictionary.class] &&
            [self audioFileURLForMetadata:metadata error:nil] != nil) {
            [metadataList addObject:metadata];
        }
    }
    [metadataList sortUsingComparator:^NSComparisonResult(NSDictionary<NSString *, id> *first,
                                                           NSDictionary<NSString *, id> *second) {
        return [second[@"startTimestamp"] compare:first[@"startTimestamp"]];
    }];
    return [metadataList copy];
}

/** 解析元数据中的相对路径，并确保音频仍位于 Demo 录音目录内。 */
- (NSURL *)audioFileURLForMetadata:(NSDictionary<NSString *, id> *)metadata
                             error:(NSError **)error {
    id relativePathValue = metadata[@"audioRelativePath"];
    if (![relativePathValue isKindOfClass:NSString.class] ||
        [(NSString *)relativePathValue length] == 0) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"This recording does not contain a saved audio file."];
        return nil;
    }

    NSString *relativePath = (NSString *)relativePathValue;
    if ([relativePath hasPrefix:@"/"] ||
        [relativePath.pathComponents containsObject:@".."]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"The saved audio path is invalid."];
        return nil;
    }

    NSURL *rootDirectory = [[self recordingsRootDirectory] URLByResolvingSymlinksInPath];
    NSURL *audioFileURL = [[[self recordingsRootDirectory]
        URLByAppendingPathComponent:relativePath]
        URLByStandardizingPath];
    NSURL *resolvedAudioFileURL = [audioFileURL URLByResolvingSymlinksInPath];
    NSString *rootPathPrefix = [rootDirectory.path stringByAppendingString:@"/"];
    BOOL isInsideRecordingDirectory = [resolvedAudioFileURL.path hasPrefix:rootPathPrefix];
    BOOL isDirectory = NO;
    BOOL fileExists = [[NSFileManager defaultManager]
        fileExistsAtPath:resolvedAudioFileURL.path
        isDirectory:&isDirectory];
    if (!isInsideRecordingDirectory || !fileExists || isDirectory) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"The saved audio file is unavailable."];
        return nil;
    }
    if (![resolvedAudioFileURL.pathExtension.lowercaseString isEqualToString:@"pcm"]) {
        return resolvedAudioFileURL;
    }

    // 兼容旧版本保存的裸 PCM，保留原文件和元数据，生成可播放的 WAV。
    NSURL *playbackURL = [[resolvedAudioFileURL URLByDeletingPathExtension]
        URLByAppendingPathExtension:@"wav"];
    NSURL *resolvedPlaybackURL = [playbackURL URLByResolvingSymlinksInPath];
    if (![resolvedPlaybackURL.path hasPrefix:rootPathPrefix]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"The playback audio path is invalid."];
        return nil;
    }
    BOOL playbackIsDirectory = NO;
    BOOL playbackExists = [[NSFileManager defaultManager] fileExistsAtPath:playbackURL.path
                                                             isDirectory:&playbackIsDirectory];
    if (playbackIsDirectory) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"The playback audio file is unavailable."];
        return nil;
    }
    if (!playbackExists &&
        ![self copyAudioAtURL:resolvedAudioFileURL toURL:playbackURL error:error]) {
        return nil;
    }
    return playbackURL;
}

/** 重命名：只改 metadata.json 的 title，音频文件不动 */
- (NSDictionary<NSString *, id> *)renameRecordingWithIdentifier:(NSString *)recordIdentifier
                                                          title:(NSString *)title
                                                          error:(NSError **)error {
    NSString *trimmedTitle = [title stringByTrimmingCharactersInSet:
                              [NSCharacterSet whitespaceAndNewlineCharacterSet]];
    if (trimmedTitle.length == 0) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeRenameFailed
              description:@"录音名称不能为空"];
        return nil;
    }
    return [self updateFields:@{@"title": trimmedTitle} forRecording:recordIdentifier error:error];
}

/** 已保存的音频只写一次，后到的报告仅更新原记录的结果。 */
- (BOOL)updateSavedResult:(TSAIAudioRecordDraft *)draft error:(NSError **)error {
    NSDictionary *metadata = [draft dictionaryRepresentation];
    NSArray *keys = @[@"transcripts", @"events", @"reportRevision", @"transcriptIncomplete", @"captureInterrupted",
                      @"stopReason", @"runtimeError", @"isIncomplete", @"hadNetworkDisconnection", @"isOfflineRecording"];
    NSDictionary *changes = [metadata dictionaryWithValuesForKeys:keys];
    return [self updateFields:changes forRecording:draft.recordIdentifier error:error] != nil;
}

/** 合并更新以保留同时发生的重命名；已经删除的历史记录不重建。 */
- (NSDictionary *)updateFields:(NSDictionary *)changes forRecording:(NSString *)recordIdentifier error:(NSError **)error {
    @synchronized (TSAIAudioRecordDraftStore.class) {
        return [self writeFields:changes forRecording:recordIdentifier error:error];
    }
}

/** 在存储锁内读取并原子更新同一份元数据。 */
- (NSDictionary *)writeFields:(NSDictionary *)changes forRecording:(NSString *)recordIdentifier error:(NSError **)error {
    NSURL *recordingDirectory = [self recordingDirectoryForIdentifier:recordIdentifier error:error];
    if (!recordingDirectory) {
        return nil;
    }
    NSURL *metadataURL = [recordingDirectory URLByAppendingPathComponent:@"metadata.json"];
    NSData *metadataData = [NSData dataWithContentsOfURL:metadataURL];
    NSDictionary *metadata = metadataData.length > 0
        ? [NSJSONSerialization JSONObjectWithData:metadataData options:0 error:nil]
        : nil;
    if (![metadata isKindOfClass:NSDictionary.class]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeRecordingNotFound
              description:@"录音元数据不存在或已损坏"];
        return nil;
    }
    if (changes[@"reportRevision"] &&
        [changes[@"reportRevision"] unsignedIntegerValue] < [metadata[@"reportRevision"] unsignedIntegerValue]) {
        return metadata;
    }
    NSMutableDictionary<NSString *, id> *updatedMetadata = [metadata mutableCopy];
    [updatedMetadata addEntriesFromDictionary:changes];
    NSError *serializationError = nil;
    NSData *updatedData = [NSJSONSerialization dataWithJSONObject:updatedMetadata
                                                          options:NSJSONWritingPrettyPrinted
                                                            error:&serializationError];
    NSError *writeError = nil;
    if (updatedData == nil ||
        ![updatedData writeToURL:metadataURL options:NSDataWritingAtomic error:&writeError]) {
        [self assignError:error
                     code:(changes[@"title"] ? TSAIAudioRecordDemoErrorCodeRenameFailed : TSAIAudioRecordDemoErrorCodeWriteMetadataFailed)
              description:(serializationError ?: writeError).localizedDescription ?: @"写入录音元数据失败"];
        return nil;
    }
    [self postHistoryDidChangeForIdentifier:recordIdentifier];
    return [updatedMetadata copy];
}

/** 删除整个录音目录；目录本就不存在视为成功 */
- (BOOL)deleteRecordingWithIdentifier:(NSString *)recordIdentifier error:(NSError **)error {
    NSURL *recordingDirectory = [self recordingDirectoryForIdentifier:recordIdentifier error:error];
    if (!recordingDirectory) {
        return NO;
    }
    if (![[NSFileManager defaultManager] fileExistsAtPath:recordingDirectory.path]) {
        [self postHistoryDidChangeForIdentifier:recordIdentifier];
        return YES;
    }
    NSError *removeError = nil;
    if (![[NSFileManager defaultManager] removeItemAtURL:recordingDirectory error:&removeError]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeDeleteFailed
              description:removeError.localizedDescription ?: @"删除录音失败"];
        return NO;
    }
    [self postHistoryDidChangeForIdentifier:recordIdentifier];
    return YES;
}

/** 批量删除，遇错即止并返回已删数量 */
- (NSUInteger)deleteRecordingsWithIdentifiers:(NSArray<NSString *> *)recordIdentifiers
                                        error:(NSError **)error {
    NSUInteger deletedCount = 0;
    for (NSString *recordIdentifier in recordIdentifiers) {
        if (![self deleteRecordingWithIdentifier:recordIdentifier error:error]) {
            break;
        }
        deletedCount += 1;
    }
    return deletedCount;
}

#pragma mark - Private Methods

/** 校验标识合法并返回其录音目录，防止通过标识跳出录音根目录 */
- (NSURL *)recordingDirectoryForIdentifier:(NSString *)recordIdentifier error:(NSError **)error {
    if (recordIdentifier.length == 0 ||
        [recordIdentifier containsString:@"/"] ||
        [recordIdentifier isEqualToString:@".."]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeRecordingNotFound
              description:@"录音标识无效"];
        return nil;
    }
    return [[self recordingsRootDirectory] URLByAppendingPathComponent:recordIdentifier isDirectory:YES];
}

/** 在主线程广播历史记录变化 */
- (void)postHistoryDidChangeForIdentifier:(NSString *)recordIdentifier {
    void (^post)(void) = ^{
        [[NSNotificationCenter defaultCenter]
            postNotificationName:TSAIAudioRecordHistoryDidChangeNotification
            object:nil
            userInfo:@{TSAIAudioRecordHistoryChangedIdentifierUserInfoKey: recordIdentifier}];
    };
    if ([NSThread isMainThread]) {
        post();
    } else {
        dispatch_async(dispatch_get_main_queue(), post);
    }
}

/** 保存失败时回滚本次新建的录音目录 */
- (void)rollbackRecordingDirectory:(NSURL *)recordingDirectory
                 directoryExisted:(BOOL)directoryExisted {
    if (directoryExisted) {
        return;
    }
    [[NSFileManager defaultManager] removeItemAtURL:recordingDirectory error:nil];
}

/// 复制 SDK 返回的临时音频文件到 Demo 自有目录。
- (BOOL)copyAudioForDraft:(TSAIAudioRecordDraft *)draft
       recordingDirectory:(NSURL *)recordingDirectory
                    error:(NSError **)error {
    if (draft.rawAudioFilePath.length == 0 ||
        ![[NSFileManager defaultManager] fileExistsAtPath:draft.rawAudioFilePath]) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeAudioMissing
              description:@"The temporary AI recording audio file is unavailable."];
        return NO;
    }

    NSString *extension = draft.rawAudioFilePath.pathExtension.length > 0
        ? draft.rawAudioFilePath.pathExtension
        : @"wav";
    if ([extension.lowercaseString isEqualToString:@"pcm"]) {
        extension = @"wav";
    }
    NSString *audioFileName = [@"recording" stringByAppendingPathExtension:extension];
    NSURL *destinationURL = [recordingDirectory URLByAppendingPathComponent:audioFileName];
    NSError *copyError = nil;
    BOOL didCopy = [self copyAudioAtURL:[NSURL fileURLWithPath:draft.rawAudioFilePath]
                                toURL:destinationURL
                                error:&copyError];
    if (!didCopy) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeCopyAudioFailed
              description:copyError.localizedDescription ?: @"Failed to copy the AI recording audio file."];
        return NO;
    }

    draft.storedAudioRelativePath = [draft.recordIdentifier
        stringByAppendingPathComponent:audioFileName];
    return YES;
}

/** 将 SDK 的 16kHz 单声道 Int16 裸 PCM 封装为 WAV，其他格式直接复制 */
- (BOOL)copyAudioAtURL:(NSURL *)sourceURL toURL:(NSURL *)destinationURL error:(NSError **)error {
    if (![sourceURL.pathExtension.lowercaseString isEqualToString:@"pcm"]) {
        return [[NSFileManager defaultManager] copyItemAtURL:sourceURL
                                                     toURL:destinationURL
                                                     error:error];
    }
    NSData *pcmData = [NSData dataWithContentsOfURL:sourceURL
                                          options:NSDataReadingMappedIfSafe
                                            error:error];
    if (!pcmData) {
        return NO;
    }
    if (pcmData.length == 0 || pcmData.length % sizeof(int16_t) != 0 ||
        pcmData.length > UINT32_MAX - 36) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeCopyAudioFailed
              description:@"The recording PCM data is empty or invalid."];
        return NO;
    }
    TSAIAudioRecordPCMFileWriter *writer = [[TSAIAudioRecordPCMFileWriter alloc]
        initWithRecordIdentifier:NSUUID.UUID.UUIDString];
    [writer appendPCMData:pcmData];
    NSURL *wavURL = [writer finishWriting];
    if (!wavURL) {
        [writer removeTemporaryFile];
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeCopyAudioFailed
              description:@"Failed to create the recording WAV file."];
        return NO;
    }
    BOOL didCopy = [[NSFileManager defaultManager] copyItemAtURL:wavURL
                                                         toURL:destinationURL
                                                         error:error];
    [writer removeTemporaryFile];
    return didCopy;
}

/// 将草稿元数据以原子方式写入 JSON 文件。
- (BOOL)writeMetadataForDraft:(TSAIAudioRecordDraft *)draft
           recordingDirectory:(NSURL *)recordingDirectory
                        error:(NSError **)error {
    NSError *serializationError = nil;
    NSData *metadataData = [NSJSONSerialization dataWithJSONObject:[draft dictionaryRepresentation]
                                                           options:NSJSONWritingPrettyPrinted
                                                             error:&serializationError];
    if (metadataData == nil) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeWriteMetadataFailed
              description:serializationError.localizedDescription ?: @"Failed to serialize recording metadata."];
        return NO;
    }

    NSURL *metadataURL = [recordingDirectory URLByAppendingPathComponent:@"metadata.json"];
    NSError *writeError = nil;
    BOOL didWrite = [metadataData writeToURL:metadataURL
                                     options:NSDataWritingAtomic
                                       error:&writeError];
    if (!didWrite) {
        [self assignError:error
                     code:TSAIAudioRecordDemoErrorCodeWriteMetadataFailed
              description:writeError.localizedDescription ?: @"Failed to write recording metadata."];
    }
    return didWrite;
}

/// 创建统一的 Demo 存储错误。
- (void)assignError:(NSError **)error
               code:(TSAIAudioRecordDemoErrorCode)code
        description:(NSString *)description {
    if (error == NULL) {
        return;
    }
    *error = [NSError errorWithDomain:TSAIAudioRecordDemoErrorDomain
                                 code:code
                             userInfo:@{NSLocalizedDescriptionKey: description}];
}

@end
