//
//  TopStepInterfaceKit.h
//  TopStepInterfaceKit
//
//  Created by 磐石 on 2024/12/30.
//

#ifndef TopStepInterfaceKit_h
#define TopStepInterfaceKit_h

#pragma mark -- Watch

// 基础定义
#import <TopStepInterfaceKit/TSComEnumDefines.h>
#import <TopStepInterfaceKit/TSComConstDefines.h>

// base
#import <TopStepInterfaceKit/TSKitBaseInterface.h>
#import <TopStepInterfaceKit/TopStepComKitConstants.h>

// sdk初始化
#import <TopStepInterfaceKit/TSKitInitInterface.h>

// 健康相关
#import <TopStepInterfaceKit/TSHealthBaseInterface.h>
#import <TopStepInterfaceKit/TSAutoMonitorInterface.h>
#import <TopStepInterfaceKit/TSActiveMeasureInterface.h>
#import <TopStepInterfaceKit/TSActivityMeasureParam.h>
#import <TopStepInterfaceKit/TSAutoMonitorConfigs.h>
#import <TopStepInterfaceKit/TSHealthValueModel.h>

// 心率
#import <TopStepInterfaceKit/TSHeartRateInterface.h>
#import <TopStepInterfaceKit/TSAutoMonitorHRConfigs.h>
#import <TopStepInterfaceKit/TSHRValueItem.h>
#import <TopStepInterfaceKit/TSHRAlertModel.h>

// 血氧
#import <TopStepInterfaceKit/TSBloodOxygenInterface.h>
#import <TopStepInterfaceKit/TSBOValueItem.h>

// 血压
#import <TopStepInterfaceKit/TSBloodPressureInterface.h>
#import <TopStepInterfaceKit/TSBPValueItem.h>
#import <TopStepInterfaceKit/TSAutoMonitorBPConfigs.h>

// 压力
#import <TopStepInterfaceKit/TSStressInterface.h>
#import <TopStepInterfaceKit/TSStressValueItem.h>

// 心率变异性 HRV
#import <TopStepInterfaceKit/TSHeartRateVarInterface.h>
#import <TopStepInterfaceKit/TSAutoMonitorHRVConfigs.h>
#import <TopStepInterfaceKit/TSHRVValueItem.h>
#import <TopStepInterfaceKit/TSHRVDailyModel.h>

// 体温
#import <TopStepInterfaceKit/TSTemperatureInterface.h>
#import <TopStepInterfaceKit/TSTempValueItem.h>

// 心电
#import <TopStepInterfaceKit/TSElectrocardioInterface.h>
#import <TopStepInterfaceKit/TSECGValueItem.h>
#import <TopStepInterfaceKit/TSECGMeasurementEvent.h>
#import <TopStepInterfaceKit/TSECGMeasurementSummary.h>

// 运动
#import <TopStepInterfaceKit/TSSportInterface.h>
#import <TopStepInterfaceKit/TSSportModel.h>
#import <TopStepInterfaceKit/TSSportItemModel.h>
#import <TopStepInterfaceKit/TSSportGPSItem.h>
#import <TopStepInterfaceKit/TSSportSummaryModel.h>

// 设备运动功能
#import <TopStepInterfaceKit/TSWorkoutInterface.h>
#import <TopStepInterfaceKit/TSWorkoutResourceModel.h>
#import <TopStepInterfaceKit/TSWorkoutSlotModel.h>

// 公版游戏推送
#import <TopStepInterfaceKit/TSGamePushInterface.h>
#import <TopStepInterfaceKit/TSGamePushDefines.h>
#import <TopStepInterfaceKit/TSGameModel.h>
#import <TopStepInterfaceKit/TSGameSlotModel.h>
#import <TopStepInterfaceKit/TSGamePushRequest.h>

// 互联运动
#import <TopStepInterfaceKit/TSCompanionWorkoutInterface.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutDefines.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutCapabilitiesModel.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutEventModel.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutInfoModel.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutAppReportModel.h>
#import <TopStepInterfaceKit/TSCompanionWorkoutDeviceReportModel.h>

