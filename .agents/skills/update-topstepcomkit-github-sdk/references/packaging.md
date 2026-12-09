# 自研产物的打包与迁移

源码及打包入口在 `../TopStepComKit`，构建输出在 `../TopStepFramework`。先核对用户要更新的模块、变体及已有归档。与正在写同一产物的构建错开。对于正在运行的全量任务，查看其进度和最终退出状态，复用这次结果。

### 全量重建

用户要求全量打包且范围包含当前脚本队列时，从发布仓库根目录运行：

```bash
(cd ../TopStepComKit && bash build_all_xcframeworks.sh)
```

总脚本先构建再迁移到发布仓库。通过终端直接运行可显示并发进度面板，在工具中执行时分配 PTY；管道或重定向会切换显示方式。检查构建和迁移两份汇总，以及最终退出码。当前全量队列含 ComKit、Interface、Tools、Fit、AI、Buds、BleMeta、Npk 和 Fw。用户限定平台时按限定范围执行。

### 已有归档与局部更新

MagicHelper 由 `ReleasePackages/Foundation/MagicHelper` 迁移，VAD 模型内置于动态库。AIImp 归档保留 AIBudsMagicHelper 适配层。迁移前若发现旧 AIImp 归档含 MagicHelper、微软语音库或 ONNX 声明框架，使用当前 AIKit 打包脚本重新归档。

- 全套产物已经就绪并属于同一批时，使用 `(cd ../TopStepComKit && bash build_all_xcframeworks.sh --migrate-only)`。先按总脚本实际迁移项核对输入；部分目录迁移成功后会被移走。失败重试前逐项检查源、目标及已完成项，避免用上次残留产物补齐。
- 对于单独的 Fit、Npk 或 Tools，从 `../TopStepComKit` 使用对应的 `build_fitkit_xcframework.sh`、`build_npkkit_xcframework.sh`、`build_toolkit_xcframework.sh`。已有配套快照时直接安装。下例中的 `FitImp` 可按请求换为 `NpkImp` 或 `Foundation`：

  ```bash
  python3 package_vendor_dependencies.py install FitImp ../TopStepFramework \
    --classes ../TopStepComKit-github/TopStepComKit-Git/Classes
  ```

- `Foundation` 的 InterfaceKit、`NpkImp/Base` 的 BleMetaKit 各自独立构建。AIKit 使用 `build_aikit_xcframework.sh`，BudsKit 使用 `build_budskit_xcframework.sh`。局部迁移 AIImp/BudsImp 时依次遵循总脚本 `migrate_ai_package`、`migrate_buds_package` 的同版接口、符号、配套库及资源检查，再整目录替换。全局 `--migrate-only` 会触及这些模块之外的目录。
- 已有自研归档的，先记录待迁移切片的相对路径和可执行文件 SHA-256，迁移后对目标复算。核对 Core/AI 同名变体和该产物实际支持的平台。回到发布仓库用技能入口检查同范围第三方文件。用户要求构建或真机验收时使用 `Example/*.xcworkspace`，核对 Podfile、锁文件的实际来源和子模块与本次交付一致。

生成本地交付文件后报告结果。Git 提交按项目约定由用户确认，另行授权正式发版时衔接 `topstep-release`。
