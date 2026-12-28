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

**Fit + StarBurst** 只需选择 `ComKit`、`FitAIImp` 和 `AIImpStarBurst`。以下示例使用 `1.0.0-37` 的 Git 标签。已有安装钩子时请合并对应逻辑。已接入 FitCloudKit 的项目请同时核对 [Fit 接入指南](FITCLOUDKIT_POD_INTEGRATION.md)。

```ruby
source 'https://github.com/CocoaPods/Specs.git'
platform :ios, '15.0'
use_frameworks! :linkage => :static

# 预编译框架依赖以下动态库。将 WCDB 和 SQLCipher 与系统 SQLite 分开链接。
dynamic_frameworks = %w[AFNetworking SocketRocket SSZipArchive zipzap WCDB.swift WCDBOptimizedSQLCipher Protobuf ReactiveObjC]
pre_install do |installer|
  installer.pod_targets.each do |pod_target|
    next unless dynamic_frameworks.include?(pod_target.name)

    def pod_target.static_framework?
      false
    end

    def pod_target.build_type
      Pod::BuildType.dynamic_framework
    end
  end
end

target 'YourAppTarget' do
  sdk_subspecs = %w[ComKit FitAIImp AIImpStarBurst]
  # 可把 AIImpStarBurst 换为 AIImpMagicHelper 或 AIImp，三个入口只能选一个。
  # sdk_subspecs << 'FitOfflineMaps'
  # sdk_subspecs << 'FitGPSAccelerate'
  # sdk_subspecs << 'ToolsDialVideo'  # 视频表盘和配套 FFmpeg

  fitcloud_source = {
    :git => 'https://github.com/htangsmart/FitCloudPro-SDK-iOS.git',
    :commit => 'f2ee8909374aac15abb8ca56624aa8b66a556c36'
  }
  if (sdk_subspecs & %w[FitCoreImp FitOfflineMaps]).any?
    pod 'FitCloudKit/OfflineMaps', fitcloud_source
  else
    pod 'FitCloudKit/Core', fitcloud_source
  end
  pod 'FitCloudDFUKit', fitcloud_source
  pod 'FitCloudNWFKit', fitcloud_source

  pod 'TopStepComKit-Git',
      :git => 'https://github.com/htangsmart/TopStepComKit.git',
      :tag => '1.0.0-37',
      :subspecs => sdk_subspecs
end

post_install do |installer|
  # 沿用示例在 Xcode 27 下对 AFNetworking 4.0.1 旧头文件引用的处理。
  Dir.glob(File.join(installer.sandbox.root.to_s, 'AFNetworking', 'AFNetworking', '*.m')).each do |file|
    original = File.read(file)
    patched = original.gsub(/^#import <netinet6\/in6\.h>\n/, '')
    next if patched == original

    mode = File.stat(file).mode & 07777
    begin
      File.chmod(mode | 0200, file)
      File.write(file, patched)
    ensure
      File.chmod(mode, file)
    end
  end
  installer.pods_project.targets.each do |pod_target|
    pod_target.build_configurations.each do |configuration|
      current = configuration.build_settings['IPHONEOS_DEPLOYMENT_TARGET']
      if current.nil? || Gem::Version.new(current) < Gem::Version.new('15.0')
        configuration.build_settings['IPHONEOS_DEPLOYMENT_TARGET'] = '15.0'
      end
      if pod_target.name == 'WCDB.swift'
        configuration.build_settings['BUILD_LIBRARY_FOR_DISTRIBUTION'] = 'YES'
      end
    end
  end
end
```

替换 `YourAppTarget` 后，按下表设置 `sdk_subspecs`。

| 功能 | `:subspecs` |
| --- | --- |
| Fit + StarBurst | `['ComKit', 'FitAIImp', 'AIImpStarBurst']` |
| Fit + StarBurst + 视频表盘 | `['ComKit', 'FitAIImp', 'AIImpStarBurst', 'ToolsDialVideo']` |
| Fit + MagicHelper | `['ComKit', 'FitAIImp', 'AIImpMagicHelper']` |
| Fit + 双厂商完整包 | `['ComKit', 'FitAIImp', 'AIImp']` |
| 仅 Fit，含离线地图、GPS 星历加速和视频表盘 | `['ComKit', 'FitCoreImp']` |