// 睡眠
#import <TopStepInterfaceKit/TSSleepInterface.h>
#import <TopStepInterfaceKit/TSSleepDailyModel.h>
#import <TopStepInterfaceKit/TSSleepDetailItem.h>
#import <TopStepInterfaceKit/TSSleepSummary.h>

// 活动
#import <TopStepInterfaceKit/TSDailyActivityInterface.h>
#import <TopStepInterfaceKit/TSDailyActivityGoals.h>
#import <TopStepInterfaceKit/TSDailyActivityItem.h>

// 通用接口
#import <TopStepInterfaceKit/TSComKitInterface.h>
#import <TopStepInterfaceKit/TSKitConfigOptions.h>
#import <TopStepInterfaceKit/TSFileTransferBatteryConfig.h>
#import <TopStepInterfaceKit/TSLogConfig.h>

// 蓝牙连接
#import <TopStepInterfaceKit/TSBleConnectInterface.h>
#import <TopStepInterfaceKit/TSPeripheralScanParam.h>
#import <TopStepInterfaceKit/TSPeripheral.h>
#import <TopStepInterfaceKit/TSPeripheralFeature.h>
#import <TopStepInterfaceKit/TSPeripheralCapability.h>
#import <TopStepInterfaceKit/TSPeripheralAIAbility.h>
#import <TopStepInterfaceKit/TSAIVendor.h>
#import <TopStepInterfaceKit/TSPeripheralScreen.h>
#import <TopStepInterfaceKit/TSPeripheralProject.h>
#import <TopStepInterfaceKit/TSPeripheralSystem.h>
#import <TopStepInterfaceKit/TSPeripheralConnectParam.h>
#import <TopStepInterfaceKit/TSPeripheralLimitations.h>
#import <TopStepInterfaceKit/TSBluetoothSystem.h>

// find
#import <TopStepInterfaceKit/TSPeripheralFindInterface.h>

// takePhoto
#import <TopStepInterfaceKit/TSCameraInterface.h>
#import <TopStepInterfaceKit/TSCameraVideoData.h>

// 联系人
#import <TopStepInterfaceKit/TSContactInterface.h>
#import <TopStepInterfaceKit/TopStepContactModel.h>

// 闹钟
#import <TopStepInterfaceKit/TSAlarmClockInterface.h>
#import <TopStepInterfaceKit/TSAlarmClockModel.h>

// 语言
#import <TopStepInterfaceKit/TSLanguageInterface.h>
#import <TopStepInterfaceKit/TSLanguageModel.h>

// 用户信息
#import <TopStepInterfaceKit/TSUserInfoInterface.h>
#import <TopStepInterfaceKit/TSUserInfoModel.h>

// 消息通知
#import <TopStepInterfaceKit/TSMessageInterface.h>
#import <TopStepInterfaceKit/TSMessageModel.h>

// 固件升级
#import <TopStepInterfaceKit/TSFirmwareUpgradeInterface.h>
#import <TopStepInterfaceKit/TSFirmwareUpgradeEventModel.h>

// 文件传输
#import <TopStepInterfaceKit/TSFileTransferInterface.h>
#import <TopStepInterfaceKit/TSFileTransferModel.h>
#import <TopStepInterfaceKit/TSFileModel.h>

// 设备媒体文件
#import <TopStepInterfaceKit/TSMediaFileInterface.h>
#import <TopStepInterfaceKit/TSMediaFileDefines.h>
#import <TopStepInterfaceKit/TSMediaFileModel.h>
#import <TopStepInterfaceKit/TSMediaFileImportSessionModel.h>
#import <TopStepInterfaceKit/TSMediaFileImportResultModel.h>
#import <TopStepInterfaceKit/TSMediaFileImportEventModel.h>
#import <TopStepInterfaceKit/TSMediaFileImportBatchResultModel.h>

// 天气
#import <TopStepInterfaceKit/TSWeatherInterface.h>
#import <TopStepInterfaceKit/TopStepWeather.h>
#import <TopStepInterfaceKit/TSWeatherCodeModel.h>
#import <TopStepInterfaceKit/TSWeatherDay.h>
#import <TopStepInterfaceKit/TSWeatherHour.h>
#import <TopStepInterfaceKit/TSWeatherCity.h>

