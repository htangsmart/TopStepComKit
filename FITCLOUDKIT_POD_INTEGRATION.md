# 已集成 FitCloudKit 的项目接入 TopStepComKit 指南

适用于已经通过 CocoaPods 集成 FitCloudKit、现在需要增加 TopStepComKit 的 iOS 项目。

宿主 App 与 TopStepComKit 通过 CocoaPods 共用 FitCloud 组件，避免重复引入同名框架。基础 Fit 见第 2.1 节，**Fit + StarBurst** 见第 2.3 节。完整的静态宿主 Podfile 见 [README 安装示例](README.md#安装)。

| 项目 | 配置 |
| --- | --- |
| TopStepComKit 仓库 | [htangsmart/TopStepComKit](https://github.com/htangsmart/TopStepComKit) |
| 接入分支 | `develop_fitcloudkit_pod` |
| CocoaPods 名称 | `TopStepComKit-Git` |
| Objective-C 导入 | `#import <TopStepComKit/TopStepComKit.h>` |
| 二进制发布标签 | `1.0.0-35` |

## 1. 接入前确认

- 基础 Fit 选择 `ComKit` 和 `FitCoreImp`。Fit AI 选择 `ComKit`、`FitAIImp` 和一个 AIKit 入口。两种方案都会自动引入 `Interface` 和 `ToolsCore`。当前分支的 `FitAIImp` 默认保留普通表盘，视频表盘通过 `ToolsDialVideo` 选装。
- 已通过 Pod 集成 FitCloudKit 的项目使用上述专用分支。`main` 使用内置 FitCloud xcframework 的接入方式，不适用于本文场景。
- 当前 SDK 与 GPSAccelerate 的最低系统要求为 **iOS 15.0**。
- 使用 **arm64 真机**验证。当前分支的 podspec 排除了 `arm64` 和 `x86_64` 模拟器架构。
- 保留原项目的 `Podfile.lock`，记录原 FitCloud 组件来源、版本及 Git 提交，便于核对升级范围。

**共用 Pod 解决的是依赖重复问题。** 旧业务的连接状态、回调和绑定记录不会因此自动迁移到 TopStepComKit；运行时迁移见第 6 节。

## 2. 合并 Podfile

### 2.1 仅接入 Fit，包含离线地图与 GPS 星历加速

将下面配置合并进现有 Podfile，替换 `YourAppTarget`。保留原项目的其他依赖、Specs 源和安装钩子。

已有同名 FitCloud Pod 时合并声明，核对旧版本与当前二进制的兼容性。
`FitCoreImp` 包含离线地图、GPS 星历加速和视频表盘，随包提供 FitCloudWFKit、WF 资源包、GPSAccelerate、OTAGenKit 和 LogMate。
`TSParTool` 统一由工具模块提供。需移除宿主中独立的 `pod 'FitCloudWFKit'`，
以及上述内置组件对应的独立 Pod 声明或手动重复框架引用。

```ruby
source 'https://github.com/CocoaPods/Specs.git'

platform :ios, '15.0'
use_frameworks!

target 'YourAppTarget' do
  fitcloud_source = {
    :git => 'https://github.com/htangsmart/FitCloudPro-SDK-iOS.git',
    :commit => 'da98ef0d546958fb53f8fea718c76eeac33a34cb'
  }
  pod 'FitCloudKit/OfflineMaps', fitcloud_source  # 同时引入 Core
  pod 'FitCloudDFUKit', fitcloud_source
  pod 'FitCloudNWFKit', fitcloud_source

  pod 'TopStepComKit-Git',
      :git => 'https://github.com/htangsmart/TopStepComKit.git',
      :tag => '1.0.0-35',
      :subspecs => ['ComKit', 'FitCoreImp']
end
```

该示例使用 `use_frameworks!`。如果原项目使用 `use_frameworks! :linkage => :static`，按第 4.2 节合并动态依赖配置，不必直接替换整个项目的链接策略。

### 2.2 FitCloud 依赖与配套组件

两个 Fit 入口共用 FitCloudKit Core、DFU 和 NWF。三者须使用同一 Git 提交，选装的 OfflineMaps 与 Core 版本一致。
`1.0.0-35` 固定使用 FitCloudKit `1.3.3-beta.22`。从 `1.0.0-31` 升级时，请将 `1.3.3-beta.20` 对应的 Git 提交同步更新为第 2.1 节中的提交。静态宿主还需按第 4.2 节配置动态依赖。

源码 ToolKit/PAR 与预编译 ToolsCore 都提供 `TSParTool.framework`。
Fit 通过 Vendor 提供 WF 框架与资源，复用工具模块中的 `TSParTool`。
单独使用 NPK 或工具模块不会因此安装 WF。

| Pod | 用途与配套组件 |
| --- | --- |
| `FitCloudKit/Core` | 核心通信及资源 |
| `FitCloudKit/OfflineMaps` | 离线地图，已依赖 Core |
| `FitCloudDFUKit` | 固件升级、RTK 系列组件及 `iOSDFULibrary` |
| `FitCloudNWFKit` | 表盘相关框架及 `zipzap` |
| `ReactiveObjC`、`MJExtension` | GPS 星历加速插件的依赖 |

新版二进制仓中，`FitImp/Base` 的 FitCloudWFKit 和资源包由两种主库共用。FitCloudGPSAccelerate、FitCloudOTAGenKit、LogMate 仅随 GPS 星历加速插件链接。设备固件 OTA 由 DFU 提供，未选 GPS 插件时仍可使用。

同名 Pod 需要由依赖解析器选定同一份来源和满足各方要求的版本。不要把 SDK 的 Git 仓库写成 `source 'https://github.com/htangsmart/FitCloudPro-SDK-iOS.git'`；`source` 用于 Specs 源，SDK Git 地址放在 `:git` 中。[CocoaPods 配置说明](https://guides.cocoapods.org/syntax/podfile.html#pod)

如原项目还手动添加了同名 FitCloud/RTK 框架或资源，请移除已经由这些 Pod 提供的重复工程引用，让 CocoaPods 管理其链接和资源复制；先确认文件归属，不要删除无关依赖。

### 2.3 需要 Fit AI 时

`FitAIImp` 包含 Fit 基础功能和 AI 设备桥接。它与 `FitCoreImp` 都提供 `TopStepFitKit.framework`，必须二选一。Fit 设备使用 AI 时请选择 `FitAIImp`，同时引入一个 AIKit 入口。

以 **Fit + StarBurst** 为例，在 target 内将第 2.1 节的 `fitcloud_source` 和所有 FitCloud、TopStepComKit 的 Pod 声明一起替换为以下代码，合并文末附录的安装配置。

```ruby
fitcloud_source = {
  :git => 'https://github.com/htangsmart/FitCloudPro-SDK-iOS.git',
  :commit => 'da98ef0d546958fb53f8fea718c76eeac33a34cb'
}
sdk_subspecs = %w[ComKit FitAIImp AIImpStarBurst]
# sdk_subspecs << 'FitOfflineMaps'    # 离线地图
# sdk_subspecs << 'FitGPSAccelerate'  # GPS 星历加速
# sdk_subspecs << 'ToolsDialVideo'    # 视频表盘和配套 FFmpeg

if (sdk_subspecs & %w[FitCoreImp FitOfflineMaps]).any?
  pod 'FitCloudKit/OfflineMaps', fitcloud_source
else
  pod 'FitCloudKit/Core', fitcloud_source
end
pod 'FitCloudDFUKit', fitcloud_source
pod 'FitCloudNWFKit', fitcloud_source
pod 'TopStepComKit-Git',
    :git => 'https://github.com/htangsmart/TopStepComKit.git',
    :tag => '1.0.0-35',
    :subspecs => sdk_subspecs
```

**选装 Fit 功能时**，取消相应行的注释。三项功能可任意组合。全部省略时仍保留普通表盘、运动记录和固件 OTA。GPS 星历加速用于更新设备的 EPO 文件，与运动轨迹同步相互独立。

| 插件 | 随包实现 | 功能与设备能力检查 |
| --- | --- | --- |
| `FitOfflineMaps` | `TopStepFitOfflineMaps.xcframework` | 确认 `offlineMap` 有值，再检查 `isSupportOfflineMap` |
| `FitGPSAccelerate` | `TopStepFitGPSAccelerate.xcframework` | 确认 `epo` 有值，再检查 `isSupportEpo` |
| `ToolsDialVideo` | `TopStepDialVideo.xcframework` 和配套 FFmpeg | 检查 `dialCapability.supportsVideo`，按 `videoRequirementsForQuality:` 返回的要求准备素材 |

只选装视频表盘时沿用 `FitCloudKit/Core`。`ToolsDialVideo` 自动引入 `ToolsCore` 和 `FFmpeg`，无需单独声明。只需要 TS 系列 FFmpeg 的项目可以独立引入 `TopStepComKit-Git/FFmpeg`。源码接入时在 `TopStepFitKit/AI` 基础上追加 `TopStepToolKit/DialVideo`。本仓 [Example/Podfile](Example/Podfile) 的 `ToolsDialVideo` 开关同时适用于源码和二进制模式。

请为 FitCloudKit 只声明一个 Git 来源子项。安装 `FitOfflineMaps`、`FitCoreImp`、根 Pod 或宿主其他业务需要地图时，使用 `FitCloudKit/OfflineMaps`，它已依赖 Core。其余场景使用 `FitCloudKit/Core`。切换时同步替换旧声明，避免 CocoaPods 沿用错误的下载来源。单独引入底层地图库不会提供 TopStep 的 `offlineMap` 实现。

按需选择一行作为 `sdk_subspecs` 的初始值。

| 方案 | `sdk_subspecs` | `preferredVendor` |
| --- | --- | --- |
| StarBurst | `['ComKit', 'FitAIImp', 'AIImpStarBurst']` | `TSAIBudsVendorTypeStarBurst` |
| MagicHelper | `['ComKit', 'FitAIImp', 'AIImpMagicHelper']` | `TSAIBudsVendorTypeMltCloud` |
| 双厂商完整包 | `['ComKit', 'FitAIImp', 'AIImp']` | 按设备选择 |

**从厂商拆分前的版本升级**时，若要保留双厂商 AI、离线地图、GPS 星历加速和视频表盘，请使用 `['ComKit', 'FitAIImp', 'AIImp', 'FitOfflineMaps', 'FitGPSAccelerate', 'ToolsDialVideo']`。仅选择 `AIImp` 不会自动带入这三项功能。纯 Fit 的 `FitCoreImp` 和省略 `:subspecs` 的根 Pod 仍包含以上三项 Fit 功能。

三个入口都提供 `TopStepAIKit`，每个 App 只能选一个。根 Pod 和 `NpkAIImp` 都会引入 `AIImp`。单厂商项目请显式指定 `:subspecs`，并排除 `NpkAIImp`。业务授权及麦克风等权限按所选 AI 能力配置。

## 3. 安装与版本管理

使用 `FitAIImp` 且需要视频表盘时，在原列表追加 `ToolsDialVideo`。只用普通表盘无需增加模块。更新 SDK 标签和 FitCloud 提交后，在宿主 App 的 Podfile 所在目录执行以下命令。

```bash
pod install
```

安装完成后，用宿主 App 的 **`.xcworkspace`** 打开项目。

检查 `Podfile.lock`：

- `TopStepComKit-Git` 的 `EXTERNAL SOURCES` 指向选定的发布标签或本地二进制仓路径。
- `CHECKOUT OPTIONS` 下的 FitCloudKit、DFU 和 NWF 应指向第 2.1 节的同一 Git 提交。
- `DEPENDENCIES` 中显式声明 `FitCloudKit/Core` 或 `FitCloudKit/OfflineMaps` 之一，`PODS` 中始终包含 `FitCloudKit/Core`。
- 使用新版 Fit 插件时，选装离线地图应同时出现 `FitOfflineMaps` 和 `FitCloudKit/OfflineMaps`，选装星历加速应出现 `FitGPSAccelerate`、`ReactiveObjC` 和 `MJExtension`。默认的 Fit + StarBurst 示例不引入这些依赖。
- 基础方案包含 `ComKit`、`Interface`、`ToolsCore`、`FitCoreImp`，不同时出现 `FitAIImp`。
- 当前分支默认的 Fit + StarBurst 包含 `ToolsCore`，不含 `ToolsAll`、`ToolsDialVideo` 或 `TopStepComKit-Git/FFmpeg`。选装视频表盘后应出现 `ToolsDialVideo` 和 `TopStepComKit-Git/FFmpeg`。`FitCoreImp`、`NpkCoreImp`、`NpkAIImp` 和 `ToolsAll` 均直接依赖 `ToolsDialVideo`。根 Pod 默认包含 `ToolsAll`。
- Fit + StarBurst 的 `DEPENDENCIES` 应有 `ComKit`、`FitAIImp` 和 `AIImpStarBurst`。`PODS` 还应包含 `AIAdapters/StarBurst`、`Tools/Starburst`、`AIAdapters/Codec`、`AIBuds/AI` 和 `WCDB.swift`。
- 此组合不应同时出现 `FitCoreImp`、`AIImp` 或 `AIImpMagicHelper`。未单独选装 MagicHelper 时，锁文件中也不应有 `ToolsMagicHelper`。

使用 Git 标签接入的项目升级时，先修改 Podfile 中的版本标签，再执行定向更新。

```bash
pod update TopStepComKit-Git
```

验证后将更新后的 `Podfile.lock` 纳入项目版本管理。不要为新增 TopStepComKit 删除整个锁文件或执行不带 Pod 名称的全量更新。[安装与更新的区别](https://guides.cocoapods.org/using/pod-install-vs-update.html)

## 4. 工程配置

### 4.1 蓝牙权限与链接设置

宿主 App 的 Info.plist 需要有效的蓝牙用途说明；原项目已有时保留并核对文案即可：

```xml
<key>NSBluetoothAlwaysUsageDescription</key>
<string>需要使用蓝牙连接和管理您的智能穿戴设备</string>
```

此项用于 iOS 13 及以上的蓝牙权限说明。[Apple 配置说明](https://developer.apple.com/documentation/bundleresources/information-property-list/nsbluetoothalwaysusagedescription)

同时确认 App 的 `Other Linker Flags` 保留 `$(inherited)` 和 `-ObjC`，并继承 CocoaPods 生成的构建设置。框架和资源由 CocoaPods 集成，不再手动拖入一份。

### 4.2 原项目使用静态 Pod 链接时

当前交付包的 `TopStepToolKit.framework` 动态依赖 `SSZipArchive.framework`。对于 `use_frameworks! :linkage => :static` 的项目，需要让 `SSZipArchive` 以动态框架构建并随 App 嵌入，避免启动时出现 `Library not loaded`。

以下为基础 Fit 方案的配置。放在 Podfile 顶层；如果已经有 `pre_install`，将逻辑合并到现有钩子中：

```ruby
pre_install do |installer|
  installer.pod_targets.each do |pod_target|
    next unless pod_target.name == 'SSZipArchive'

    def pod_target.static_framework?
      false
    end

    def pod_target.build_type
      Pod::BuildType.dynamic_framework
    end
  end
end
```

选用 Fit AI 时，按文末附录合并 AI 依赖的动态链接和 `WCDB.swift` 配置。随 SDK 提供的 `Example/Podfile` 中，本机 `:path`、源码开发兼容头配置不属于用户二进制接入步骤，不要整体照搬。

## 5. 初始化 TopStepComKit

在现有 `application:didFinishLaunchingWithOptions:` 流程中发起一次初始化。旧业务已经运行时，先完成第 6 节的连接交接。**收到成功回调后，再开放扫描、连接和设备功能入口。**

在 AppDelegate.m 导入头文件：

```objc
#import <TopStepComKit/TopStepComKit.h>
```

将以下代码放入现有启动方法体，替换为 SDK 提供方为项目发放的 License：

```objc
// 当前公开接口的默认配置选择 Fit 平台。
TSKitConfigOptions *options = [TSKitConfigOptions defaultOption];
options.license = @"YOUR_TOPSTEP_LICENSE";
#if DEBUG
options.logConfig = [TSLogConfig debugConfig];
#else
options.logConfig = [TSLogConfig productionConfig];
#endif

[[TopStepComKit sharedInstance]
    initSDKWithConfigOptions:options
    completion:^(BOOL isSuccess, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!isSuccess) {
                TSLogError(@"[SDK] 初始化失败：%@/%ld",
                           error.domain, (long)error.code);
                // 展示初始化失败状态，保持设备操作入口不可用。
                return;
            }
            // 标记业务层初始化就绪，再允许用户扫描或连接设备。
        });
    }];
```

初始化成功只表示 SDK 就绪，不表示设备已经连接。既有 FitCloud 授权也不应直接当作 TopStepComKit License 使用；以 SDK 提供方交付的配置为准。

## 6. 迁移原有 FitCloud 连接逻辑

已有 FitCloud 业务可以分阶段迁移。对准备交给 TopStepComKit 管理的设备，先在原业务层停止扫描、自动重连和正在执行的设备任务，并完成旧连接的退出，再由 TopStepComKit 初始化、扫描和连接。

同一设备在同一时段使用一个连接管理入口，避免原业务与 TopStepComKit 同时连接、设置底层代理或发送指令。单纯安装成功，不能证明两套运行时逻辑可以并行控制同一设备。

| 原业务需要处理的内容 | 接入后的处理方式 |
| --- | --- |
| 扫描和设备选择 | 使用 `bleConnector`，保留其返回的 `TSPeripheral` |
| 连接与状态监听 | 使用 `connectWithPeripheral:param:completion:` 和 `registerConnectionStateDidChanged:` |
| 旧绑定用户 | 沿用当前用户稳定的业务 ID，核对与旧绑定身份一致 |
| 历史设备记录 | 根据已有设备标识重新建立 TopStepComKit 连接；不要假定旧缓存会自动接管 |
| 设备功能调用 | 通过 TopStepComKit 的公开接口访问，按设备能力判断是否支持 |

迁移时不要把“解绑”当作普通断开步骤。解绑会影响设备绑定关系；如果只是交接连接入口，应采用原接入方式支持的停止和断开流程。

## 7. 扫描与连接示例

以下代码在初始化成功后执行。示例仅展示 SDK 调用，设备列表保存、按钮状态和错误提示由宿主 App 实现；涉及 UI 的回调显式切回主线程。

### 7.1 扫描

```objc
id<TSBleConnectInterface> connector = [TopStepComKit sharedInstance].bleConnector;
[connector startSearchPeripheral:30.0
             discoverPeripheral:^(TSPeripheral *peripheral) {
                 dispatch_async(dispatch_get_main_queue(), ^{
                     // 保存 peripheral，并更新设备列表供用户选择。
                 });
             }
                     completion:^(TSScanCompletionReason reason, NSError *error) {
                         dispatch_async(dispatch_get_main_queue(), ^{
                             if (error) {
                                 TSLogError(@"[BLE] 扫描失败：%@/%ld",
                                            error.domain, (long)error.code);
                             }
                             // 根据 reason 更新扫描结束状态。
                         });
                     }];
```

离开扫描页时调用 `[connector stopSearchPeripheral]`。不要将原 FitCloud 的设备对象直接传给 TopStepComKit；连接时使用本次扫描返回的 `TSPeripheral`。

### 7.2 连接用户选中的设备

在业务类中增加下面的方法。`peripheral` 来自上一步扫描，`userIdentifier` 来自宿主 App 当前登录用户，不要每次连接生成新的随机 ID。

```objc
// 连接用户选中的设备，沿用当前业务用户身份。
- (void)connectPeripheral:(TSPeripheral *)peripheral
          userIdentifier:(NSString *)userIdentifier {
    if (!peripheral || userIdentifier.length == 0) {
        TSLogError(@"[BLE] 连接参数缺失");
        return;
    }

    TSPeripheralConnectParam *parameters =
        [TSPeripheralConnectParam paramWithUserId:userIdentifier];
    id<TSBleConnectInterface> connector = [TopStepComKit sharedInstance].bleConnector;
    [connector stopSearchPeripheral];
    [connector connectWithPeripheral:peripheral
                               param:parameters
                          completion:^(BOOL isSuccess, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (!isSuccess) {
                TSLogError(@"[BLE] 连接失败：%@/%ld",
                           error.domain, (long)error.code);
                // 展示连接失败原因。
                return;
            }
            // 连接就绪，可通过 TopStepComKit 调用设备功能。
        });
    }];
}
```

扫码绑定流程使用 `paramWithUserId:authCode:`，传入设备二维码中的真实认证码；搜索连接或已绑定登录流程可不传 `authCode`。

连接 completion 只返回本次请求的最终结果。需要连接过程及后续断连通知时，注册 `registerConnectionStateDidChanged:`；`isConnected` 为 YES 才表示可以执行业务指令。全局连接监听由统一的业务连接层管理，再向页面分发。

## 8. 依赖版本核对

[Example/Podfile.lock](Example/Podfile.lock) 中的 `EXTERNAL SOURCES` 可用于确认接入方式。Example 默认使用本仓二进制，已额外选装 `ToolsDialVideo`。验证精简 Fit + StarBurst 时，先从 [Example/Podfile](Example/Podfile) 的 `sdk_subspecs` 中移除 `ToolsDialVideo`，再在 `Example` 目录执行 `TOPSTEP_USE_SOURCE=0 pod install`。源码联调时各 TopStep 模块指向 `../../TopStepComKit` 下的对应目录。

验证本地 **Fit + StarBurst** 组合时，还可以核对 CocoaPods 生成的框架复制脚本。下列路径以 `TopStepComKit-Git/Classes/` 为起点。

| 用途 | 应选中的文件 |
| --- | --- |
| 公共接口和工具库 | `Interface/TopStepInterfaceKit.xcframework`、`Tools/TopStepToolKit.xcframework` |
| 普通表盘 | `Tools/PAR/TSParTool.xcframework` |
| Fit 主库 | `FitImp/AI/TopStepFitKit.xcframework` |
| AI 主库 | `AIImp/StarBurst/TopStepAIKit.xcframework` |
| 适配器 | `AIImp/Adapters/AIBudsStarBurst.xcframework` |
| 运行库 | `Tools/Starburst/StarburstSdk.framework` |

此组合不应选中 `AIImp/Full` 或 `AIImp/MagicHelper` 下的主库，也不应选中 `AIBudsMagicHelper.xcframework`。其他入口的文件归属见 [SDK 目录结构](README.md#架构说明)。

默认组合不应选中 `Tools/DialVideo/` 和 `Tools/FFmpeg/` 下的框架。添加 `ToolsDialVideo` 后，应链接静态插件 `Tools/DialVideo/TopStepDialVideo.xcframework`，并嵌入 `Tools/FFmpeg/` 下的 7 个动态框架（`TSavcodec`、`TSavdevice`、`TSavfilter`、`TSavformat`、`TSavutil`、`TSswresample`、`TSswscale`）。

构建阶段的 `Verify FitCloudKit` 会核对 Core 版本、FitCloudKit 的 Git 提交和真机、模拟器库的入页通知符号。只有选用地图时才校验 OfflineMaps 版本。若报错，请对照期望值和实际值修正 Podfile 并重新安装。旧版不具备弹幕列表接口，不能与本次发布包混用。

| 依赖 | 当前分支配套版本 |
| --- | --- |
| `FitCloudKit/Core` 与选装的 `FitCloudKit/OfflineMaps` | `1.3.3-beta.22` |
| `FitCloudDFUKit` | `1.3.4-beta.3` |
| `FitCloudNWFKit` | `1.0.2-beta.1` |
| `iOSDFULibrary` | `4.11.1` |
| `zipzap` | `8.1.1` |
| `WCDB.swift`（Fit AI） | `2.1.16` |
| `WCDBOptimizedSQLCipher`（由 WCDB 引入） | `1.4.8` |

内置 WF 版本为 `1.2.1-beta.6`。GPS 星历加速插件配套 GPSAccelerate `1.0.1-beta.4`、OTAGenKit `1.0.0-beta.8`、LogMate `1.0.0`
（LogMate 官方 podspec 标记为 `1.0.1-beta.3`）。这些内置框架不作为独立 Pod 出现在锁文件中。
当前分支的 FitCloudKit、DFU、NWF 固定到官方提交 `da98ef0d546958fb53f8fea718c76eeac33a34cb`。

远程接入时，TopStepComKit 使用 `:tag` 固定版本，FitCloud 组件使用各自的 `:commit`。请保留锁文件，分别核对两个仓库的提交号。

例如，上述 `FitCloudDFUKit` 声明 `iOSDFULibrary ~> 4.11.0`，不能与宿主的 `~> 4.13.0` 同时满足。应先确认双方可以使用的依赖组合，再调整约束；只有确认旧约束多余时才移除，并按冲突涉及的 Pod 定向更新。

## 9. 常见问题

| 现象 | 排查与处理 |
| --- | --- |
| `duplicate symbols` 或同名 framework 冲突 | 移除宿主独立的 `pod 'FitCloudWFKit'`，WF 已随 SDK 提供，`TSParTool` 归属工具模块。检查宿主手动引用和 Fit Core/AI 是否混用 |
| 提示同一 Pod 存在不同 external sources | 合并该 Pod 的声明，统一 Git 地址、分支或提交；检查不同 target、公共依赖块中的声明 |
| 找不到 `FitCloudDFUKit` 等 Podspec | 检查对应 Pod 的来源是否已声明、Git 仓库是否可访问；SDK Git 仓库应使用 `:git`，不应配置为 Specs 源 |
| `Remote branch ... not found` | 按所选版本使用第 2.1 或 2.3 节的 FitCloud Git 提交。Demo 源码联调可在 `Example` 目录执行 `TOPSTEP_USE_SOURCE=1 pod install` |
| `could not find compatible versions` | 若已预下载 FitCloudKit，先核对该提交的 podspec 版本与 `TopStepFitKit/Base` 或 `TopStepComKit-Git` 要求的版本是否一致。其他依赖冲突见第 8 节 |
| 启动时报 `SSZipArchive.framework` 未加载 | 检查第 4.2 节动态构建配置及 CocoaPods 的框架嵌入脚本是否生效 |
| 已连接设备支持地图或星历，但 `offlineMap` 或 `epo` 为空 | 检查第 2.3 节插件和锁文件，确认主 Target 继承 `-ObjC` 以加载静态插件 |
| `selector not recognized` 或类别方法缺失 | 确认 `-ObjC`、`$(inherited)` 和 CocoaPods 构建配置生效，核对调用接口与实际安装版本 |
| 模拟器构建失败、最低 iOS 版本不匹配 | 使用 arm64 真机和 iOS 15.0 及以上配置；当前 podspec 排除了模拟器架构 |
| 初始化成功但无法连接 | 核对蓝牙权限、旧业务是否还在连接或重连、用户身份和认证参数；初始化成功不等于设备就绪 |
| 分支有新代码但本地未更新 | 查看锁文件实际提交，按需执行 `pod update TopStepComKit-Git` |

## 10. 接入完成自查

- `pod install` 成功，分支、模块和实际依赖版本符合预期。
- 使用 `.xcworkspace` 在真机编译、启动，无重复符号或动态库缺失错误。
- SDK 初始化成功；失败时不会继续发起设备指令。
- 可以扫描目标设备，并使用原业务用户身份完成连接。
- 可以读取设备信息，并验证本项目实际使用的功能，如数据同步、表盘或固件升级。
- 旧业务与 TopStepComKit 不会同时操作同一设备；断开、重连、重启 App 后的连接行为符合预期。
- 已核对旧用户绑定及业务数据，保存本次验证通过的 `Podfile.lock`。

以上检查由接入方在实际 App 与设备上完成。本文示例按对应提交的 Pod 配置和公开头文件核对，未代替宿主工程的编译与真机验证。

## 附录：Fit AI 的附加安装配置

三个 AIKit 入口都通过 `AIAdapters/Codec` 引入 `AIBuds/AI`。即使只选 StarBurst，`AIBudsAI` 也需要 `WCDB.swift` 和它依赖的 SQLCipher。工具库使用系统 SQLite，静态宿主需将 WCDB 和 SQLCipher 单独构建成动态框架，避免混用两套 SQLite 实现。

使用 `use_frameworks! :linkage => :static` 时，将第 4.2 节 `pre_install` 中的筛选条件替换为下列代码。

```ruby
next unless %w[AFNetworking SocketRocket SSZipArchive zipzap WCDB.swift WCDBOptimizedSQLCipher].include?(pod_target.name)
```

无论采用静态还是动态 Pod 链接，都请将以下配置合并到现有 `post_install`，用于生成 `WCDB.swift` 的稳定 Swift 模块接口。

```ruby
post_install do |installer|
  installer.pods_project.targets.each do |pod_target|
    next unless pod_target.name == 'WCDB.swift'

    pod_target.build_configurations.each do |configuration|
      configuration.build_settings['BUILD_LIBRARY_FOR_DISTRIBUTION'] = 'YES'
    end
  end
end
```

构建 Fit + StarBurst 后，检查 App 的 `Frameworks` 目录中是否包含 `WCDBSwift.framework` 和 `sqlcipher.framework`。检查 App 根目录中的 `AIBudsAudio.bundle`、`StarburstVadAssets.bundle` 和 `FitCloudWFKit.bundle`，避免资源缺失。默认单厂商配置不应嵌入 `MagicHelper.framework` 和微软语音框架。

如 Xcode 27 编译 AFNetworking 4.0.1 时提示私有头 `netinet6/in6.h` 不可用，请参考 [PodHooks.rb](Example/BuildCompatibility/PodHooks.rb) 中的 `patch_afnetworking`。

## 配套资料

- [接入分支](https://github.com/htangsmart/TopStepComKit/tree/develop_fitcloudkit_pod)
- [本版本 Podspec](TopStepComKit-Git.podspec)
- [Demo 依赖配置](Example/Podfile)
- [Demo 锁文件](Example/Podfile.lock)
