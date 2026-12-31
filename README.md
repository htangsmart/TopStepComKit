# TopStepComKit

TopStepComKit 是 TopStep 智能穿戴设备的 iOS SDK，为 App 与手表设备之间提供完整的通信和数据管理能力。统一接口层覆盖蓝牙连接、健康数据、设备控制全场景，屏蔽底层多平台差异，开发者只需对接一套 API。

**[📖 完整文档](https://topstep-sdk-doc.htangsmart.com/)**

---

## 功能模块

| 模块 | 功能 |
|------|------|
| 蓝牙连接 | 设备搜索、配对、绑定、解绑，5 阶段状态机管理 |
| 健康数据 | 心率、血氧、血压、压力、体温、心电、睡眠、运动监测 |
| 数据同步 | 按时间范围批量获取历史健康数据 |
| 设备管理 | 电量状态、设备定位、屏幕锁定、固件 OTA 升级 |
| 表盘管理 | 推送内置、自定义及云端表盘 |
| 通讯功能 | 消息提醒、联系人、闹钟管理 |
| 系统设置 | 用户信息、单位、语言、时间、天气配置 |
| 扩展功能 | 音乐控制、相机快拍、女性健康、AI 聊天 |

---

## 环境要求

- iOS 15.0+（自 1.0.0-beta11 起；beta10 及之前为 iOS 12.0+）
- Xcode 13.0+
- CocoaPods 1.10.0+

---

## 安装

在 App target 的 Podfile 配置中按设备选择子模块。以 Fit 手表为例：

```ruby
platform :ios, '15.0'
use_frameworks!

target 'YourApp' do
  pod 'TopStepComKit-Git',
      :git => 'https://github.com/htangsmart/TopStepComKit.git',
      :tag => '1.0.0-40',
      :subspecs => %w[ComKit FitCoreImp]
end
```

`ComKit` 自动引入接口和工具。Fit 手表需要 AI 功能时，将 `FitCoreImp` 换为 `FitAIImp`。NPK 手表按需选择 `NpkCoreImp` 或 `NpkAIImp`。

从 `1.0.0-34` 起，Fit 手表的 WhatsApp 和 Telegram 功能可独立选装。只使用 WhatsApp 的项目保留原有 `FitWhatsApp` 声明即可。以前通过 `FitWhatsApp` 一并使用 Telegram 的项目，升级时请同时添加 `FitTelegram`。

| 使用场景 | `:subspecs` 示例 | 额外引入的框架 |
| --- | --- | --- |
| 无聊天功能 | `%w[ComKit FitCoreImp]` | 无 |
| WhatsApp | `%w[ComKit FitCoreImp FitWhatsApp]` | FitCloudSocialMessaging、Whatsappcore |
| MAX | `%w[ComKit FitCoreImp FitMAX]` | FitCloudSocialMessaging、Whatsappcore |
| Telegram | `%w[ComKit FitCoreImp FitTelegram]` | FitCloudSocialMessaging、TdJson |
| 同时使用三个平台 | `%w[ComKit FitCoreImp FitWhatsApp FitMAX FitTelegram]` | FitCloudSocialMessaging、Whatsappcore、TdJson |

以上组合也可将 `FitCoreImp` 替换为 `FitAIImp`。CocoaPods 会自动引入一份 `FitChatCore` 共享插件，并由宿主嵌入、签名 `TdJson.framework`（仅选装 Telegram 时需要）。

`FitCoreImp` 和 `FitAIImp` 都包含 `TopStepFitKit.framework`，不能同时安装；
`NpkCoreImp` 和 `NpkAIImp` 同理，都包含 `TopStepNewPlatformKit.framework`，不能同时安装。
直接使用 `pod 'TopStepComKit-Git'` 时，默认选择 `FitAIImp`、`NpkAIImp`
和 `FwImp`，其中 `AIImp` 由 `FitAIImp` / `NpkAIImp` 自动引入。
旧的 `NpkImp` 仍可用，但只是 `NpkCoreImp` 的兼容别名（已弃用），需要 NPK AI 能力请显式改用 `NpkAIImp`。

集成 Buds 耳机时，使用动态 framework，并在两个设备模块中选择一个。两者都提供蓝牙连接、降噪和 EQ。`BudsAIImp` 会自动安装 `AIImp`，并向 TopStepAIKit 注册耳机设备桥。`BudsImp` 支持真机与模拟器。

仅集成耳机时，上例的 `:subspecs` 填 `%w[ComKit BudsImp]`。使用 SDK 提供的耳机 AI 运行库时，填 `%w[ComKit BudsAIImp MagicHelper]`。

使用 `AIImp` 或 AI 设备变体时，请开启 `use_frameworks!`。MagicHelper 2.15.2 仅支持 iOS arm64 真机，已内置 ONNX、Dscrow、QPlay 和 VAD 模型。两种接入方式任选一种。

- **内置**。选择 `%w[ComKit NpkAIImp MagicHelper]`，由 SDK 提供 MagicHelper 和 Microsoft Speech 1.51.2。默认安装和 `ToolsAll` 已包含 `MagicHelper`。
- **宿主提供**。选择 `%w[ComKit NpkAIImp]`，在 Podfile 加入 `pod 'MagicHelper', :path => './LocalPods/MagicHelper'`。将原厂 SDK 目录下的 `MagicHelper.podspec` 和 `MagicHelper.framework` 一起放到该路径。原厂 Pod 会安装 Microsoft Speech 1.51.2 和 SocketRocket 0.7.1。

共享时请检查所有 Pod 的间接依赖，避免同时引入 `TopStepComKit-Git/MagicHelper` 和独立的 `MagicHelper`。其他业务 SDK 需动态链接同一份原厂库，已静态编入旧版本的 SDK 需重新链接。App 负责嵌入一份运行库，使用 CocoaPods 时无需手动重复添加。

本仓库的 Example 通过 `:path => '..'` 加载同一份二进制 SDK。Fit 模块已随 SDK 提供 FitCloud、RTK 框架和配套资源，`iOSDFULibrary`、`zipzap` 等依赖由 CocoaPods 自动安装。从旧版升级时，请移除之前为 SDK 单独添加的四个 FitCloud Pod 声明，以免重复链接。

然后执行：

```bash
pod install
```

### Info.plist 权限配置

```xml
<key>NSBluetoothAlwaysUsageDescription</key>
<string>需要蓝牙权限以连接智能穿戴设备</string>
<key>NSBluetoothPeripheralUsageDescription</key>
<string>需要蓝牙权限以连接智能穿戴设备</string>
```

---

## 快速开始

### 1. 初始化 SDK

在宿主 App 的 `AppDelegate.m` 中初始化 SDK。使用 Telegram 时，选装 `FitTelegram`，并在每次启动首次初始化 SDK 前由宿主提供 API ID 和 API Hash。宿主需嵌入并签名 `TdJson.framework`。

```objc
#import <TopStepComKit/TopStepComKit.h>

TSKitConfigOptions *configs = [TSKitConfigOptions configOptionWithSDKType:eTSSDKTypeFIT
                                                                 license:license];
// 仅在启用 Telegram 时设置。apiID 和 apiHash 均由宿主提供。
configs.telegramAPIID = apiID;     // NSInteger
configs.telegramAPIHash = apiHash; // NSString *
[[TopStepComKit sharedInstance] initSDKWithConfigOptions:configs completion:completion];
```

API ID 范围为 1～2147483647，API Hash 须为 32 个十六进制字符。缺失或格式无效时，Telegram 保持关闭，不影响 SDK 初始化。初始化成功不代表 Telegram 已登录。更换凭据后下次启动生效。仅使用 WhatsApp 时省略两行 Telegram 配置。不要将真实凭据写入示例、版本库或日志。

### 2. 扫描设备

```objc
[[[TopStepComKit sharedInstance] bleConnector]
    startSearchPeripheral:^(TSPeripheral *peripheral) {
        if (peripheral.systemInfo.mac.length > 0) {
            // 更新设备列表
        }
    }
    errorHandler:^(TSBleConnectionError errorCode) {
        // 处理扫描错误
    }];
```

### 3. 连接设备

```objc
TSConnectOptions *options = [[TSConnectOptions alloc] init];
options.userID   = @"user_id";
options.authCode = @"qr_auth_code"; // 扫描设备二维码获取

[[[TopStepComKit sharedInstance] bleConnector]
    connectWithPeripheral:peripheral
                  options:options
               completion:^(BOOL isSuccess, TSPeripheral *device, NSError *error) {
        if (isSuccess) {
            // 连接成功
        }
    }];
```

### 4. 读取健康数据

```objc
id<TSHeartRateInterface> hrInterface = [[TopStepComKit sharedInstance] heartRate];

if ([hrInterface isFuncSupported]) {
    [hrInterface getLatestHeartRateWithCompletion:^(TSHeartRateModel *model, NSError *error) {
        if (model) {
            NSLog(@"Heart rate: %ld bpm", (long)model.value);
        }
    }];
}
```

---

## 架构说明

```
┌─────────────────────────────────────┐
│           TopStepComKit             │  ← 统一入口，仅需一次 import
├─────────────────────────────────────┤
│        TopStepInterfaceKit          │  ← 协议、数据模型、枚举定义
├──────────┬──────────────────────────┤
│ FitKit   │   FwKit   |    TPBKit    │  ← 各平台具体实现
├─────────────────────────────────────┤
│              BleMetaKit             │  ← BLE 指令封装与通信协议
├─────────────────────────────────────┤
│               ToolKit               │  ← 日志、数据库、加密工具
└─────────────────────────────────────┘
```

---

## 模块说明

| 模块 | 组件 | 说明 |
|------|------|------|
| Interface / ToolsCore | TopStepInterfaceKit.xcframework<br>TopStepToolKit.xcframework | 接口定义与基础工具，ToolsCore 自动引入 FFmpeg 和 PAR |
| FFmpeg | 7 个 TS 前缀的 FFmpeg XCFramework | 可单独安装 `TopStepComKit-Git/FFmpeg` |
| PAR | TSParTool.xcframework | 可单独安装 `TopStepComKit-Git/PAR` |
| ToolsAll | ToolsCore、MagicHelper | 完整工具入口 |
| ComKit | TopStepComKit.xcframework | 设备通信核心，自动引入 Interface 和 ToolsCore |
| FitCoreImp | Core 版 TopStepFitKit.xcframework | 纯 Fit 实现 |
| FitAIImp | AI 版 TopStepFitKit.xcframework | 完整 Fit AI 实现，依赖 AIImp |
| BudsImp | Core 版 TopStepBudsKit.xcframework | 耳机设备能力，与 BudsAIImp 二选一 |
| BudsAIImp | AI 版 TopStepBudsKit.xcframework | 耳机设备能力与 TopStepAIKit 设备桥，依赖 AIImp |
| AIImp | TopStepAIKit.xcframework<br>AIBuds SDK<br>WQAITranslateSDK.xcframework | 同时提供 AIBuds 和 AIWoQi 两个 Provider，共用 TSLAME 音频库 |
| NpkCoreImp | Core 版 TopStepNewPlatformKit.xcframework<br>NpkImp/Base 共用二进制 | 纯 NPK 实现 |
| NpkAIImp | AI 版 TopStepNewPlatformKit.xcframework<br>NpkImp/Base 共用二进制 | NPK + AI DeviceBridge，依赖 AIImp |
| NpkImp | （别名） | 已弃用，等价于 NpkCoreImp |
| FwImp | TopStepPersimwearKit.xcframework | 当前只发布 Core 实现，仅支持 arm64 真机 |

> **注意**：FwImp 不支持模拟器（x86_64/arm64-simulator）。lint 和发布时需跳过模拟器校验：
> ```sh
> pod lib lint TopStepComKit-Git.podspec --skip-import-validation --allow-warnings
> pod trunk push TopStepComKit-Git.podspec --skip-import-validation --allow-warnings
> ```

---

## 文档

| 资源 | 链接 |
|------|------|
| 完整文档 | https://topstep-sdk-doc.htangsmart.com/ |
| 快速开始 | https://topstep-sdk-doc.htangsmart.com/docs/quick-start |
| API 参考 | https://topstep-sdk-doc.htangsmart.com/docs/api/ble-connect |
| 架构说明 | https://topstep-sdk-doc.htangsmart.com/docs/architecture |
| 更新日志 | https://topstep-sdk-doc.htangsmart.com/docs/changelog |

---

## 版本历史

### 1.0.0-40 (2026-12-31)

- `AIImp` 同时包含 AIBuds 和 AIWoQi 适配层。使用 `FitAIImp`、`NpkAIImp` 或 `BudsAIImp` 时会自动引入，无需单独安装 `AIWoQiImp`。
- Fit 手表新增可选模块 `FitMAX`。WhatsApp、MAX 和 Telegram 共用 `FitCloudSocialMessaging` 及其本地化资源，原有 `FitWhatsApp` 和 `FitTelegram` 声明可继续使用。
- 更新 FitCloudKit 至 `1.3.3-beta.28`，ABMate 至 `1.0.1`。Demo 新增 AI 表盘创作、预览和安装示例。

### 1.0.0-34 (2026-12-22)

#### ⚠️ 从 1.0.0-33 升级

- **Fit 手表的 WhatsApp 和 Telegram 可独立安装**。只用 WhatsApp 时保留 `FitWhatsApp`，使用 Telegram 时需显式添加 `FitTelegram`。两者共用的 `FitChatCore` 由 CocoaPods 自动引入，详见[安装](#安装)。
- 耳机项目若显式指定了 `BudsCoreImp`，请改用 `BudsImp`。
- 本版不再提供 `FitDeviceAIImp`、`NpkDeviceAIImp`、`BudsDeviceAIImp`、`AIWoQiImp` 和 `AIBudsDependencies`。使用 SDK 内置 AI 服务时，按设备选择 `FitAIImp`、`NpkAIImp` 或 `BudsAIImp`。
- **`TopStepComKit` 不再公开 `aiBridge`**。请在 `TSAIContextConfiguration` 中指定 `platformIdentifier`，改用 `activateContextWithConfiguration:completion:` 激活会话。
- **语言查询** `fetchSupportedLanguagesForScenario:completion:` 的回调结果由 `TSAISupportedLanguage` 对象数组改为语言码数组 `NSArray<NSString *>`。本版移除了语音翻译和会议纪要两个语言查询场景，以及 `fetchSupportedVoicesForScenario:language:completion:` 音色查询接口。
- 使用 **AI 对话、录音或翻译**时，请移除对 `TSAIChatEventTypeRoundFailed`、`TSAIChatIntent.finishHostAction`、`TSAIAudioRecordSessionResult.stopReason` 和 `TSAIBudsConfiguration.useStreamingTTS` 的引用。
- **日志回调不再自动遮蔽设备标识符**。`TSLogDelegate` 会原样接收格式化后的正文。`TSKitConfigOptions` 的调试描述包含完整许可证密钥，请勿记录或上传该描述。

#### ✨ 新增功能

- **AI 表盘支持本地模板**。App 通过 `registerAIWatchFaceTemplateProvider:` 注册回调，仅在设备发起制作时提供 `TSDialTemplateResource`。未注册、返回 `nil` 或文件不可用时，SDK 继续下载模板。时间位置支持上、下、左、右，默认在上方，其他位置返回 `TSDialErrorInvalidTimePosition`（31028）。
- **陪伴运动**接口 `TSCompanionWorkoutInterface` 新增两个可选方法。调用前请检查设备能力和方法是否可用。
  - `sportLinkMaxMinutes` 读取单次运动时长上限。设备未上报或上报为 0 时，返回 360 分钟。
  - `fetchDisplayConfigsForWorkoutType:completion:` 按运动类型查询实时显示项，每字节代表一个 ID，保留设备返回的顺序和重复项。

#### 🔧 改进与修复

- **NPK 运动互联**根据运动状态区分户外骑行和空闲，避免两者使用相同编号 0 时误判。
- App 发起新 AI 会话时，**NPK** 可先结束设备上空闲的 AI 表盘预览。本版同时改进了 PB、TP 文件传输超时后的取消与恢复流程。
- **示例工程**的陪伴运动页面在重新进入或设备重连后，先查询手表的运动状态再启用控制按钮，忽略旧连接的迟到回调。
- 随包提供 FitCloudKit `1.3.3-beta.22`、ABMate `1.0.1-beta.37` 和 AIBudsJieliOTA `1.0.1-beta.37`。

---

### 1.0.0-beta12 (2026-10-15)

#### ⚠️ 注意 —— 默认子模块调整

- NpkImp 拆分为 `NpkImp/Base`（BleMeta / h264 / TscCompressor 共用）、`NpkImp/Core`、`NpkImp/AI` 三部分；podspec 新增 `NpkCoreImp`、`NpkAIImp` 两个子模块（二者互斥，均提供 `TopStepNewPlatformKit.framework`）。
- 默认子模块由 `NpkImp` 改为 `NpkAIImp`；`NpkImp` 保留为 `NpkCoreImp` 的弃用别名，需要 NPK AI 能力请显式改用 `NpkAIImp`。

#### ✨ 新增功能

**接口层（TopStepInterfaceKit / TopStepComKit）**
- 新增绿联客户定制接口 `TSUgreenInterface`（`TopStepComKit.ugreen`）：桌搭模式、按键三击功能、常亮页面、歌词主题 / 颜色等设备配置，配套 `TSUgreenConfigModel`、`TSUgreenDefines`；由 FitCloud 实现，NPK / Persimwear 返回不支持
- 表盘支持安装到指定槽位：`TSPeripheralDialInterface` 增加 `isSupportInstallToSlot`、`installDial:options:progressBlock:completion:`，新增 `TSDialInstallOptions` 与错误码 `TSDialErrorInvalidTargetSlot`
- 日常活动新增实时上报：`TSDailyActivityInterface` 增加 `isSupportActivityReport` / `registerCurrentActivityDidChanged:`，新增能力位 `TSPeripheralSupportActivityReport`
- 离线地图：`TSOfflineMapsInterface` 增加 `fetchOfflineMapStorageSpace:`、`fetchDeviceOfflineMapsWithSizes:`

**AIImp（TopStepAIKit）**
- AI 问答：新增 `TSAIUsagePlan`、`TSAIChatConversationMode`；`TSAIChatConfig` 增加静音自动结束输入、最长输入时长、轮次空闲超时、意图执行超时等配置；支持文字提问（`sendChatText:taskId:`）、打断播放（`interruptChatPlaybackWithTaskId:`）、意图轮次重放，以及通过 `updateCurrentLocation:` 提供定位类意图所需位置
- 新增 `TSAIContext (DeviceBusiness)` 设备业务会话注册、`TSAIDeviceSessionRouteOwner`
- AI 录音：新增设备侧暂停 / 继续请求处置 `TSAIAudioRecordDeviceRequestDisposition`，支持按录音进度暂停 / 继续
- 同声传译 / 对话翻译：新增按拾音方式判断可用性 `eligibilityForPickup:`

**FitCoreImp / FitAIImp**
- 新增 `TSFitUgreen`、`TSUgreenConfigModel+Fit`：绿联定制能力 FitCloud 实现
- 更新 FitCloudKit 等 FitImp/Base 底层库（新增 ECG V2 测量对象、绿联配置、离线地图下载接口）

**NpkImp**
- 新增 `TSNpkUgreen`（不支持）、`TSActivityDailyModel+Npk`

**FwImp**
- 新增 `TSFwUgreen`（不支持）

**Example Demo**
- AI 问答 Aurora 界面改版（Flow / Orb / Dock / Transcript / RoutePill 等），支持本地 PCM 播放、音频路由偏好与定位查询意图
- 同声传译 / 对话翻译设置页与报告页重构；AI 录音、同声传译、对话翻译新增耳机拾音可用性判断（`TSAIEarbudsPickupAvailability`）
- 表盘支持选择槽位安装（`TSDialInstallSlotPicker` / `TSDialSlotSelectionView`）
- 新增绿联（Ugreen）Demo 模块
- 补充中 / 英 / 印地语文案

---

### 1.0.0-beta11 (2026-09-24)

#### ⚠️ 破坏性变更 —— 最低支持版本升至 iOS 15.0，请谨慎更新

- **自本版本起，SDK 与 Example 工程的最低部署版本由 iOS 12.0 / 13.0 统一提升至 iOS 15.0**（Xcode 27 / iOS 27 SDK 仅支持 15.0 及以上的部署版本）。
- 若你的 App 仍需支持 iOS 15.0 以下系统，请**暂勿升级**，继续使用 `1.0.0-beta10`；升级前请确认 App 的 `IPHONEOS_DEPLOYMENT_TARGET` 与 Podfile 的 `platform :ios` 均不低于 `15.0`。
- Example Podfile 的 `post_install` 会把所有低于 15.0 的 Pod 部署版本统一抬高到 15.0，并移除 AFNetworking 对私有头 `<netinet6/in6.h>` 的引用以适配 iOS 27 SDK。

#### ✨ 新增功能

**接口层（TopStepInterfaceKit）**
- 新增华盛达客户定制接口 `TSHuashengdaInterface`（`TopStepComKit.huashengda`）：ICE 标签、家长模式 / 家长控制、课堂模式、任务与奖励、习惯、使用统计、游戏记录与排名趋势，配套 `TSHsdDefines`、`TSHsdParentalModeModel`、`TSHsdParentalControlModel`、`TSHsdClassroomModeModel`、`TSHsdTaskModel`、`TSHsdHabitModel`、`TSHsdUsageModel`、`TSHsdGameModel`
- 闹钟新增类型能力：`TSAlarmClockInterface` 增加 `isSupportAlarmType` / `fetchSupportedAlarmTypes:`，`TSAlarmClockModel` 增加 `alarmType`
- 表盘新增槽位查询：`TSPeripheralDialInterface` 增加 `isSupportDialSlots` / `fetchDialSlots:`，新增 `TSDialSlotModel`
- `TSMediaFileInterface` 补充说明：下载成功后设备侧文件是否移除由平台决定（FitCloud 会自动删除），调用方不应再对刚下载的文件调用 `deleteMediaFile:completion:`

**AIImp（TopStepAIKit）**
- 新增 AI 问答（Question Answer）能力：`TSAIQuestionAnswerAgent`，`TSAIQuestionAnswerInterface` / `TSAIQuestionAnswerConfig` 调整，支持文字、手机、耳机、手表四种输入方式
- 新增同声传译（Interpretation）：`TSAIInterpretationInterface`、`TSAIInterpretationRequest`、`TSAIInterpretationSnapshot`、`TSAIInterpretationDefines`、`TSAIKitInterpretationAdapter`
- 新增面对面对话翻译（Conversation Translation）：`TSAIConversationTranslationInterface`、`TSAIConversationTranslationConfig`、`TSAIConversationTranslationTurn`、`TSAIConversationTranslationEvent`、`TSAIConversationTranslationSnapshot`、`TSAIKitConversationTranslationAdapter`
- AI 录音增强：支持暂停 / 继续（`pauseAudioRecording` / `resumeAudioRecording`）、设备侧请求开始 / 暂停 / 继续回调（`TSAIAudioRecordDeviceRequest`）、App 端采集 PCM 推送（手机 / 蓝牙耳机拾音）、转写文本下发至设备（`TSAIAudioRecordTranscriptDelivery`），新增设备侧退出原因枚举
- 新增 `TSAIDeviceBridge` / `TSAIDeviceBridgeEventSink` / `TSAIDeviceAISessionBridge`、`TSAIUseCaseParameters`、`TSAIContext` 扩展
- 更新 AIBuds 全套 xcframework（AIBudsAI、AIBudsAudio、AIBudsMagicHelper、AIBudsStarBurst、AIBudsVoiceAssistant、AIBudsCrashReporter 等）
- `TopStepComKit.xcframework` 修正 Info.plist 中 arm64 / simulator 切片声明顺序

**FitCoreImp / FitAIImp**
- 新增 `TSFitHuashengda`、`TSHsdModels+Fit`：华盛达定制能力 FitCloud 实现
- 类型闹钟与 FitCloud「日程」互转（`TSFitScheduleAlarmIdBase`、`fitIsScheduleAlarm:` 等）
- AI 事件源新增设备请求暂停 / 继续录音事件；新增 `isSyncInProgress` 供 App 发起 AI 会话前规避数据同步冲突（40003）
- 新增 `TSFitMediaFileCallbackGuard`

**NpkImp**
- 新增 `TSNpkHuashengda`、`TSNpkHsdAbility`、`TSHsdModels+Npk`、`TSMetaHuashengda`、`PbHsdParam`：华盛达定制能力 NPK 实现（设备能力位 27–34）
- 新增 `TSNpkEpo`（EPO 星历）、`TSNpkOfflineMaps`（离线地图）
- 新增 `TSMetaSlotSpace` 表盘槽位、闹钟 `type` 字段
- 表盘构建流水线私有头补充（`TSNpkDialBuild*`、`TSNpkRes*`、`TSNpkScreen*` 等）

**FwImp**
- 新增 `TSFwHuashengda`：`TSHuashengdaInterface` 的 Persimwear 实现（各能力均返回不支持）

**Example Demo**
- 新增「华盛达定制」功能页 `TSHuashengdaVC`（ICE、家长模式、课堂模式、任务、习惯、使用统计、游戏共 7 个子模块）
- 新增「AI 问答」页 `TSAIQuestionAnswerVC`：文字 / 手机 / 耳机 / 手表四种拾音，支持设备主动发起问答时自动跳转（`TSAIQADeviceSessionCoordinator`）
- 同声传译页重构为上下分栏布局（`TSAIInterpreterSplitView`、`TSAIInterpreterTranscriptPanelView`、`TSAIInterpreterLineCell`、`TSAIInterpreterSetupSheetVC`），移除 `TSAIInterpreterUtteranceCell`
- AI 录音页支持选择拾音方式（设备 / 手机 / 蓝牙耳机），新增 `TSAIAudioRecordAppCapture` App 侧采集，支持暂停 / 继续与设备侧请求
- 闹钟编辑器支持闹钟类型选择（`TSAlarmTypePickerVC`）
- 新增中 / 英 / 印地语文案（华盛达、同声传译、闹钟类型），Info.plist 补充麦克风、定位权限说明与 `audio` 后台模式
- 连接成功后打印 `TSPeripheral` 调试信息

#### 🔧 改进与修复

- Example：运动推送页修复分区底部说明文字与最后一行重叠、卡片左右间距与 InsetGrouped 单元格对齐、批量更新行数校验失败
- Example：AI 功能入口按 Context 能力与拾音方式判断可用性
- Example Podfile：默认改为本地路径引用 `TopStepComKit-Git` 各子模块，Persimwear（Fw）因与 AIBuds 内置 openssl 存在重复符号暂不接入

---

### 1.0.0-beta8 (2026-04-16)

#### ⚠️ 破坏性变更

- **SDK 包结构重构**：原单体 `TopStepComKit.xcframework` 和 `TopStepBleMetaKit.xcframework` 拆分为独立子框架，Podspec 各子模块依赖独立管理
- **Reminders 接口 API 重命名**（不兼容旧版）：
  - `getAllRemindersWithCompletion:` → `fetchAllRemindersWithCompletion:`
  - `updateReminder:completion:` → `setReminder:completion:`
  - `supportMaxCustomeReminders` → `maxSupportedCustomReminderCount`
- **Reminders 枚举重命名**（不兼容旧版）：`eTSReminderRepeatXxx` / `eTSReminderDayXxx` 系列全部更名为 `TSRemindersRepeatXxx`，类型 `TSReminderDays` → `TSRemindersRepeat`
- **天气模型文件重命名**：`TopStepWeather.h` → `TSWeatherModel.h`，`TSWeatherHour.h` → `TSWeatherHourModel.h`，`TSCity.h` 调整

#### ✨ 新增功能

**接口层（TopStepInterfaceKit）**
- 新增独立健康接口：`TSHeartRateInterface`、`TSBloodOxygenInterface`、`TSBloodPressureInterface`、`TSStressInterface`、`TSTemperatureInterface`、`TSSleepInterface`、`TSDailyActivityInterface`
- 新增多平台表盘模型：`TSFitDialModel`（Fit 系列）、`TSFwDialModel`（Persimwear 系列）、`TSSJDialModel`（SJWatch 系列）
- 新增天气基础模型：`TSWeatherBaseModel`、`TSWeatherDayModel`、`TSWeatherHourModel`
- 新增连接参数模型：`TSPeripheralConnectParam`

**FitCoreImp**
- 新增 `TSAutoMonitorConfigs+Fit`：自动监测配置（心率、血氧等）
- 新增 `TSFitHRDataSync`：心率历史数据同步
- 新增 `TSFitRemindersBasic` / `TSFitRemindersPersonalized`：提醒功能基础与个性化扩展
- 新增 `TSFitSyncRawResult`：数据同步原始结果模型
- 新增 `TSHRValueItem+Fit`、`TSLanguageModel+Fit`

**NpkImp**
- 新增 `TSNpkECardBag`：E 卡包支持

**TopStepToolKit**
- 新增 `TSSafeValue`：线程安全取值工具

**Example Demo**
- 新增震动功能演示页
- 新增 App 语言切换功能
- 新增多语言（国际化）支持
- 新增设备锁功能演示
- 完善提醒功能编辑器（`TSReminderEditorVC`、`TSReminderRepeatVC`）

#### 🔧 改进与修复

- 修复 Fit SDK 特定场景下的崩溃问题
- 修复运动参数单位显示错误
- 修正运动目标设置逻辑
- 重构 `TSAlarmClockInterface` / `TSAlarmClockModel`（接口完善）
- 重构 `TSSettingInterface`（接口完善）
- 重构 `TSRemindersInterface` / `TSRemindersModel`（API 命名规范化）
- 重构 `TSPeripheralDialInterface`（表盘接口大幅调整，支持多平台模型）
- 重构 `TSBleConnectInterface`（连接接口完善）
- 重构 `TSSleepDailyModel`（睡眠数据模型完善）
- 重构 `TSSportItemModel` / `TSSportSummaryModel`（运动数据模型完善）
- Example 工程：重构 VC 继承体系，统一 TabBar 显示逻辑
- Example 工程：修复 iOS 12 兼容性警告（`UIActivityIndicatorViewStyleLarge/Medium`、`UITableViewStyleInsetGrouped`、`systemImageNamed:` 均已加 `@available` 守卫）

#### 🗑️ 移除（已废弃接口/模型）

- 移除 `TSAIDeviceModel`、`TSAIManagerInterface`（AI 相关能力移至上层）
- 移除 `TSMusicInterface`、`TSMusicModel`（音乐控制能力调整）
- 移除 `TSPeripheralLockInterface`、`TSPeripheralLogInterface`
- 移除 `TSBleConnectDefines`、`TSBluetoothSystem`
- 移除 `TSCustomDial`、`TSCustomDialItem`、`TSCustomDialTime`、`TSDialDefines`（表盘模型重构替代）
- 移除 `TSFileModel`、`TSFileTransferDefines`、`TSFirmwareUpgradeInterface`
- 移除 `TSGameLockModel`、`TSScreenLockModel`、`TSAppStatusModel`、`TSAppStoreInterface`、`TSApplicationModel`
- 移除 `TSRequestModel`、`TSRespondModel`、`TSRequestTransferInterface`
- 移除 `TSPrayersInterface`
- `TopStepToolKit` 精简：移除 `NSData+Tool`、`NSFileManager+Tool`、`NSString+Tool`、`UIColor+Tool`、`UIImage+Tool`、`TSKeychain`、`TSLibArchive`、`TSTarArchive`、`TscEncoder`、`TSConnectedPeripheral`、`TSLogStorage`、`TSSqlliteManager` 等内部工具头文件

---

### 1.0.0
- 首次发布
- 支持蓝牙连接、健康数据、数据同步等核心功能
- 提供模块化集成方案，适配 Fit 系列设备

---

## 许可证

TopStepComKit-Git 使用 MIT 许可证，详情请查看 [LICENSE](LICENSE) 文件。
