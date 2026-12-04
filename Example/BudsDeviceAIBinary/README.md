# BudsDeviceAIBinary

这个 iOS App 演示单独集成 `TopStepComKit-Git/BudsDeviceAIImp`。App 从当前 `TSBudsComKit` 取得 `aiBridge`，由控制器实现客户侧的 `TSAIBridgeDelegate`。

## 安装候选二进制

在本目录执行以下命令。需要 Xcode、XcodeGen、CocoaPods 和 Python 3。

```sh
python3 install_candidate.py
open BudsDeviceAIBinary.xcworkspace
```

脚本从备份仓库的正式 podspec 读出 Buds 子包及其依赖，打包相应的框架，用临时的本机 HTTP 地址和 SHA-256 安装。也可以把环境变量 `TOPSTEP_BINARY_PACKAGE` 指向一份独立解包的候选目录。安装完成后，工作区从 `Pods/` 编译和链接，可断开与候选目录的联系。第三方 CocoaPods 依赖根据本机缓存或配置的公开源安装。

安装脚本同时会检查下载的 TopStep 包是否包含实际的 Buds XCFramework，并检查其中的实现源码数量为零。可在本目录直接构建模拟器版本。

```sh
xcodebuild -workspace BudsDeviceAIBinary.xcworkspace -scheme BudsDeviceAIBinary -destination 'generic/platform=iOS Simulator' build
```

## 验证

1. 启动 App。未连接时，首页显示对实际 `TSBudsComKit.aiBridge` 的读取结果 `Disconnected · aiBridge = nil`。
2. 在真机输入测试耳机的蓝牙 MAC 和绑定用的用户 ID，点击「连接耳机」。连接完成后 App 认领代理，并按设备能力执行服务就绪握手。
3. 在支持设备对话的耳机上发起对话。示例接收启动请求、用同一个桥和会话 ID 接受并结束，随后显示结束回调。可点击「断开」释放本次连接。