// 表盘
#import <TopStepInterfaceKit/TSPeripheralDialInterface.h>
#import <TopStepInterfaceKit/TSDialModel.h>
#import <TopStepInterfaceKit/TSDialCapability.h>
#import <TopStepInterfaceKit/TSDialArtifact.h>
#import <TopStepInterfaceKit/TSComposePreviewInput.h>
#import <TopStepInterfaceKit/TSDialTime.h>
#import <TopStepInterfaceKit/TSDialDraft.h>
#import <TopStepInterfaceKit/TSDialTemplateResource.h>
#import <TopStepInterfaceKit/TSDialDraftItem.h>
#import <TopStepInterfaceKit/TSDialVideoRequirements.h>
#import <TopStepInterfaceKit/TSDialDanMuItem.h>
#import <TopStepInterfaceKit/TSDialSlotModel.h>
#import <TopStepInterfaceKit/TSDialInstallOptions.h>
#import <TopStepInterfaceKit/TSCustomDialStyleConstraint.h>

// 实时弹幕
#import <TopStepInterfaceKit/TSRealtimeDanMuDefines.h>
#import <TopStepInterfaceKit/TSDanMuItem.h>
#import <TopStepInterfaceKit/TSRealtimeDanMuInterface.h>

// 设备控制
#import <TopStepInterfaceKit/TSRemoteControlInterface.h>

// 单位设置
#import <TopStepInterfaceKit/TSUnitInterface.h>

// 开关设置
#import <TopStepInterfaceKit/TSSettingInterface.h>
#import <TopStepInterfaceKit/TSWristWakeUpModel.h>
#import <TopStepInterfaceKit/TSDoNotDisturbModel.h>
#import <TopStepInterfaceKit/TSVibrationIntensityModel.h>

// 电量
#import <TopStepInterfaceKit/TSBatteryInterface.h>
#import <TopStepInterfaceKit/TSBatteryModel.h>

// 时间
#import <TopStepInterfaceKit/TSTimeInterface.h>
#import <TopStepInterfaceKit/TSWorldClockModel.h>

// 提醒
#import <TopStepInterfaceKit/TSRemindersInterface.h>
#import <TopStepInterfaceKit/TSRemindersModel.h>

// 数据同步
#import <TopStepInterfaceKit/TSDataSyncInterface.h>
#import <TopStepInterfaceKit/TSGameRecordModel.h>

// 基础数据存储
#import <TopStepInterfaceKit/TSComDataStorageInterface.h>

// 电子卡包
#import <TopStepInterfaceKit/TSECardBagInterface.h>
#import <TopStepInterfaceKit/TSECardModel.h>

// 世界时钟
#import <TopStepInterfaceKit/TSWorldClockInterface.h>

// 眼镜
#import <TopStepInterfaceKit/TSGlassesInterface.h>
#import <TopStepInterfaceKit/TSGlassesMediaCount.h>
#import <TopStepInterfaceKit/TSGlassesStorageInfo.h>

// App状态
#import <TopStepInterfaceKit/TSAppStatusInterface.h>
#import <TopStepInterfaceKit/TSAppStatusModel.h>

// 祈祷
#import <TopStepInterfaceKit/TSPrayersInterface.h>
#import <TopStepInterfaceKit/TSPrayerConfigs.h>
#import <TopStepInterfaceKit/TSPrayerTimes.h>

// 女性健康
#import <TopStepInterfaceKit/TSFemaleHealthInterface.h>
#import <TopStepInterfaceKit/TSFemaleHealthConfig.h>

// 音乐
#import <TopStepInterfaceKit/TSMusicInterface.h>
#import <TopStepInterfaceKit/TSMusicModel.h>

// 离线地图
#import <TopStepInterfaceKit/TSOfflineMapsInterface.h>
#import <TopStepInterfaceKit/TSOfflineMapRegion.h>

// EPO(GNSS 星历)
#import <TopStepInterfaceKit/TSEpoInterface.h>
#import <TopStepInterfaceKit/TSEpoDefines.h>
#import <TopStepInterfaceKit/TSEpoSource.h>
#import <TopStepInterfaceKit/TSEpoTimeInfo.h>

// 应用商店
#import <TopStepInterfaceKit/TSAppStoreInterface.h>
#import <TopStepInterfaceKit/TSApplicationModel.h>

