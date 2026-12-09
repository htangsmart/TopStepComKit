//
//  TSDataSyncVC.m
//  TopStepComKit_Example
//
//  Created by 磐石 on 2025/2/28.
//  Copyright © 2025 rd@hetangsmart.com. All rights reserved.
//

#import "TSDataSyncVC.h"


static const NSTimeInterval kTSDataSyncHistoryDuration = 7.0 * 24.0 * 60.0 * 60.0;

@interface TSDataSyncVC ()

@end

@implementation TSDataSyncVC

- (void)viewDidLoad {
    [super viewDidLoad];
    // Do any additional setup after loading the view.
    
    [self registerCallBack];
    
}

// 打印本次查询范围内的游戏局数和每局明细。
+ (void)logGameHistoryFromResults:(NSArray<TSHealthData *> *)results {
    TSHealthData *gameData = [TSHealthData findHealthDataWithOption:TSDataSyncOptionGame fromArray:results];
    if (!gameData) { return; }
    if (gameData.fetchError) {
        TSLog(@"[Demo][GameHistory] %@", gameData.fetchError.localizedDescription);
        return;
    }
    TSLog(@"[Demo][GameHistory] count=%lu", (unsigned long)gameData.healthValues.count);
    for (TSGameRecordModel *record in gameData.healthValues) {
        TSLog(@"[Demo][GameHistory] startTime=%.0f gameType=%ld duration=%lds score=%ld level=%ld",
              record.startTime, (long)record.gameType, (long)record.duration, (long)record.score, (long)record.level);
    }
}

- (void)registerCallBack{
}



- (NSArray *)sourceArray{
    return @[
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.title")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.resting_hr")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.today_activity")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.game_raw")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.game_day")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.health_only")],
        [TSValueModel valueWithName:TSLocalizedString(@"data_sync.heart_game")]
    ];
}

- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)indexPath{
    if (indexPath.row == 0) {
        [self beginSyncData];
    }else if (indexPath.row == 1){
        [self beginSyncRestHR];
    }else if (indexPath.row == 2){
        [self beginSyncDailyExercise];
    }else{
        NSArray *options = @[@(TSDataSyncOptionGame), @(TSDataSyncOptionGame), @(TSDataSyncOptionHealthData),
                             @(TSDataSyncOptionHeartRate | TSDataSyncOptionGame)];
        [self syncHistoryWithOptions:[options[indexPath.row - 3] integerValue]
                         granularity:indexPath.row == 4 ? TSDataGranularityDay : TSDataGranularityRaw];
    }
}

- (void)beginSyncData {
    [self syncHistoryWithOptions:TSDataSyncOptionAll granularity:TSDataGranularityDay];
}

// 展示过去七天每个单项的数量或错误，以及整轮同步结果。
- (void)syncHistoryWithOptions:(TSDataSyncOption)options granularity:(TSDataGranularity)granularity {
    NSTimeInterval end = NSDate.date.timeIntervalSince1970;
    TSDataSyncConfig *config = [[TSDataSyncConfig alloc] initWithOptions:options granularity:granularity
                                                              startTime:end - kTSDataSyncHistoryDuration endTime:end];
    [[TopStepComKit.sharedInstance dataSync] syncDataWithConfig:config onHealthData:nil
        completion:^(NSArray<TSHealthData *> *results, NSError *error) {
            [TSDataSyncVC logGameHistoryFromResults:results];
            NSMutableArray *lines = [NSMutableArray array];
            for (TSHealthData *item in results) {
                NSString *name = item.option == TSDataSyncOptionGame ? TSLocalizedString(@"data_sync.game_history") :
                    [NSString stringWithFormat:@"0x%04lx", (unsigned long)item.option];
                NSString *value = item.fetchError ? item.fetchError.description : @(item.healthValues.count).stringValue;
                [lines addObject:[NSString stringWithFormat:@"%@  %@", name, value]];
            }
            if (error) { [lines addObject:error.description]; }
            NSString *message = [lines componentsJoinedByString:@"\n"];
            TSLog(@"Data sync %@", message);
            UIAlertController *alert = [UIAlertController alertControllerWithTitle:TSLocalizedString(@"data_sync.title")
                message:message preferredStyle:UIAlertControllerStyleAlert];
            [alert addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
            [self presentViewController:alert animated:YES completion:nil];
        }];
}

- (void)beginSyncRestHR{

    //[TSToast showLoadingOnView:self.view text:@"获取静息心率..."];
    NSTimeInterval endTime = [[NSDate date] timeIntervalSince1970];
    NSTimeInterval startTime = endTime - kTSDataSyncHistoryDuration;
    [[[TopStepComKit sharedInstance] heartRate]
     syncRawRestingHeartRateDataFromStartTime:startTime
     endTime:endTime
     completion:^(NSArray<TSHRValueItem *> * _Nullable heartRateItems, NSError * _Nullable error) {
        //[TSToast dismissLoadingOnView:strongSelf.view];
        if (error) {
            TSLog(@"syncRestingHeartRateCompletion error:%@",error);
            return;
        }
        for (TSHRValueItem *heartRateItem in heartRateItems) {
            TSLog(@"value is %@", heartRateItem.debugDescription);
        }
    }];
}

- (void)beginSyncDailyExercise{

    //[TSToast showLoadingOnView:self.view text:@"获取每日活动数据..."];
    [[[TopStepComKit sharedInstance] dailyActivity]
     syncTodayDailyExerciseDataCompletion:^(TSActivityDailyModel * _Nullable activityModel,
                                            NSError * _Nullable error) {
        //[TSToast dismissLoadingOnView:strongSelf.view];
        if (error) {
            TSLog(@"syncTodayDailyExerciseDataCompletion error:%@",error);
            return;
        }

        TSLog(@"activityModel is %@", activityModel.debugDescription);
    }];
}

@end