使用 **Fit AI** 时，默认保留设备通信、固件 OTA、普通表盘和 AI 设备桥接。离线地图、GPS 星历加速和视频表盘可独立选装，取消上面对应行的注释即可。默认的 Fit + StarBurst 不引入视频表盘和 FFmpeg。

在宿主 Podfile 中只声明一个 FitCloudKit 子项。需要地图或安装根 Pod 时选 `FitCloudKit/OfflineMaps`，它已依赖 Core。其他情况选 `FitCloudKit/Core`。单独选装视频表盘无需切换 FitCloudKit 子项。

**已按厂商接入的项目**可沿用现有导入语句和表盘接口。使用 `FitAIImp` 且需要视频表盘时，在原有列表追加 `ToolsDialVideo`。只用普通表盘的项目无需修改 Podfile。请配套更新 podspec 和重新打包的二进制，再执行 `pod install`。旧版工具库仍依赖 FFmpeg，不能与新版 podspec 混用。若自定义脚本写死了文件路径，请对照[目录结构](#架构说明)更新。

**从厂商拆分前的版本升级**时，原来只写 `['ComKit', 'FitAIImp']` 的项目，保留双厂商功能时请补上 `AIImp`。其余选装项可按需追加。若需保留原有全部功能，选择 `['ComKit', 'FitAIImp', 'AIImp', 'FitOfflineMaps', 'FitGPSAccelerate', 'ToolsDialVideo']`。

`FitCoreImp` 和 `FitAIImp` 都提供 `TopStepFitKit.framework`，只能选一个。`NpkCoreImp` 和 `NpkAIImp` 同理。
省略 `:subspecs` 时，根 Pod 默认安装 `FitAIImp`、`ToolsAll`、离线地图、GPS 星历加速、`AIImp`、`NpkAIImp` 和 `FwImp` 等模块。`FitCoreImp`、`NpkCoreImp`、`NpkAIImp` 和 `ToolsAll` 均直接依赖 `ToolsDialVideo`，无需额外声明视频表盘。
旧的 `NpkImp` 仍可用，但只是 `NpkCoreImp` 的兼容别名（已弃用），需要 NPK AI 能力请显式改用 `NpkAIImp`。

### AIKit 按厂商接入

下表三个入口都提供 `TopStepAIKit`，每个 App 只能选一种。根 Pod 和 `NpkAIImp` 仍会引入完整包 `AIImp`，请勿与单厂商入口混用。

| Podfile 入口 | 随包能力 | preferredVendor |
| --- | --- | --- |
| `TopStepComKit-Git/AIImp` | 双厂商和原有诊断、崩溃、离线助手、日志扩展 | 沿用原配置 |
| `TopStepComKit-Git/AIImpStarBurst` | 仅 StarBurst | `TSAIBudsVendorTypeStarBurst` |
| `TopStepComKit-Git/AIImpMagicHelper` | 仅 MagicHelper | `TSAIBudsVendorTypeMltCloud` |

单厂商和双厂商都通过 `AIAdapters/Codec` 引入 `AIBuds/AI`，后者依赖 `WCDB.swift` 2.1.16。静态宿主按示例将 `WCDB.swift` 和 `WCDBOptimizedSQLCipher` 单独构建为动态框架，避免与工具库使用的系统 SQLite 混用。`ToolsCore` 保留普通表盘使用的 PAR。视频表盘使用的 TS 系列 FFmpeg 随 `ToolsDialVideo` 引入，直播模块使用的 FFmpeg 另行选装。

两家沿用 `TSAIProviderTypeAIBuds` 和现有对话、录音、同传及对话翻译接口，具体能力取决于设备和授权。

```ruby
# Fit + MagicHelper 并选装日志浏览时，替换上方 sdk_subspecs 的初始值。
sdk_subspecs = ['ComKit', 'FitAIImp', 'AIImpMagicHelper', 'AIBuds/XLFacility']
```

通过 `TopStepComKit-Git/AIBuds/<模块名>` 选装 `Dashboard`、`CrashReporter`、`VoiceAssistant`、`XLFacility` 或 `LiveStream`。Dashboard 自动引入 AI 基础库和 XLFacility，直播引入配套 FFmpeg 60。这些插件均可独立使用，无需安装任一厂商适配器。

AIKit 根据所选入口引入对应的 StarBurst 或 MagicHelper 适配器。旧版 `AIBudsModules/<模块名>` 路径仍可用。请指定所需子项，直接声明 `AIBuds` 会安装全部工具，直接声明 `AIBudsModules` 还会带上两家适配器。

### 共用厂商运行库

只需原厂 MagicHelper 的第三方 SDK 可依赖 `TopStepComKit-Git/ToolsMagicHelper`。它与 AIKit 共用同一个动态库和微软语音，要求真机 arm64，并动态嵌入 SocketRocket。MagicHelper 内置 ONNX、Dscrow、QPlay 和 VAD 模型。请勿额外添加这些二进制或向主包复制 MGBundle。使用 Swift 的宿主可直接 `import MagicHelper`。

第三方 SDK 可以在自己的 podspec 中单独依赖 Starburst。

```ruby
s.dependency 'TopStepComKit-Git/Tools/Starburst'
```

第三方 SDK 应链接该动态库，并从自己的发布包中移除原先静态合入或单独附带的 Starburst。
与 `AIImp` 同时安装时，两者共用一份 `StarburstSdk.framework`。该二进制仅支持 arm64 真机。
宿主需要以动态框架方式构建并嵌入 `AFNetworking` 和 `SocketRocket`。静态 Pod 项目可参照上面的 `pre_install` 配置。
如果第三方 SDK 通过 CocoaPods 从源码构建，使用上述配置时，请在其 podspec 中设置 `s.static_framework = true`，以满足 CocoaPods 对静态传递依赖的校验。

### Fit 共享依赖和可选插件

当前分支的 `FitCoreImp` 和 `FitAIImp` 均要求 FitCloudKit `1.3.3-beta.25`。请按上述提交引入 FitCloudKit、DFU 和 NWF。构建时校验版本、FitCloudKit 提交和弹幕入页通知符号。选装离线地图时，`FitCloudKit/OfflineMaps` 必须与主库版本一致。

在 `Example` 目录执行 `pod install` 时，[Demo](Example/Podfile) 默认使用本仓的预编译包，选择 Fit + StarBurst 并额外启用视频表盘。若只验证最小组合，请从 `sdk_subspecs` 中移除 `ToolsDialVideo`，再执行 `pod install`。

本机有同级源码仓时，可用 `TOPSTEP_USE_SOURCE=1 pod install` 联调源码，视频表盘对应 `TopStepToolKit/DialVideo`。执行 `TOPSTEP_USE_SOURCE=0 pod install` 可切回本仓二进制。Demo 按设备上报的厂商选择 AI 服务，请用上报 StarBurst 的设备验证此配置。

| 组件 | 配套依赖 |
| --- | --- |
| FitCloudKit | 核心通信及资源 |
| FitCloudDFUKit | RTKLEFoundation、RTKOTASDK、RTKLocalPlaybackSDK、iOSDFULibrary |
| FitCloudNWFKit | zipzap |
| FitOfflineMaps | FitCloudKit/OfflineMaps |
| FitGPSAccelerate | FitCloudGPSAccelerate、FitCloudOTAGenKit、LogMate、ReactiveObjC、MJExtension，复用 FitCloudKit 和 FitCloudDFUKit |
| ToolsDialVideo | ToolsCore、FFmpeg |

源码 ToolKit/PAR 和预编译 ToolsCore 都提供 `TSParTool.framework`。
FitKit 通过 Vendor 提供 WF 框架与资源，复用工具模块中的 PAR 实现。
宿主应移除独立的 `pod 'FitCloudWFKit'`；不再需要 WF 兼容 podspec。
单独使用 ToolKit 或 NPK 不会因此安装 WF。
完整接入与版本管理见 [接入指南](FITCLOUDKIT_POD_INTEGRATION.md)。

`iOSDFULibrary` 和 `zipzap` 由官方 Pod 管理。如果旧项目的 `iOSDFULibrary` 版本约束
与官方 Pod 冲突，需移除多余约束，并执行 `pod update iOSDFULibrary`
更新锁文件及 CocoaPods 生成的工程、资源脚本。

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

在 `AppDelegate.m` 中完成初始化：

```objc
#import <TopStepComKit/TopStepComKit.h>

TSKitConfigOptions *configs = [TSKitConfigOptions configOptionWithSDKType:TSSDKTypeFIT
                                                                  license:@"your_license_key"];
configs.isDebugMode = YES; // 发布时改为 NO

__weak typeof(self) weakSelf = self;
[[TopStepComKit sharedInstance] initSDKWithConfigOptions:configs
                                             completion:^(BOOL isSuccess, NSError *error) {
    if (isSuccess) {
        [[[TopStepComKit sharedInstance] log] quickConfigureWithSaveEnabled:YES completion:nil];
        [weakSelf autoConnect];
    }
}];
```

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

[Podspec](TopStepComKit-Git.podspec) 按以下目录选择框架和资源。应用通过 `TopStepComKit` 调用功能，底层框架交给 CocoaPods 解析。

```text
TopStepComKit-Git/Classes/
├── ComKit/                           SDK 主入口
├── Interface/
│   └── TopStepInterfaceKit.xcframework
├── Tools/
│   ├── TopStepToolKit.xcframework
│   ├── PAR/                          表盘格式
│   ├── DialVideo/                    TopStepDialVideo.xcframework
│   ├── FFmpeg/                       视频表盘使用的 TS 系列
│   ├── AIBuds/                       Frameworks 与 Dependencies
│   ├── Starburst/                    StarburstSdk.framework
│   └── MagicHelper/                  一份运行库、微软语音及 ONNX 模块声明
├── AIImp/
│   ├── Full/TopStepAIKit.xcframework          AIImp
│   ├── StarBurst/TopStepAIKit.xcframework     AIImpStarBurst
│   ├── MagicHelper/TopStepAIKit.xcframework   AIImpMagicHelper
│   └── Adapters/
│       ├── AIBudsStarBurst.xcframework
│       └── AIBudsMagicHelper.xcframework
├── FitImp/                           Base、Core、AI、OfflineMaps、GPSAccelerate
├── NpkImp/                           Base、Core、AI
└── FwImp/
```

Podspec 显式声明 `AIImp`、`AIImpStarBurst` 和 `AIImpMagicHelper`。三个入口分别选择一份主库，按需复用 `AIImp/Adapters` 下的适配器。完整包选用两个适配器，单厂商包只选用对应的一个。

StarBurst 运行库位于 `Tools/Starburst/StarburstSdk.framework`。MagicHelper 运行库仅保留一份，位于 `Tools/MagicHelper/MagicHelper.framework`。选择 StarBurst 单厂商时，CocoaPods 不会自动引入 MagicHelper 或微软语音。

---

## 模块说明

| 模块 | 组件 | 说明 |
|------|------|------|
| Interface | TopStepInterfaceKit.xcframework | 公共接口与模型，依赖 ToolsCore |
| ToolsCore | TopStepToolKit.xcframework、TSParTool | 基础工具和普通表盘 |
| FFmpeg | 7 个 TS 系列动态框架 | 可通过 `TopStepComKit-Git/FFmpeg` 独立引入 |
| ToolsDialVideo | TopStepDialVideo.xcframework | Fit 和 NPK 共用的视频表盘静态插件，依赖 ToolsCore 和 FFmpeg |
| ToolsAll | ToolsCore、ToolsDialVideo | 完整工具集，保留视频表盘 |
| Tools/Starburst | StarburstSdk.framework | 可独立集成的动态库，由 AIImp 和第三方 SDK 共用 |
| ToolsMagicHelper | MagicHelper.framework、微软语音 | 由第三方与 AIKit 共用 |
| AIBuds/* | 基础库和可选插件 | 按需安装指定子项 |
| AIAdapters/* | AIKit 厂商适配器和编码依赖 | 由所选 AIKit 入口引入 |
| AIBudsModules/* | 兼容别名 | 转到对应的 AIBuds 或 AIAdapters 子项 |
| ComKit | TopStepComKit.xcframework | 设备通信核心，依赖 Interface 与 ToolsCore |
| FitCoreImp | Core 版 TopStepFitKit.xcframework | 纯 Fit 实现，包含离线地图、GPS 星历加速和视频表盘 |
| FitAIImp | AI 版 TopStepFitKit.xcframework | Fit 基础功能和 AI 设备桥接，需搭配一个 AIKit 入口 |
| FitOfflineMaps | TopStepFitOfflineMaps.xcframework | 离线地图，通过 `offlineMap` 调用 |
| FitGPSAccelerate | TopStepFitGPSAccelerate.xcframework | GPS 星历加速，通过 `epo` 调用 |
| AIImp | TopStepAIKit.xcframework、AIBuds SDK | 原完整包，支持双厂商 |
| AIImpStarBurst / AIImpMagicHelper | 各自的 TopStepAIKit.xcframework | 两种单厂商入口，按需引入共享资源 |
| NpkCoreImp | Core 版 TopStepNewPlatformKit.xcframework<br>NpkImp/Base 共用二进制 | 纯 NPK 实现 |
| NpkAIImp | AI 版 TopStepNewPlatformKit.xcframework<br>NpkImp/Base 共用二进制 | NPK + AI DeviceBridge，依赖 AIImp |
| NpkImp | （别名） | 已弃用，等价于 NpkCoreImp |
| FwImp | TopStepPersimwearKit.xcframework | 依赖动态框架 ReactiveObjC，当前只发布 Core 实现，仅支持 arm64 真机 |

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

### 1.0.0-37 (2026-12-28)

- 本版基于 `develop_fitcloudkit_pod` 分支，适用于通过 CocoaPods 共用 FitCloudKit 的项目。从 `1.0.0-35` 升级时，请按[接入指南](FITCLOUDKIT_POD_INTEGRATION.md)同步更新 FitCloudKit 至 `1.3.3-beta.25`，并将 DFU 和 NWF 固定到同一提交。
- 语音对话及使用该通道的设备麦克风识别支持设置人声检测阈值（VAD）。可通过 `TSAIContext.vadThreshold` 设置默认值，也可在单次会话中覆盖。Example 提供调节和恢复默认值的示例。
- Fit 设备发起录音时，可为本次录音指定转写输入语言。未指定有效语言时沿用 App 配置。

### 1.0.0-35 (2026-12-25)

- 本版适用于通过 CocoaPods 共用 FitCloudKit 的项目，配套版本为 `1.3.3-beta.22`。请同步更新 [FitCloud 依赖](FITCLOUDKIT_POD_INTEGRATION.md)。
- `FitAIImp` 需搭配 `AIImpStarBurst`、`AIImpMagicHelper` 或双厂商入口 `AIImp`。普通表盘和固件 OTA 默认保留。
- 离线地图、GPS 星历加速和视频表盘分别通过 `FitOfflineMaps`、`FitGPSAccelerate` 和 `ToolsDialVideo` 选装。视频表盘会自动引入 FFmpeg。
- Example 更新蓝牙连接恢复和 AI 音频设置，增加 Fit 音频检测示例。

### 1.0.0-31 (2026-12-15)

- 本版基于 `develop_fitcloudkit_pod` 分支，适用于通过 CocoaPods 共用 FitCloudKit 的项目。接入前请核对 [FitCloudKit 依赖和安装配置](FITCLOUDKIT_POD_INTEGRATION.md)。
- Fit 实时弹幕支持查询完整列表、按索引删除单条弹幕和监听设备进入弹幕页。颜色由 `TSUgreenConfigModel.danMuColorIndex` 统一设置。
- FitCoreImp 和 FitAIImp 固定使用 FitCloudKit 与 OfflineMaps `1.3.3-beta.20`，构建时校验版本、提交和入页通知符号。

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