// AI 设备管理
#import <TopStepInterfaceKit/TSAIManagerInterface.h>
#import <TopStepInterfaceKit/TSAIDeviceModel.h>

// 设备 AI 交互的公开协议与模型
#import <TopStepInterfaceKit/TSAIBridgeInterface.h>
#import <TopStepInterfaceKit/TSDeviceAIScopedSession.h>
#import <TopStepInterfaceKit/TSDeviceAIConnection.h>
#import <TopStepInterfaceKit/TSDeviceAIIndependent.h>
#import <TopStepInterfaceKit/TSDeviceAICommand.h>
#import <TopStepInterfaceKit/TSAudioResourceArbiter.h>
#import <TopStepInterfaceKit/TSDeviceAIBridgeIntegration.h>

// 接口透传
#import <TopStepInterfaceKit/TSRequestTransferInterface.h>
#import <TopStepInterfaceKit/TSRequestModel.h>
#import <TopStepInterfaceKit/TSRespondModel.h>

// 设备日志
#import <TopStepInterfaceKit/TSPeripheralRealtimeLogDefines.h>
#import <TopStepInterfaceKit/TSPeripheralLogInterface.h>

//
#import <TopStepInterfaceKit/TSPeripheralLockInterface.h>
#import <TopStepInterfaceKit/TSGameLockModel.h>
#import <TopStepInterfaceKit/TSScreenLockModel.h>

// 华盛达定制能力 / Huashengda customer-specific features
#import <TopStepInterfaceKit/TSHuashengdaInterface.h>
#import <TopStepInterfaceKit/TSHsdDefines.h>
#import <TopStepInterfaceKit/TSHsdParentalModeModel.h>
#import <TopStepInterfaceKit/TSHsdParentalControlModel.h>
#import <TopStepInterfaceKit/TSHsdClassroomModeModel.h>
#import <TopStepInterfaceKit/TSHsdTaskModel.h>
#import <TopStepInterfaceKit/TSHsdHabitModel.h>
#import <TopStepInterfaceKit/TSHsdUsageModel.h>
#import <TopStepInterfaceKit/TSHsdGameModel.h>

// 绿联定制能力 / UGREEN customer-specific features
#import <TopStepInterfaceKit/TSUgreenInterface.h>
#import <TopStepInterfaceKit/TSUgreenDefines.h>
#import <TopStepInterfaceKit/TSUgreenConfigModel.h>

// 健康引导
#import <TopStepInterfaceKit/TSAIDailyGuidanceInterface.h>


#pragma mark -- Buds
// 设备日志
#import <TopStepInterfaceKit/TSVolumeInterface.h>

// 设备存储
#import <TopStepInterfaceKit/TSStorageInterface.h>
#import <TopStepInterfaceKit/TSMediaCountMode.h>
#import <TopStepInterfaceKit/TSStorageSpace.h>

// 均衡器
#import <TopStepInterfaceKit/TSEqualizerInterface.h>
#import <TopStepInterfaceKit/TSEqualizerModel.h>

// 主动降噪
#import <TopStepInterfaceKit/TSANCInterface.h>

// 佩戴检测
#import <TopStepInterfaceKit/TSWearDetectionInterface.h>

// 录像
#import <TopStepInterfaceKit/TSVideoRecordInterface.h>
#import <TopStepInterfaceKit/TSVideoRecordingSample.h>

// 普通设备录音
#import <TopStepInterfaceKit/TSDeviceAudioRecordInterface.h>
#import <TopStepInterfaceKit/TSDeviceAudioRecordState.h>

// 完整设备工作状态
#import <TopStepInterfaceKit/TSWorkStateInterface.h>
#import <TopStepInterfaceKit/TSWorkStateSnapshot.h>

// 直连设备音频工作模式
#import <TopStepInterfaceKit/TSWorkModeInterface.h>
#import <TopStepInterfaceKit/TSWorkModeDefines.h>

// 设备输入和拍摄配置
#import <TopStepInterfaceKit/TSBudsConfigInterface.h>
#import <TopStepInterfaceKit/TSBudsConfigDefines.h>
#import <TopStepInterfaceKit/TSBudsConfigCapabilities.h>


#endif /* TopStepInterfaceKit_h */
