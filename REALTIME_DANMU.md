# 实时弹幕与绿联全局颜色

**iOS SDK 开发文档 · FitCloudKit 1.3.3-beta.19 · 2026-12-15 · 已完成代码与自动化回归**

[方法定义](#api) · [弹幕字段核对](#itemfields) · [配置字段核对](#configfields) · [流程图与时序图](#flows) · [错误处理](#errors) · [落地清单](#changes) · [50 条测试用例](tests/realtime-danmu-test-cases.md)

**保留两个入口。** `realtimeDanMu` 管理设备上的弹幕，新增查询、单条删除和设备入页监听。`ugreen` 继续读写完整配置，新增全局颜色索引。发送一条弹幕不会改动其他弹幕的颜色。

接口、Fit 实现、NPK 和 Persimwear 的不支持处理、ComKit、Demo 与预编译包已经更新。[回归记录](tests/realtime-danmu-test-cases.md#六执行记录)分别列出自动化结果与待真机确认的行为。实时弹幕通过设备指令操作，弹幕表盘仍使用 `TSDialDanMuItem` 生成图片或动图，不涉及本次改动。

**评审结论。** 保持公开签名。实施时先统一依赖版本，再落实设备切换、列表刷新和配置保存的顺序。TopStep 新建弹幕沿用 **60 px/s**，FitCloudKit beta.19 直接新建的模型为 **100 px/s**。适配器必须显式设置速度。颜色 0 是新模型的初值，不能用它替换设备当前颜色。

## 1. 版本与决策

| 对照对象 | 已核实的行为 | 对 iOS 的影响 |
|---|---|---|
| TopStep 改造前接口 | 支持添加和按范围清除，曾在 `TSDanMuItem.colorIndex` 按条设置颜色 | 保留两个入口，删除单条颜色，改由绿联配置统一读写 |
| [FitCloudKit beta.19](https://github.com/htangsmart/FitCloudPro-SDK-iOS/commit/ee3700516f6bef2550ad478494a2e4c9520e17fe) | 移除 `FitCloudDanmakuModel.colorIndex`，新增 `FitCloudUgreenConfig.danmakuColorIndex`、列表查询、按全量索引删除和进入页面通知 | 删除 Fit 适配层的旧 setter 调用。配置的读取、复制、写入都要带上新字段 |
| Android WearKit `origin/develop` | `c89e6d7f` 调整弹幕与配置，`04a31db3` 增加入页事件。当前检出的 `master` 还是旧协议 | 对齐设备行为。保留 iOS 的两个入口、清除枚举和参数校验方式 |

**依赖现状。** TopStepFitKit 打包工程和发布 Demo 均使用 beta.19。Demo 默认从本地 Podspec 加载本仓库的预编译包，源码联调时可设置 `TOPSTEP_SOURCE_ROOT`。Fit Core、AI 各架构均已移除弹幕单条颜色的旧 setter，改为写入 `FitCloudUgreenConfig.danmakuColorIndex`。请同步更新接口和实现，避免混装旧包。

**交付前检查。** 本次 Fit Core、AI、Demo 与接入示例统一使用 `1.3.3-beta.19`，对应提交 `ee3700516f6bef2550ad478494a2e4c9520e17fe`。核对实际解析的 Core 和 OfflineMaps 版本与提交。源码集成、预编译包集成均须在构建前拒绝错配，并给出期望版本与实际版本。只检查运行时方法无法解决编译时缺少属性或链接时缺少通知常量的问题。

| 已完成的最小检查 | beta.18 | beta.19 |
|---|---|---|
| 给 `FitCloudDanmakuModel.colorIndex` 赋值 | 编译通过 | 属性不存在 |
| 访问 `FitCloudUgreenConfig.danmakuColorIndex` 并引用入页通知 | 属性、通知均未声明 | 编译通过 |
| arm64 静态库中入页通知的公开符号 | 缺失 | 存在 |

### 已确认的接口调整

本功能尚未发布，本次直接移除单条颜色和弹幕专用错误枚举。

| 项目 | 修改内容 | 验收标准 |
|---|---|---|
| 单条颜色 | 删除 `TSDanMuItem.colorIndex` 及其初始化、复制、转换和编辑逻辑 | 颜色只由 `TSUgreenConfigModel.danMuColorIndex` 控制。添加和查询弹幕不读写颜色配置 |
| 参数错误 | 删除 `TSRealtimeDanMuErrorCode`，统一使用 TopStepToolKit 的 `eTSErrorInvalidParam`（3001） | SDK 对非法弹幕、非法清除范围和超出约定数值范围的删除索引返回 3001，不发包。App 另行检查索引是否属于当前列表 |

### 待验证的删除索引上限

删除索引使用 `NSInteger`，从 0 开始，按当前完整列表定位。Android 明确限制为 `0…127`，本稿暂按该范围校验。iOS 头文件未规定上限，需与固件确认，不能据此推断设备最多存储 128 条。

### 需求与验收入口

| 需求 | 接入方可观察的行为 |
|---|---|
| <a id="r01"></a>R01 · 能力 | 区分入口为空、未连接、准备中、已就绪及不支持。仅对已就绪且支持的目标设备发包 |
| <a id="r02"></a>R02 · 单条模型 | 模型仅含六个业务字段，支持双向转换，不含颜色属性。保持现有文本和位置校验 |
| <a id="r03"></a>R03 · 添加 | 保留批量追加，整批校验，空数组不发包 |
| <a id="r04"></a>R04 · 查询 | 返回设备完整有序列表，区分成功空列表与失败。过期查询不能覆盖新列表 |
| <a id="r05"></a>R05 · 单删 | 按最新完整列表原始索引删除。写入后、切换会话或状态不确定时停用旧位置 |
| <a id="r06"></a>R06 · 清除 | 沿用全部、我的、好友三种范围，和单删分开调用 |
| <a id="r07"></a>R07 · 入页 | 主线程转发设备进入弹幕页事件，支持替换与取消。旧页面退出不得清除新页面的监听 |
| <a id="r08"></a>R08 · 全局颜色 | 同一连接的保存操作串行执行，逐次读取并合并已改字段，回读核对五项并展示差异 |
| <a id="r09"></a>R09 · 错误和回调 | 使用现有错误域，本地参数校验失败统一返回 3001。保留底层失败信息，一次性请求主线程完成一次 |
| <a id="r10"></a>R10 · 联调 | 拒绝版本错配，配套 SDK 和 Demo 可编译运行。断连、重连、换设备和页面退出后不使用旧结果。弹幕表盘保持原行为 |

<a id="api"></a>
## 2. 方法定义

以下是拟合入头文件的声明节选。默认处在 `NS_ASSUME_NONNULL_BEGIN` 和 `NS_ASSUME_NONNULL_END` 之间。模型和协议沿用已导出的头文件。App 只通过 TopStepComKit 访问，底层名称只用于适配层对照。

**注释要求。** 按项目 `oc-conventions` 第十一节执行。`.h` 中的类、协议、属性、方法和 Block 均使用独立的中英文块注释。每个参数和非 `void` 返回值分别写明英文和中文含义。`.m` 中的方法和私有属性用一行中文说明用途。

### 2.1 实时弹幕 · TSRealtimeDanMuInterface.h

`isSupport` 从 `TSKitBaseInterface` 继承。新增一个查询结果 Block 和三个方法。添加、清除签名保持不变。

```objc
/**
 * @brief Receives the result of a realtime danmaku query.
 * @chinese 接收实时弹幕列表的查询结果。
 *
 * @param items
 * EN: All items in device order, an empty array if none are stored, or nil on failure.
 * CN: 成功时按设备原序返回完整列表，无记录时返回空数组，失败时为 nil。
 *
 * @param error
 * EN: The query or conversion error on failure, or nil on success.
 * CN: 查询或模型转换失败时的错误，成功时为 nil。
 */
typedef void (^TSDanMuListResultBlock)(NSArray<TSDanMuItem *> *_Nullable items,
                                      NSError *_Nullable error);

/**
 * @brief Manages realtime danmaku on the connected device.
 * @chinese 管理当前连接设备上的实时弹幕。
 *
 * @discussion
 * [EN]: Wait for the TopStep connection to be ready, then check isSupport.
 *       The UGREEN configuration controls the shared color.
 * [CN]: 等待 TopStep 业务连接就绪后检查 isSupport。所有实时弹幕共用绿联配置中的颜色。
 */
@protocol TSRealtimeDanMuInterface <TSKitBaseInterface>

/**
 * @brief Fetch all stored danmaku in device order, including duplicates.
 * @chinese 查询设备保存的全部弹幕，保留原始顺序和重复项。
 *
 * @param completion
 * EN: Called once on the main thread with the complete list or an error.
 * CN: 在主线程回调一次，返回完整列表或错误。
 */
- (void)fetchDanMuItems:(TSDanMuListResultBlock)completion;

/**
 * @brief Delete one item by its position in the complete list.
 * @chinese 按最近一次完整查询结果中的位置删除单条弹幕。
 *
 * @param index
 * EN: Zero-based position in the latest complete list before filtering or sorting.
 * CN: 最近一次查询所得完整列表中的零基索引，取筛选或排序前的原始位置。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the deletion result.
 * CN: 可选回调，在主线程返回一次删除结果。
 *
 * @note
 * [EN]: Check the position against the current full list before calling. Invalidate
 *       old positions when a write starts and fetch the list again before deleting again.
 * [CN]: 调用前按当前完整列表检查位置。写入开始即停用旧索引，重新查询后才能再次删除。
 */
- (void)deleteDanMuAtIndex:(NSInteger)index
               completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Register a handler called after the device enters its danmaku page.
 * @chinese 注册设备进入弹幕页面后的回调。
 *
 * @param block
 * EN: Called on the main thread after each entry. Pass nil to stop observing.
 * CN: 设备每次进入弹幕页后在主线程调用。传 nil 取消监听。
 *
 * @discussion
 * [EN]: There is one handler per instance. A new registration replaces it.
 *       Only the current owner should cancel it. The event does not fetch the list.
 * [CN]: 每个实例只保存一个回调，重复注册会替换原回调。仅当前持有者可取消。
 *       事件不自动查询列表，页面按需发起刷新。
 */
- (void)registerDeviceDidEnterDanMuPage:(void (^_Nullable)(void))block;

/**
 * @brief Append a batch of realtime danmaku in the supplied order.
 * @chinese 按传入顺序批量追加实时弹幕。
 *
 * @param items
 * EN: Items to append. An empty array succeeds without sending a request.
 * CN: 待追加的弹幕数组。传入空数组时直接返回成功，不向设备发包。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the batch result.
 * CN: 可选回调，在主线程返回一次整批添加结果。
 *
 * @note
 * [EN]: Invalid input rejects the batch before sending with error 3001.
 *       After a transmission failure, check the device before resending any items.
 * [CN]: 任一弹幕校验失败时拒绝整批发送，返回错误码 3001。
 *       传输中断时部分弹幕可能已写入，请先查询设备内容再决定是否补发。
 */
- (void)addDanMuItems:(NSArray<TSDanMuItem *> *)items
           completion:(nullable TSCompletionBlock)completion;

/**
 * @brief Clear items by owner scope.
 * @chinese 按归属范围清除弹幕。
 *
 * @param scope
 * EN: Select all items, the current user's items, or friends' items.
 * CN: 清除范围，可选全部弹幕、我的弹幕或好友弹幕。
 *
 * @param completion
 * EN: Optional callback invoked once on the main thread with the clearing result.
 * CN: 可选回调，在主线程返回一次清除结果。
 *
 * @note
 * [EN]: Use deleteDanMuAtIndex:completion: to remove one item by position.
 * [CN]: 按位置删除单条弹幕时，请使用 deleteDanMuAtIndex:completion:。
 */
- (void)clearDanMuWithScope:(TSDanMuClearScope)scope
                 completion:(nullable TSCompletionBlock)completion;

@end
```

### 2.2 已有入口与配置协议

下列声明按所属头文件分组，签名沿用现有接口，注释补充了本次弹幕和绿联配置的使用约定。沿用 `TSCompletionBlock` 和 `TSUgreenConfigResultBlock`，不增加单独的颜色读写方法或事件枚举。

```objc
// TopStepComKit.h

/**
 * @brief Access to realtime danmaku operations for the current device.
 * @chinese 当前设备的实时弹幕操作入口。
 *
 * @note
 * [EN]: The entry may be nil. Check isSupport before requesting an operation.
 * [CN]: 入口可能为 nil。调用前先确认入口存在且 isSupport 为 YES。
 */
@property (nonatomic, strong, readonly) id<TSRealtimeDanMuInterface> _Nullable realtimeDanMu;

/**
 * @brief Access to UGREEN features, including the shared danmaku color.
 * @chinese 绿联功能入口，可用于读写实时弹幕的全局颜色。
 *
 * @note
 * [EN]: The entry may be nil. Check isSupportConfig before reading or writing settings.
 * [CN]: 入口可能为 nil。读写配置前先确认入口存在且 isSupportConfig 为 YES。
 */
@property (nonatomic, strong, readonly) id<TSUgreenInterface> _Nullable ugreen;

// TSKitBaseInterface.h

/**
 * @brief Reports the result of an operation.
 * @chinese 返回操作执行结果。
 *
 * @param isSuccess
 * EN: YES if the operation succeeded, otherwise NO.
 * CN: 操作成功时为 YES，失败时为 NO。
 *
 * @param error
 * EN: The reason for failure, or nil on success.
 * CN: 操作失败时的错误，成功时为 nil。
 */
typedef void (^TSCompletionBlock)(BOOL isSuccess, NSError *_Nullable error);

/**
 * @brief Check whether the current device supports this module.
 * @chinese 检查当前设备是否支持该模块。
 *
 * @return
 * EN: YES if the module is supported, otherwise NO.
 * CN: 当前设备支持该模块时返回 YES，否则返回 NO。
 */
- (BOOL)isSupport;

// TSUgreenInterface.h

/**
 * @brief Receives the result of a UGREEN configuration query.
 * @chinese 接收绿联设备配置的查询结果。
 *
 * @param config
 * EN: The complete device configuration on success, or nil on failure.
 * CN: 成功时返回设备的完整配置，失败时为 nil。
 *
 * @param error
 * EN: The reason the configuration could not be read, or nil on success.
 * CN: 读取配置失败时的错误，成功时为 nil。
 */
typedef void (^TSUgreenConfigResultBlock)(TSUgreenConfigModel *_Nullable config,
                                         NSError *_Nullable error);

/**
 * @brief Check whether the current device supports UGREEN configuration.
 * @chinese 检查当前设备是否支持绿联配置读写。
 *
 * @return
 * EN: YES if the device supports fetchConfig: and setConfig:completion:, otherwise NO.
 * CN: 设备支持 fetchConfig: 和 setConfig:completion: 时返回 YES，否则返回 NO。
 */
- (BOOL)isSupportConfig;

/**
 * @brief Read the complete UGREEN configuration, including the shared danmaku color.
 * @chinese 读取绿联设备的完整配置，包含实时弹幕全局颜色索引。
 *
 * @param completion
 * EN: Called once on the main thread with the configuration or an error.
 * CN: 在主线程回调一次，返回完整配置或错误。
 *
 * @note
 * [EN]: If the read fails, stop editing until the current settings can be retrieved.
 * [CN]: 读取失败时应停止本次修改，避免用默认值覆盖设备配置。
 */
- (void)fetchConfig:(TSUgreenConfigResultBlock)completion;

/**
 * @brief Write all UGREEN configuration fields to the device.
 * @chinese 将绿联配置的全部字段写入设备。
 *
 * @param config
 * EN: The latest configuration returned by fetchConfig: with the desired edits applied.
 * CN: 通过 fetchConfig: 读取最新配置后，仅修改目标字段所得的完整配置。
 *
 * @param completion
 * EN: Called once on the main thread with the write result and any error.
 * CN: 在主线程回调一次，返回写入结果和失败时的错误。
 *
 * @discussion
 * [EN]: Serialize the entire read, edit, write and verification sequence per device.
 *       All fields are written. Preserve danMuColorIndex when editing other settings.
 * [CN]: 同一设备的读取、修改、整包写入和回读需按顺序完成，再开始下一次保存。
 *       修改其他设置时需保留 danMuColorIndex 的当前值。
 */
- (void)setConfig:(TSUgreenConfigModel *)config completion:(TSCompletionBlock)completion;
```

### 2.3 两端方法对照

| TopStep iOS | FitCloudKit beta.19 | Android UGreenAbility |
|---|---|---|
| `realtimeDanMu.isSupport` | `allConfig.firmware.withUgreenDanmaku` 与对应 API 可用性 | `compat.isSupportDanMu()` |
| `addDanMuItems:completion:` | `sendDanmakuArray:completion:` | `addDanMu(items)` |
| `fetchDanMuItems:` | `queryDanmakuArrayWithCompletion:` | `requestDanMu()` |
| `deleteDanMuAtIndex:completion:` | `deleteDanmakuAtIndex:completion:` | `deleteDanMu(index)` |
| `clearDanMuWithScope:completion:` | `clearDanmakuWithMode:completion:` | `clearDanMu(type)` |
| `registerDeviceDidEnterDanMuPage:` | `FITCLOUDEVENT_WATCHSIDE_ENTERED_DANMAKU_PAGE_NOTIFY` | `observeUGreenMessage()`，仅 `ENTER_DANMU` |
| `ugreen.fetchConfig:` | `queryUgreenConfigWithCompletion:` | `requestConfig()` |
| `ugreen.setConfig:completion:` | `setUgreenConfig:completion:` | `setConfig(config)` |

Fit 当前的 `isSupport` 和 `isSupportConfig` 都读取 `withUgreenDanmaku`，现有接入没有单独的配置能力位。App 分别判断两个入口。配套版本通过构建检查后，仍需按实际能力处理查询、单删不可用的情况。单项不可用仅对该请求返回 2004。若无法查询，页面禁用设备列表和按位置删除，仍可执行支持的添加、范围清除。写操作完成后提示“指令已完成，设备不支持查询”，不重复提交。

<a id="models"></a>
## 3. 模型定义

**核对口径。** “默认”指 TopStep iOS 新建模型的值。FitCloudKit 列记录 beta.19 模拟器公开模型的初始化和 `isValid` 结果。设备回读以实际值为准，不能用模型初值代替。枚举、位掩码、布尔值和色表索引均无物理单位。

**验证方法。** 在 arm64 iOS 模拟器直接创建 `FitCloudDanmakuModel`、`FitCloudUgreenConfig`。其余字段取合法值，每轮只变更一个字段，枚举和字节属性逐值测试 0…255，布尔值测两态。另测中英文文本、完整有符号 16 位纵坐标及越界值、非零颜色复制。该检查不访问蓝牙，不能据此推断屏幕效果、固件支持范围或出厂设置。

### 3.1 单条弹幕 · TSDanMuItem.h

查询和发送复用同一个模型，仅传输下列六个业务字段。模型不持有颜色、设备 ID 或列表索引。

```objc
/**
 * @brief Represents one realtime danmaku item sent to or retrieved from the device.
 * @chinese 表示一条可发送到设备或从设备查询得到的实时弹幕。
 *
 * @discussion
 * [EN]: All items share the color selected by TSUgreenConfigModel.danMuColorIndex.
 * [CN]: 所有弹幕共用 TSUgreenConfigModel.danMuColorIndex 指定的颜色。
 */
@interface TSDanMuItem : TSKitBaseModel <NSCopying>

/**
 * @brief Identifies whether the item belongs to the current user or a friend.
 * @chinese 标识该弹幕属于当前用户还是好友。
 *
 * @note
 * [EN]: Use TSDanMuTypeMine (1, default) or TSDanMuTypeFriend (2).
 * [CN]: TSDanMuTypeMine（1，默认）表示我的弹幕，TSDanMuTypeFriend（2）表示好友弹幕。
 */
@property (nonatomic, assign) TSDanMuType type;

/**
 * @brief Text displayed by the device.
 * @chinese 设备显示的弹幕文本。
 *
 * @note
 * [EN]: Required at initialization. Send 1 to 128 UTF-8 bytes, excluding the terminator.
 * [CN]: 初始化时必传，无默认文本。发送时要求 1 至 128 个 UTF-8 字节，不计结尾终止符。
 */
@property (nonatomic, copy) NSString *text;

/**
 * @brief Reserved font size in device pixels (px). Current firmware ignores it when rendering text.
 * @chinese 弹幕字号（设备像素，px），预留属性。当前固件暂不支持通过此属性调整显示字号。
 *
 * @discussion
 * [EN]: The SDK still sends this value and can read it back from the device.
 *       A matching value does not mean the device applied the font size.
 * [CN]: SDK 仍会下发该值，并可从设备回读。回读值与下发值一致不代表显示字号已生效。
 *
 * @note
 * [EN]: Keep the default of 32 px. The SDK accepts values from 1 to 255 when sending.
 * [CN]: 建议保留默认值 32 px。SDK 发送时仍校验取值范围为 1 至 255。
 */
@property (nonatomic, assign) UInt8 fontSize
    __attribute__((deprecated("Current firmware ignores this value. Keep the default of 32 px. "
                              "当前固件暂不支持调整弹幕字号，建议保留默认值 32 px。")));

/**
 * @brief Animation displayed with the danmaku text.
 * @chinese 伴随弹幕文字显示的动画类型。
 *
 * @note
 * [EN]: TopStep sends none (0, default), heart (1), birthday one (2) or birthday two (3).
 * [CN]: TopStep 允许发送无动画（0，默认）、爱心（1）、生日一（2）或生日二（3）。
 */
@property (nonatomic, assign) TSDanMuAnimation animation;

/**
 * @brief Scrolling speed in pixels per second.
 * @chinese 弹幕滚动速度，单位为像素每秒。
 *
 * @note
 * [EN]: TopStep defaults to 60 px/s and accepts 1 to 255 for sending.
 *       Actual scrolling depends on the device.
 * [CN]: TopStep 默认值为 60 px/s，发送校验范围为 1 至 255，实际滚动效果由设备决定。
 */
@property (nonatomic, assign) UInt8 speed;

/**
 * @brief Vertical position of the danmaku on the device screen.
 * @chinese 弹幕在设备屏幕上的纵坐标。
 *
 * @note
 * [EN]: TSDanMuRandomYCoordinate (-32768, default) requests a random position.
 *       TopStep accepts fixed coordinates from 0 to 32767 for sending.
 *       The device determines the coordinate unit and visible area.
 * [CN]: 默认为 TSDanMuRandomYCoordinate（-32768），由设备随机选择位置。
 *       TopStep 发送固定位置时校验 0 至 32767。坐标单位及可见区域以设备为准。
 */
@property (nonatomic, assign) NSInteger yCoordinate;

/**
 * @brief Initialize a realtime danmaku item with the supplied text.
 * @chinese 使用指定文本初始化实时弹幕。
 *
 * @param text
 * EN: Nonempty display text of up to 128 UTF-8 bytes.
 * CN: 非空弹幕文本，按 UTF-8 编码计算最多 128 字节。
 *
 * @return
 * EN: An item with a copy of the text, the current user as owner, and default styling.
 * CN: 初始化后的弹幕，保存文本副本，归属默认为当前用户，使用默认显示样式。
 */
- (instancetype)initWithText:(NSString *)text NS_DESIGNATED_INITIALIZER;

/**
 * @brief Create a realtime danmaku item with default styling.
 * @chinese 创建使用默认样式的实时弹幕。
 *
 * @param text
 * EN: Nonempty display text of up to 128 UTF-8 bytes.
 * CN: 非空弹幕文本，按 UTF-8 编码计算最多 128 字节。
 *
 * @return
 * EN: A new item initialized with initWithText:.
 * CN: 通过 initWithText: 初始化的弹幕对象。
 */
+ (instancetype)itemWithText:(NSString *)text;

/**
 * @brief Default initialization is unavailable. Use initWithText: instead.
 * @chinese 禁用无参初始化，请使用 initWithText:。
 *
 * @return
 * EN: No instance can be created with this unavailable initializer.
 * CN: 此初始化方法不可用，无法通过该方法创建实例。
 */
- (instancetype)init NS_UNAVAILABLE;

/**
 * @brief Creation without text is unavailable. Use itemWithText: instead.
 * @chinese 禁用无参创建，请使用 itemWithText:。
 *
 * @return
 * EN: No instance can be created with this unavailable method.
 * CN: 此方法不可用，无法通过该方法创建实例。
 */
+ (instancetype)new NS_UNAVAILABLE;

@end
```

<a id="itemfields"></a>
#### 单条弹幕字段核对

| 字段与单位 | TopStep 默认值 | TopStep 发送规则 | FitCloudKit beta.19 同名字段实测 | Android `04a31db3` |
|---|---|---|---|---|
| `type` · 枚举 | 1 我的 | 1 我的、2 好友 | 初值 1，仅 1、2 通过 | `type` 必传，1、2 |
| `text` · UTF-8 字节 | 必传，复制入参 | 1…128 字节，不计终止符。超长拒绝整批 | 初值 nil，校验失败。空串、129 字节失败，1、127、128 字节通过。中文混排 128 通过、129 失败 | `text` 必传，发送时截断到 128 字节 |
| `fontSize` · px（预留） | 32 | 1…255，建议保留默认值。读写时触发 `deprecated` 编译警告，SDK 仍可下发和回读。当前固件不据此调整显示字号 | 初值 32，1…255 通过 | `fontSizePx` 必传，标注 0…255 |
| `animation` · 枚举 | 0 无 | 0 无、1 爱心、2 生日一、3 生日二 | 初值 0。枚举仅定义 0…3，但 0…255 均通过模型校验 | `animation` 默认 0，定义 0…3 |
| `speed` · px/s | **60** | 1…255，适配器显式赋值 | **初值 100**，1…255 通过 | `walkSpeedPxPerSec` 必传，标注 0…255 |
| `yCoordinate` · 纵坐标，单位待确认 | −32768 随机 | −32768 或固定值 0…32767，其他值返回 3001 | 初值 −32768。−32768…32767 共 65,536 个值均通过，−32769、32768 及 NSInteger 两端均失败 | `y` 默认 −32768，按有符号 16 位编码，越界时限制到边界值 |

**纵坐标的约束。** 原 TopStep 模型已拒绝随机标记以外的负数，正值上限由 Fit 的 `isValid` 兜底。本次在 `doesModelHasError` 补上 32767 上限，避免先收窄为 16 位再发生回绕。32767 只表示编码上界。厂商头文件未指定坐标单位、原点或实际可显示的最大值，不能直接标成像素。

**Demo 输入限制。** 当前滑块允许字号 12…64 px、速度 10…200 px/s，最多同时编辑 5 条草稿。固定 Y 滑块从 0 开始，上限为 `max(1, 屏幕高度 − 1)`，缺少高度时按 448 计算。界面量程不能证明设备坐标单位或容量。输入层在转为 `UInt8` 前检查原始值，SDK 收到已截断的值后无法还原。

**输入与回读分开处理。** 设备回读时保留可无损表示的原值和顺序，包括未知动画编号或发送端禁用的数值。页面对未知值显示原始编号，重新发送时再执行写入校验。

**转换规则。** 发送前校验整批，任何一项非法都不下发。查询按设备顺序逐条还原，禁止按文本去重、按归属排序或静默丢弃一条。元素类型错误、缺少必需文本或无法完整转换时整次查询失败，返回 4003，避免后续删除错位。需要显示全局颜色时，由 App 单独调用 `ugreen.fetchConfig:`。

### 3.2 全局配置 · TSUgreenConfigModel.h

```objc
/**
 * @brief Holds all UGREEN device settings written by setConfig:completion:.
 * @chinese 表示通过 setConfig:completion: 整包写入的绿联设备配置。
 *
 * @discussion
 * [EN]: Start with the result of fetchConfig: and change only the intended fields.
 *       A copy preserves all settings, including the shared danmaku color.
 * [CN]: 先调用 fetchConfig: 读取配置，再修改目标字段。复制模型时保留全部设置，
 *       包括实时弹幕的全局颜色索引。
 */
@interface TSUgreenConfigModel : TSKitBaseModel <NSCopying>

/**
 * @brief Indicates whether desktop mode is enabled.
 * @chinese 标识是否启用桌搭模式。
 *
 * @note
 * [EN]: YES enables desktop mode. The default is NO.
 * [CN]: YES 表示启用，默认为 NO，即关闭。
 */
@property (nonatomic, assign, getter=isDesktopModeEnabled) BOOL desktopModeEnabled;

/**
 * @brief Action triggered by pressing the device button three times.
 * @chinese 连续按三次设备按键后触发的功能。
 *
 * @note
 * [EN]: Choose on-site recording (0, default) or the voice assistant (1).
 * [CN]: 可选现场录音（0，默认）或语音助手（1）。
 */
@property (nonatomic, assign) TSUgreenTriplePressFunction triplePressFunction;

/**
 * @brief Bit mask of device pages that keep the screen on.
 * @chinese 指定设备哪些页面保持屏幕常亮的位掩码。
 *
 * @note
 * [EN]: Use none (0, default), music control (1), status (2), or both (3).
 *       Combine the flags with bitwise OR. Other bits are invalid.
 * [CN]: 默认为无（0）。音乐控制页（1）与状态页（2）可按位或组合为两页常亮（3）。
 *       写入时不允许包含其他位。
 */
@property (nonatomic, assign) TSUgreenAlwaysOnPage alwaysOnPages;

/**
 * @brief Theme of the device's music player.
 * @chinese 设备音乐播放器的显示主题。
 *
 * @note
 * [EN]: TopStep iOS supports custom (0, default), Deep Sea (1) and Aurora (2).
 * [CN]: TopStep iOS 可选自定义（0，默认）、深海（1）或极光（2）。
 */
@property (nonatomic, assign) TSUgreenPlayerTheme playerTheme;

/**
 * @brief Device palette index shared by all realtime danmaku.
 * @chinese 所有实时弹幕共用的设备色表索引。
 *
 * @discussion
 * [EN]: The device maps the index to a color for all realtime items, including those already stored.
 * [CN]: 设备根据色表索引确定所有实时弹幕的颜色，包括已存储的弹幕。
 *
 * @note
 * [EN]: Valid indices range from 0 to 5, inclusive. The default for a new model is 0.
 *       Read the current device configuration before making changes.
 * [CN]: 有效索引为 0 至 5（含两端），新建模型的默认值为 0。
 *       修改前先读取设备当前配置。
 */
@property (nonatomic, assign) UInt8 danMuColorIndex;

@end
```

<a id="configfields"></a>
#### 全局配置字段核对

| 字段与类型 | TopStep 默认值 | TopStep 写入规则 | FitCloudKit beta.19 实测 | Android `04a31db3` |
|---|---|---|---|---|
| `desktopModeEnabled` · 布尔值 | NO | NO 关、YES 开 | 同名，初值 NO，两态均通过 | `deskModeEnabled` 必传，布尔值 |
| `triplePressFunction` · 枚举 | 0 现场录音 | 0 现场录音、1 语音助手 | 同名，初值 0，仅 0 和 1 通过 | `keyFunction` 必传，0、1 |
| `alwaysOnPages` · 位掩码 | 0 无 | 0 无、1 音乐控制、2 状态、3 两者。拒绝未知位 | 同名，初值 0，仅 0…3 通过 | `keepScreenOnPages` 必传，组合音乐与状态位 |
| `playerTheme` · 枚举 | 0 自定义 | 0 自定义、1 深海、2 极光 | 同名，初值 0，仅 0…2 通过 | `lyricTheme` 必传，0 自定义，其余依项目约定，可能含 3、4 |
| `danMuColorIndex` · 色表索引 | 0 | 有效索引为 0 至 5（含两端），共 6 种颜色 | `danmakuColorIndex` 初值 0，0…255 均通过编码校验，复制索引 231 后仍为 231 | `danMuColorIndex` 默认 0，编码时限制到 0…255 |

颜色映射必须覆盖 `init`、`copyWithZone:`、`description`、设备配置转 TopStep 模型、TopStep 模型转设备配置。沿用 `modelWithFitCloudUgreenConfig:` 与 `toFitCloudUgreenConfig`，两处都要赋值。App 在将任意整数转为 `UInt8` 前检查范围，防止 256 被截断成 0。没有设备色表时不假定具体 RGB 值。

**保护未修改的字段。** 读取到当前 iOS 不支持的主题或未知常亮位时，不得替换为默认值。能无损表示时保留原值并提示，暂停整包保存。不能完整还原时返回 4003。调用方直接传入非法枚举或位掩码时按 3001 拒绝。设备色表未知时可以展示回读的原始索引，不能将 256 个编码都列为支持的颜色。

### 3.3 删除和清除的区别

| 调用 | iOS 传参 | Android 传参 | 结果 |
|---|---|---|---|
| `deleteDanMuAtIndex:completion:` | 完整列表中的位置，如 0 | 同一位置 | 仅删除该位置的一条 |
| `clearDanMuWithScope:completion:` | `TSDanMuClearScopeAll = 0` | `ALL = -1` | 清除全部 |
| 同上 | `TSDanMuClearScopeMine = 1` | `MINE = -2` | 清除我的 |
| 同上 | `TSDanMuClearScopeFriend = 2` | `FRIEND = -3` | 清除好友 |

例如完整列表为 `[我的 A，好友 B，我的 C]`，筛选后只显示 `[好友 B]`。点击第 0 行要调用 `deleteDanMuAtIndex:1`。清除全部则调用 `clearDanMuWithScope:TSDanMuClearScopeAll`。

- **App** 在生成展示行时保留原始位置和列表版本。提交时核对当前会话、列表版本及 `0 ≤ index < count`。三条记录时索引 3 由页面拦截。不要根据文本或对象相等性反查位置。
- **SDK** 在转换为底层参数前用 `NSInteger` 检查约定的数值范围，暂按 0…127。超出范围返回 3001，不发包。接口只收到索引，不能据此承诺识别超出设备当前列表长度的所有请求。超出暂定上限的记录仍须展示，禁用其单删操作。
- **设备状态** 通过写后重新查询核对。Android 的清除和单删使用无响应命令，iOS 头文件也未约定位置不存在时的具体错误。不得假设底层会校验用户选中的内容或报告索引失效。

<a id="flows"></a>
## 4. 流程图与时序图

### 4.1 操作流程 · 两个入口如何分工

```mermaid
flowchart TD
    Start["记录目标设备和连接会话"] --> Gate{"操作可用且业务就绪？"}
    Gate -->|否| Stop["结束等待，提示原因"]
    Gate -->|是| Choice{"操作类型"}
    Choice -->|查询| Read["按请求序号读取完整列表"]
    Choice -->|添加、单删、清除| Validate{"输入和选择是否有效？"}
    Validate -->|无效| Cancel["停止发包，提示重选或修正"]
    Validate -->|空批次| Empty["直接成功，无需刷新"]
    Validate -->|有效| Write["停用旧索引并串行写入"]
    Write -->|完成或结果不确定| Refresh{"原会话能否回读？"}
    Refresh -->|是| Read
    Refresh -->|否| Pending["提示无法核对，停用单删"]
    Read -->|已过期| Drop["忽略旧结果"]
    Read -->|当前有效| Check{"读取成功且符合预期？"}
    Check -->|是| Show["展示新列表，重建索引"]
    Check -->|否| Warn["提示异常，不自动重发"]
    Choice -->|保存配置| Save["排队读取最新配置"]
    Save -->|不可写| NoSave["停止保存，提示原因"]
    Save -->|可写| Merge["合并本次修改，整包写入"]
    Merge -->|写入完成| Verify["核对五项并展示实值"]
    Merge -->|失败或超时| NoRetry["保留未同步提示"]
```

**连接和请求归属。** 图示描述 App 操作流程。SDK 的直接调用检查顺序见[第 5 节](#errors)。业务就绪以 TopStep 连接器的 `isConnected` 为准。仅 `FitCloudKit.isConnected` 为真时，认证、资料加载或目标匹配可能尚未完成。App 在开始操作时记录设备标识和本次连接序号，断连、重新连接或切换设备时使原会话失效。同一台设备重新连接也须重新读取。每次发包、处理响应、继续写入和更新页面前都核对会话。入口中途变为 nil 时停止后续步骤，结束该请求的等待状态，不能向 nil 发消息后等待回调。

**职责划分。** SDK 对每个已提交的一次性请求完成一次。App 负责协调同一连接内的操作，检查页面是否有效、请求序号是否最新。过期请求只清理自己的状态，不覆盖界面、不关闭新请求的加载提示、不触发下一条命令。页面退出时取消页面订阅并作废未提交操作。新连接不得自动提交旧草稿。

**写入结果。** 完成回调与设备状态核对分别记录。写入前校验失败不会改变设备。写入已开始但发生超时或中断时，设备可能已执行部分操作。停止自动重试，恢复业务连接后先回读。若追加了部分弹幕，由用户核对后决定补发内容，禁止按文字去重或自动重发整批。

**重连和升级。** 同设备重新建立物理连接时重新准备资料，旧校时和资料回调不能完成新连接的准备。传输期间停止业务请求，升级启动失败时释放占用。若已进入 DFU，等待退出回调后再依据实际连接恢复。调用 `clear` 会终止原请求并清除监听，缓存的入口对象仍可接受新请求。

**页面交接。** 从弹幕页进入全局颜色页时解除监听，同一连接内保留尚未核对的列表和写入结果。首次回读失败时返回页面仍显示待核对，手动刷新成功后按条目和字段列出请求值与设备值。连接换代时清除旧会话。配置写入结果不确定时，同一连接的所有编辑页均须重读后再提交，旧队列不自动重试。

### 4.2 入页监听与全量查询

```mermaid
sequenceDiagram
    autonumber
    participant App as App 监听持有者
    participant DM as realtimeDanMu
    participant Fit as FitCloudKit
    participant Watch as 手表
    App->>DM: registerDeviceDidEnterDanMuPage
    DM->>Fit: 注册一个入页观察者
    Watch-->>Fit: 已进入弹幕页面
    Fit-->>DM: 发送入页通知
    DM->>DM: 记录会话与监听代次
    alt 主线程投递前已失效
        DM->>DM: 丢弃旧通知
    else 会话与监听仍有效
        DM-->>App: 主线程投递一次
        opt 页面需要列表且当前未在写入
            App->>DM: fetchDanMuItems
            DM->>Fit: queryDanmakuArrayWithCompletion
            Fit->>Watch: 请求完整列表
            Watch-->>Fit: 返回弹幕
            Fit-->>DM: 返回结果
            DM-->>App: 完整原序列表或错误
            App->>App: 只采用当前会话的最新结果
        end
    end
    App->>DM: 当前持有者取消时传 nil
    DM->>Fit: 移除观察者
```

- `registerDeviceDidEnterDanMuPage:` 注册时不触发。设备进入两次应转发两次，事件不携带列表。SDK 不主动查询，App 可合并多个刷新请求，写入期间仅记录待刷新。
- 每个实例只有一个监听。App 由同一持有者注册并向当前页面分发。旧页面退出只移除自己的订阅，不得取消新页面的回调。页面弱引用。替换或取消时递增监听代次，适配器执行 `clear` 或释放时移除观察者并作废待投递事件。
- 对切换前已收到、切换后才投递的通知，按入队时的会话和监听代次拦截。若底层切换后才首次发出旧设备的通知，且没有来源标识，单凭当前连接无法识别来源。需向厂商核实通知来源及投递顺序。此类事件最多触发当前会话的只读刷新，不能触发删除、追加或配置写入。

### 4.3 删除单条与刷新

```mermaid
sequenceDiagram
    autonumber
    participant App as App 列表
    participant DM as realtimeDanMu
    participant Fit as FitCloudKit
    App->>DM: 查询全部弹幕
    DM->>Fit: 请求完整列表
    Fit-->>DM: 我的 A、好友 B、我的 C
    DM-->>App: 原序列表，B 对应索引 1
    App->>App: 筛选好友，用户点击第 0 行
    alt 会话或列表版本失效
        App->>App: 取消删除，重新读取后重选
    else 选择有效且没有其他写入
        App->>App: 作废旧查询和索引，锁定写操作
        App->>DM: deleteDanMuAtIndex 传 1
        DM->>Fit: 按原始索引 1 删除
        Fit-->>DM: 写入结果
        DM-->>App: 主线程完成一次
        opt 同一会话已就绪并支持查询
            App->>DM: 单独查询新列表
            DM->>Fit: 重新查询
            Fit-->>DM: 新列表或错误
            DM-->>App: 返回刷新结果
            alt 最新结果为 A、C
                App->>App: 更新列表，C 的新索引为 1
            else 回读不符或失败
                App->>App: 提示状态，禁止沿用旧选择
            end
        end
        DM-->>App: 更早的入页查询迟到
        App->>App: 忽略旧结果，禁止恢复 B
    end
```

1. **分开维护草稿和设备列表。** 普通查询进行中或失败时，有效草稿仍可发送，也可按范围清除。单删必须有有效的完整列表和原始索引。连续入页通知共享正在进行的查询。页面只接纳当前会话、当前版本且序号最新的响应，旧查询的错误也不能覆盖新状态。
2. **写入互斥。** 同一连接内添加、清除、单删共享写入状态。提交任一写操作时作废旧查询与选择，等待写后核对结束前禁用再次提交。期间收到的入页刷新合并为一次查询，禁止排队重放旧索引。
3. **按回读结果恢复操作。** 已有写前快照时核对整表。没有写前快照时，追加只比对列表末尾与本次批次，范围清除只检查所选范围是否为空。读取成功后采用设备实值、重建索引，有差异时提示重新选择。写入结果不确定或写后回读失败时，草稿页底部切换为“刷新并核对”，点击只读列表，成功后恢复发送。无查询能力时按第 2.3 节处理。超时、断连时不得自动重发。
4. **剩余风险。** 设备协议没有稳定条目 ID 或列表版本号。本地版本只能拦截已知变化，无法保证其他客户端在查询后、删除前改动设备列表时仍命中原项。

### 4.4 全局颜色读改写

```mermaid
sequenceDiagram
    autonumber
    participant App as App 保存队列
    participant UG as ugreen
    participant Fit as FitCloudKit
    App->>App: 记录本次修改字段，等待前一次保存结束
    App->>UG: fetchConfig
    UG->>Fit: queryUgreenConfigWithCompletion
    Fit-->>UG: 最新完整配置或错误
    UG-->>App: 返回读取结果
    alt 会话失效、读取失败或字段不支持
        App->>App: 结束本次请求，不写设备
    else 允许保存
        App->>App: 复制最新配置，仅合并本次改动
        App->>UG: 再次检查会话，提交完整配置
        UG->>UG: 复制并校验快照
        UG->>Fit: setUgreenConfig
        Fit-->>UG: 返回指令结果
        UG-->>App: 主线程完成一次
        alt 写失败或会话失效
            App->>App: 保留未同步提示，不跨设备续写
        else 写入完成且仍为原会话
            App->>UG: 回读并核对五个字段
            UG-->>App: 返回设备实际配置或错误
            App->>App: 显示一致、差异或待核对状态
        end
    end
    App->>App: 结束本轮，下一轮从重新读取开始
```

**同一连接只执行一轮保存。** App 的颜色页和主题页共用保存队列。提交时仅记录本次改动字段及其值，轮到该请求后才读取最新配置。SDK 接收完整快照并保留全部字段，不依据默认值推断哪些字段被改动。若两次修改同一字段，后一次明确提交的值优先。断连时取消尚未执行的请求，重新连接后需重新确认。

例如颜色从 1 改到 2，同时将主题从极光改为深海。若先保存颜色，主题请求必须重新读取已包含颜色 2 的配置，仅覆盖主题。反向提交也应得到颜色 2 和深海。只串行执行两次写命令仍可能互相覆盖。

| 写后状态 | 页面处理 |
|---|---|
| 五个字段均一致 | 显示已同步，采用回读值作为下一次编辑的基准 |
| 回读成功但字段不同 | 显示设备实值和具体差异，不提示已同步，不自动补写 |
| 写操作完成但回读失败 | 显示“指令已完成，待重新读取”，不得把发出的模型当成已确认值 |
| 写入超时、断连或切换设备 | 结束本次等待，停止后续写入。仅在有效连接下重新读取后再允许保存 |

已有弹幕无需重新发送。颜色生效时机由固件决定，联调时分别观察已有与新发弹幕。

<a id="errors"></a>
## 5. 回调与错误处理

**不新增错误域、错误码或错误枚举。** 复用 TopStepToolKit 的 `TSError.h`、`TSErrorEnum.h` 和 `TSError.m`。弹幕操作使用 `kTSErrorDomainRealtimeDanMuName`，配置操作使用 `kTSErrorDomainUgreenName`。底层已经给出具体错误时保留原错误及描述，下面的缺省错误用于本地校验和底层失败却未给出错误的情况。

| 条件 | 现有错误码 | 返回约定 |
|---|---|---|
| 输入非法、删除索引超出数值范围、清除范围非法 | `eTSErrorInvalidParam` · 3001 | 使用 `TSERROR_INVALID_PARAM` 或 `TSERROR_MESSAGE`，不发包 |
| 已建立物理连接，认证、资料加载或目标确认尚未完成 | `eTSErrorNotReady` · 2001 | 不发包，页面显示准备中，待业务就绪后重新判断能力 |
| 当前连接已断开或原请求所属会话已结束 | `eTSErrorUnConnected` · 2003 | 终止旧请求，不向其他连接续发 |
| 设备不支持、对应操作不可用 | `eTSErrorNotSupport` · 2004 | `TSERROR_NOTSUPPORT`，不发包 |
| SDK 拒绝与当前写入冲突的请求 | `eTSErrorIsBusy` · 2006 | 不重复发包。页面已拦截的重复点击不产生 SDK 请求 |
| 查询列表或配置失败且缺少底层错误 | `eTSErrorDataGetFailed` · 4001 | `TSERROR_DATA_GET_FAILED` |
| 添加、删除、清除或设置失败且缺少底层错误 | `eTSErrorDataSetFailed` · 4002 | `TSERROR_DATA_SET_FAILED` |
| 列表元素无法还原，或成功响应缺少应有数据 | `eTSErrorDataFormatError` · 4003 | `TSERROR_DATA_ERROR`，禁止返回部分列表或默认配置 |
| 底层未回调且 SDK 请求已超时 | `eTSErrorTimeoutError` · 6001 | 结束等待，忽略迟到结果，写入状态待核对 |

- 传入的一次性完成回调在主线程恰好调用一次。写操作返回 `(YES, nil)` 或 `(NO, error)`，查询返回 `(结果, nil)` 或 `(nil, error)`。所有本地错误均含 `NSLocalizedDescriptionKey`。可空写回调传 `nil` 时仍执行合法操作。
- **检查顺序。** App 先确认入口存在。对已实现的请求先校验参数，添加空数组直接成功，再检查断连、业务准备状态、能力及写冲突。已明确无实现的非空占位对象按 2004 处理。App 对 nil 入口禁用操作，不等待不存在的回调。
- **只结束一次。** 适配层沿用各操作的底层超时约定，缺少可靠超时回调时使用 SDK 请求超时机制兜底。具体时长按已有通信策略配置，测试使用可控时钟。正常结果、断连、超时竞争同一完成状态，先完成者取消计时并释放回调，其余结果不再投递。真实底层错误优先保留。持续监听独立于一次性请求。
- **空列表判定。** `YES, @[], nil` 对外返回 `@[], nil`。在厂商未确认 `YES, nil, nil` 表示空列表前，按缺失数据返回 `nil, 4003`，停用旧索引。真机记录空设备原始返回，若证实 nil 是正常空列表，须同步调整本节与 `TC-E-002`。明确失败时保留具体错误，缺失时用 4001。
- 从 `TSRealtimeDanMuDefines.h` 删除 `TSRealtimeDanMuErrorCode` 及其两个枚举值。`doesModelHasError` 原来的 `32001` 和非法清除范围原来的 `32002` 均替换为 `eTSErrorInvalidParam`（3001）。删除索引校验使用同一错误码。通过 `NSLocalizedDescriptionKey` 说明具体原因。
- **失败兜底。** 添加、清除、单删及配置写入在 `NO, nil` 时均返回 4002。读取明确失败且无错误时用 4001，报告成功却缺少数据时用 4003。原会话先返回的具体错误保留其错误域和错误码。仅匹配相应 ToolKit 错误域的 2004 才按能力缺失处理，厂商 20004 等无法确认结果的写错误需重读核对。

<a id="changes"></a>
## 6. 代码落点与交付顺序

| 顺序 | 位置 | 改动与验收内容 |
|---|---|---|
| 0 | 依赖与构建 · 两个工程的 Podfile 和锁文件、`TopStepFitKit.podspec`、`TopStepComKit-Git.podspec`、`FITCLOUDKIT_POD_INTEGRATION.md` | 将源码、预编译包和接入示例统一到本次验证的 beta.19。增加版本检查，分别验证配套包与拒绝旧依赖 |
| 1 | TopStepInterfaceKit · `TSRealtimeDanMuInterface.h`、`TSDanMuItem.h/.m`、`TSRealtimeDanMuDefines.h` | 增加三个方法和查询 Block。删除单条颜色属性及初始化、复制逻辑。移除弹幕错误枚举，模型校验改用 `eTSErrorInvalidParam`，补固定纵坐标上限 |
| 2 | TopStepInterfaceKit · `TSUgreenConfigModel.h/.m`、`TSUgreenInterface.h` | 增加颜色属性，更新默认值、复制、描述和整包读写说明 |
| 3 | TopStepFitKit · `TSFitRealtimeDanMu.m` | 移除单条颜色，显式转换六个字段。复用业务就绪及 `withUgreenDanmaku` 判断。接入查询、单删和入页通知。处理会话失效、注销观察者、写失败兜底与单次回调 |
| 4 | TopStepFitKit · `TSUgreenConfigModel+Fit.m`、`TSFitUgreen.m` | 双向映射颜色。预检业务连接，复制并校验同一份快照。区分数据缺失与读失败，统一超时和迟到响应处理 |
| 5 | `TSNpkRealtimeDanMu.m`、`TSFwRealtimeDanMu.m` | 现有不支持实现补齐新增方法。查询和删除回调不支持，注册监听不会产生事件。入口本身为 `nil` 时由 App 禁用操作 |
| 6 | TopStepComKit · `TopStepComKit.h`，Example · `RealtimeDanMu/` | 更新入口注释。分开草稿和设备列表。删除草稿颜色字段、控件及其回调。区分 nil 入口与不支持的实现。统一监听持有者、写入互斥、最新查询判断和失败后恢复 |
| 7 | Example · `Ugreen/TSUgreenVC.m`、`Ugreen/Common/TSUgreenDisplay.h/.m`、`TSUgreenConfigSession.h/.m` | 五项配置均参与合并、比较和展示。按连接串行执行预读、合并、写入、回读，区分准备中、断开、待核对和已同步 |
| 8 | TopStepFitKit · `TSRealtimeDanMuModelTests.m`、`TSUgreenConfigModelTests.m` | 移除逐条颜色断言，覆盖速度 60、纵坐标边界和 3001。配置样本用非零颜色，补初始化、复制、相等比较和双向转换断言 |
| 9 | 打包与联调 | 分别构建 InterfaceKit、Fit Core/AI 及受协议影响的实现。执行[50 条验收用例](tests/realtime-danmu-test-cases.md)，记录设备边界与未验证项 |

### 核对依据和待验证项

- **TopStep iOS** · 两个模型的 `init`、`doesModelHasError` 和 `copyWithZone:`，对应的 Defines 头文件，`TSFitBleConnect.m` 1155–1174 行，`TSRealtimeDanMuDraft.m` 8–13 行。`danMuColorIndex` 为本次新增设计。
- **FitCloudKit beta.19** · `FitCloudKit.h` 2231–2257 行、`FitCloudDanmakuModel.h` 18–37 行、`FitCloudUgreenConfig.h` 15–31 行、`FitCloudKit+UGreen.h` 26–38 行、`FitCloudEvent.h` 244–246 行及 `FitCloudKitDefines.h` 2802–2864 行。字段表中的实测来自本次独立模型校验。
- **Android** · `android-sdk-wearkit` 的 `04a31db3` 快照。字段见 `UGreenDanMu.kt`、`UGreenConfig.kt`，编码见 `UGreenDanMuEncoder.kt` 35–51 行，命令见 `SpecialFeatureImpl.kt` 605–699 行。接口与入页事件见 `UGreenAbility.kt`、`UGreenMessage.kt`。
- **真机与厂商确认** · 删除索引上限及位置失效时的反馈、空列表实际载荷、无来源通知的跨连接投递、写入完成的含义。另记纵坐标单位与可见区域、可用速度、设备色表与改色生效时机。未验证的设备特性不写入对外承诺。
