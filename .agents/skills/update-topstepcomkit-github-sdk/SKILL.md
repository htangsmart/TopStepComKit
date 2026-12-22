---
name: update-topstepcomkit-github-sdk
description: 盘点 TopStepComKit-github 的 Classes，追溯 framework 来源，核对或同步 Fit、Npk、AIBuds 和 Tools 的第三方交付项并逐项报告结果。用户要求打包或迁移自研 XCFramework 时使用同批归档。
---

# 更新 TopStepComKit-github SDK

在含 `TopStepComKit-Git.podspec` 的发布仓库根目录执行。源码 Pod 位于相邻的 `../TopStepComKit/`，交付目标是 `TopStepComKit-Git/Classes/`。技能入口复用仓库的 `scripts/sync_vendor_frameworks.rb` 来解析两侧 podspec、验证切片、比对文件及符号链接、暂存替换和回读。

## 确定本次来源

- 用户说“检查”或询问如何操作时，使用只读预检。要求“更新 Classes 里的依赖”时，从本次 SDK 使用的源码 Pod 同步。明确要求打包、迁移已编好的自研库或完整更新二进制 SDK 时，按[自研产物的打包与迁移](references/packaging.md)执行。提交版本、打 tag、推送和客户安装验收按单独的发布请求处理。
- 以 `../TopStepComKit` 本次实际打包输入为准。先盘点 Classes，再用两侧有效 podspec 和对应打包脚本确认来源及交付形态。按交付相对路径匹配，保留 Core、AI 同名变体和不同平台的同名库。
- 在选定范围内对照源码和交付目录中 FitCloudKit、ABMate 的真机切片版本及 Build，ABMate 的版本仅代表该组件。用户指定的版本与源码不符时，报告差异。用户明确要求升级源码工程的厂商依赖时，在 TopStepComKit 使用相应的 FitCloudKit 或 AIBuds 更新技能，再按更新后的打包输入同步交付。

以下源码路径相对于 `../TopStepComKit`，表中 ToolKit 目录指 `TopStepToolKit/TopStepToolKit/`。

| 交付位置 | 依赖来源及交付方式 |
| --- | --- |
| FitImp/Base | FitCloud、RTK 和资源包取自 `TopStepFitKit/Vendor`。FitChatCore、FitWhatsApp 和 FitTelegram 的三个框架均取自其 `WhatsApp/` 子目录。LogMate 取自 ToolKit 的 `LogMate/`。 |
| BudsImp/Base | ABMate 和 AIBudsJieliOTA 取自 `TopStepBudsKit/Vendor`，JL 系列取自 ToolKit 的 `JieLi/`。 |
| AIImp | 按 `build_aikit_xcframework.sh` 取 `TopStepAIKit/SDK/Providers/AIBuds` 与 ToolKit 的 `LAME/`。AIBudsMagicHelper 适配层随 AIKit，`stage_headers` 处理的库仅交付 Headers 和存在的 Modules。正式迁移使用整组 AIImp。 |
| Foundation | AIBuds 共享动态库取自 ToolKit 的 `AIBuds/Runtime/`。发布子模块 `FFmpeg` 和 `PAR` 分别取 ToolKit 的 `FFmpeg/` 中的 7 个 TS 库和 `PAR/TSParTool.xcframework`，`ToolsCore` 依赖这两个子模块。 |
| Foundation/MagicHelper | 独立子模块 `TopStepComKit-Git/MagicHelper` 从 ToolKit 的 `MagicHelper/` 获取动态运行库、配套微软语音库和 ONNX 头文件。核对运行库内置的 `MGBundle.bundle/silero_vad.onnx`。ToolsAll 自动引入，单选 AIImp 的宿主可自行提供兼容运行库。 |
| NpkImp/Base | h264encoder.framework 和 libTscCompressor.a 取自 `TopStepNewPlatformKit/SDK/Frameworks`。TopStepBleMetaKit 使用独立构建归档。 |

## 盘点与同步

```bash
update=.agents/skills/update-topstepcomkit-github-sdk/scripts/update_sdk.rb
ruby "$update" --inventory
ruby "$update" --check
```

- 询问来源或盘点目录时运行 `--inventory`。它遍历 Classes，按最外层 framework/XCFramework 计数，并列出预期交付项及缺失目标。旧名 FFmpeg（libav、libsw 系列）和 ABParTool 跳过同步，Fw、SJ 仅按约定范围标记。遇到新发现的未映射文件，报告相对路径并核对声明，保留现有文件。数量以每次扫描为准。
- 核对内容或更新依赖时，再运行 `--check`。退出码 `0` 为所选第三方交付项一致，`1` 为有差异，`2` 为检查失败。已授权更新且有差异时，保留预检表，核对目标的本地改动，执行 `ruby "$update" --apply`，再用相同范围执行 `--check`。有映射或校验错误时先核实来源。

- 指定模块或单个库时，每步均传入相同的 `--only`。只同步 FitImp 目录用 `--only FitImp`。核对完整 Fit 交付的本地第三方依赖时，Core 和 AI 均加 `--only Foundation/PAR --only Foundation/FFmpeg`，AI 另加 `--only AIImp --only Foundation/AIBudsCore`。用户指定 FitCloudKit 版本时在检查和应用命令中加 `--expect-fit <版本>`。
- Npk 目录用 `--only NpkImp`。完整交付 AIBuds 及 SDK 提供的 MagicHelper 时用 `--only AIImp --only BudsImp --only Foundation/AIBudsCore --only Foundation/MagicHelper`。宿主自供运行库时省略最后一项。只更新 MagicHelper 用 `--only Foundation/MagicHelper`，只更新工具媒体库用 `--only Foundation/FFmpeg --only Foundation/PAR`。
- 同步范围包含有效声明中的 framework、XCFramework、资源包及静态库。聊天模块同步 FitCloudWhatsApp、Whatsappcore 和 TdJson，宿主按需选装。
- 若变更的代码已静态编入自研库，核对包含该代码的归档是否来自同批输入。例如升级 FitCloudKit 后，完整交付需要 Core 和 AI 两个 `TopStepFitKit` 变体。仅要求更新第三方文件时注明待补的自研归档；用户已要求完整更新时继续完成该范围的打包与迁移。

## 输出更新记录

来源盘点报告实存框架数量、获取路径、旧名和待核对项。自研归档在场时注明其路径，缺少同批归档时注明二进制一致性待验证。第三方文件比对结果单独计数。

执行更新时先报告来源版本、发布副本更新前后的版本，以及本次新增、更新、原已一致、未完成的数量。最终回复中直接展开所选范围的完整 Markdown 表格，每个目标一行，列出名字、发布模块、来源绝对路径、目标绝对路径和本次结果。零差异也保留全部行；用户另有输出格式时遵从其要求。

以首次预检为基线，保留应用命令给出的“本次新增／本次更新”。最后一次检查用来证明回读通过。重试时按目标路径去重。自研归档如有本次操作，另列构建变体、归档来源、迁移及验证结果。注明实际完成的文件比对、构建或真机运行。
