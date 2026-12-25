#import <Foundation/Foundation.h>
#import "TSComEnumDefines.h"
#import <TopStepInterfaceKit/TSFileTransferDefines.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief An immutable battery rule for one file transfer purpose.
 * @chinese 指定文件传输用途的一条只读电量规则。
 *
 * @discussion
 * [EN]: Create a shared rule or specify an SDK platform, then pass the rules to initWithBatteryLimits:.
 * [CN]: 可创建共用规则或指定平台的规则，再通过 initWithBatteryLimits: 批量配置。
 */
@interface TSFileTransferBatteryLimit : NSObject

/**
 * @brief File transfer purpose covered by the rule.
 * @chinese 规则适用的文件传输用途。
 *
 * @discussion
 * [EN]: Select the operation that needs this minimum, such as firmware upgrade, dial installation, or music upload.
 * [CN]: 指定需要检查最低电量的操作，例如固件升级、表盘安装或音乐推送。
 *
 * @note
 * [EN]: TSFileTransferPurposeDefaultFile supplies a fallback for ordinary files. Main and camera firmware upgrades use their own purposes.
 * [CN]: TSFileTransferPurposeDefaultFile 是普通文件的兜底用途。主固件和相机固件升级各自使用独立的用途。
 */
@property (nonatomic, assign, readonly) TSFileTransferPurpose purpose;

/**
 * @brief SDK platform covered by the rule.
 * @chinese 规则适用的 SDK 平台。
 *
 * @discussion
 * [EN]: A platform-specific rule stores its TSSDKType as an NSNumber. A shared rule has a nil sdkType.
 * [CN]: 平台专属规则用 NSNumber 保存 TSSDKType，共用规则的 sdkType 为 nil。
 *
 * @note
 * [EN]: For the same purpose, a platform-specific rule takes precedence over the shared rule.
 * [CN]: 同一用途同时配置平台专属规则和共用规则时，优先使用平台专属规则。
 */
@property (nonatomic, copy, readonly, nullable) NSNumber *sdkType;

/**
 * @brief Minimum device battery percentage required for transfer.
 * @chinese 允许传输所需的最低设备电量百分比。
 *
 * @discussion
 * [EN]: Use a whole percentage from 0 to 100 inclusive. A value of 20 allows a valid reading of 20% and blocks a reading of 19%.
 * [CN]: 取 0 至 100 的整数，含两端。设置为 20 时，有效读数 20% 可通过检查，19% 会被拦截。
 *
 * @note
 * [EN]: A minimum of 0 still requires a valid battery reading.
 * [CN]: 设为 0 时仍需取得有效的电量读数。
 */
@property (nonatomic, assign, readonly) NSInteger minimumPercent;

/**
 * @brief Create a battery rule shared by all platforms.
 * @chinese 为指定用途创建各平台共用的电量规则。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 *
 * @return
 * EN: An immutable rule with a nil sdkType.
 * CN: 一条 sdkType 为 nil 的只读规则。
 */
- (instancetype)initWithPurpose:(TSFileTransferPurpose)purpose minimumPercent:(NSInteger)minimumPercent;

/**
 * @brief Create a battery rule for one SDK platform.
 * @chinese 为指定用途和平台创建电量规则。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param sdkType
 * EN: SDK platform that uses the rule.
 * CN: 这条规则适用的 SDK 平台。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 *
 * @return
 * EN: An immutable rule for the specified platform.
 * CN: 一条适用于指定平台的只读规则。
 */
- (instancetype)initWithPurpose:(TSFileTransferPurpose)purpose
                        sdkType:(TSSDKType)sdkType
                 minimumPercent:(NSInteger)minimumPercent;

- (instancetype)init NS_UNAVAILABLE;
+ (instancetype)new NS_UNAVAILABLE;
@end

/**
 * @brief Minimum device battery levels for file transfers by purpose and platform.
 * @chinese 按文件传输用途和平台配置的最低设备电量。
 *
 * @discussion
 * [EN]: Set shared rules and platform overrides through TSKitConfigOptions.fileTransferBatteryConfig.
 *       Adding or updating a rule with an invalid purpose, platform or percentage preserves the previous value.
 * [CN]: 通过 TSKitConfigOptions.fileTransferBatteryConfig 管理共用规则和平台专属规则。
 *       添加或更新时，若用途、平台或百分比无效，会忽略本次写入并保留原值。
 */
@interface TSFileTransferBatteryConfig : NSObject <NSCopying>

/**
 * @brief Snapshot of the rules in this configuration.
 * @chinese 当前已配置的全部电量规则快照。
 *
 * @discussion
 * [EN]: defaultConfig lists factory entries with local edits applied. init and initWithBatteryLimits: list the supplied rules.
 *       Entries retain their original positions. Inherited matches are resolved at lookup time.
 * [CN]: defaultConfig 列出出厂条目及其当前覆盖值；init 和 initWithBatteryLimits: 列出自行配置的条目。
 *       替换同键规则保留原位置，按用途继承的值在查询生效门槛时解析。
 *
 * @note
 * [EN]: An empty configuration returns an empty array. Later edits to the configuration do not change a previously returned snapshot.
 * [CN]: 空配置返回空数组。后续编辑配置时，先前取得的快照保持原值。
 */
@property (nonatomic, copy, readonly) NSArray<TSFileTransferBatteryLimit *> *currentBatteryLimit;

/**
 * @brief Create an empty battery configuration.
 * @chinese 创建一份空的电量配置。
 *
 * @return
 * EN: A new editable configuration. Unmatched transfers inherit a factory minimum when one exists.
 * CN: 一份独立、可编辑的配置。未命中 App 规则时，仅在对应平台有出厂条目时继承其门槛。
 */
- (instancetype)init;

/**
 * @brief Create a battery configuration from an ordered list of rules.
 * @chinese 按给定顺序用一组规则创建电量配置。
 *
 * @param batteryLimits
 * EN: Initial rules in insertion order. For the same purpose and platform scope, the last valid rule
 *     supplies the minimum and the first valid rule sets the position.
 * CN: 按添加顺序排列的初始规则。用途和平台范围相同时，以最后一条有效规则的门槛为准，位置取首次有效添加的位置。
 *
 * @return
 * EN: An editable configuration containing the valid rules. An empty array creates an empty configuration.
 * CN: 一份包含有效规则的可编辑配置。传入空数组会创建空配置。
 */
- (instancetype)initWithBatteryLimits:(NSArray<TSFileTransferBatteryLimit *> *)batteryLimits NS_DESIGNATED_INITIALIZER;

/**
 * @brief Create the default battery configuration.
 * @chinese 创建默认电量配置。
 *
 * @return
 * EN: Returns an independently editable configuration. Where presets are available, main and camera firmware upgrades
 *     require 30%, AI dial previews use 0% or 10% depending on the device, and other transfers require 10%.
 *     A valid battery reading equal to the minimum passes.
 * CN: 每次返回可独立编辑的配置。提供预设时，主固件和相机固件升级的门槛为 30%，AI 表盘预览按设备取 0% 或 10%，
 *     其他传输为 10%。有效电量读数等于门槛即可通过。
 */
+ (instancetype)defaultConfig;

/**
 * @brief Add or replace the shared minimum for a file transfer purpose.
 * @chinese 添加或替换指定用途的共用电量门槛。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 */
- (void)addBatteryLimitForPurpose:(TSFileTransferPurpose)purpose minimumPercent:(NSInteger)minimumPercent;

/**
 * @brief Add or replace the minimum for one purpose on one platform.
 * @chinese 添加或替换指定平台、指定用途的电量门槛。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param sdkType
 * EN: SDK platform that uses the rule.
 * CN: 这条规则适用的 SDK 平台。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 */
- (void)addBatteryLimitForPurpose:(TSFileTransferPurpose)purpose
                          sdkType:(TSSDKType)sdkType
                  minimumPercent:(NSInteger)minimumPercent;

/**
 * @brief Remove the shared rule for a file transfer purpose.
 * @chinese 移除指定用途的共用规则。
 *
 * @discussion
 * [EN]: Removes the App override. Remaining rules and factory defaults apply to subsequent transfers.
 * [CN]: 移除 App 的共用覆盖后，后续传输按剩余规则和出厂门槛判定。
 *
 * @param purpose
 * EN: File transfer purpose whose rule should be removed.
 * CN: 要移除规则的文件传输用途。
 */
- (void)removeBatteryLimitForPurpose:(TSFileTransferPurpose)purpose;

/**
 * @brief Remove a platform-specific rule for a file transfer purpose.
 * @chinese 移除指定用途的平台专属规则。
 *
 * @discussion
 * [EN]: Removes the App override. Subsequent transfers use remaining App rules and then factory defaults.
 * [CN]: 移除 App 的平台覆盖后，先查其余 App 规则，再查出厂表。出厂条目本身由 SDK 管理。
 *
 * @param purpose
 * EN: File transfer purpose whose rule should be removed.
 * CN: 要移除规则的文件传输用途。
 *
 * @param sdkType
 * EN: SDK platform that uses the rule.
 * CN: 这条规则适用的 SDK 平台。
 */
- (void)removeBatteryLimitForPurpose:(TSFileTransferPurpose)purpose sdkType:(TSSDKType)sdkType;

/**
 * @brief Update an existing shared minimum.
 * @chinese 修改已存在的共用电量门槛。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 *
 * @return
 * EN: YES if the rule was updated, or NO if the rule is missing or any argument is invalid.
 * CN: 更新成功返回 YES。规则不存在或参数无效时返回 NO。
 */
- (BOOL)updateBatteryLimitForPurpose:(TSFileTransferPurpose)purpose minimumPercent:(NSInteger)minimumPercent;

/**
 * @brief Update an existing platform-specific minimum.
 * @chinese 修改已存在的平台专属电量门槛。
 *
 * @param purpose
 * EN: File transfer purpose to configure.
 * CN: 要配置的文件传输用途。
 *
 * @param sdkType
 * EN: SDK platform that uses the rule.
 * CN: 这条规则适用的 SDK 平台。
 *
 * @param minimumPercent
 * EN: Lowest battery percentage that passes the check, from 0 to 100 inclusive.
 * CN: 允许通过检查的最低电量，取 0 至 100 的整数，含两端。
 *
 * @return
 * EN: YES if the rule was updated, or NO if the rule is missing or any argument is invalid.
 * CN: 更新成功返回 YES。规则不存在或参数无效时返回 NO。
 */
- (BOOL)updateBatteryLimitForPurpose:(TSFileTransferPurpose)purpose
                             sdkType:(TSSDKType)sdkType
                      minimumPercent:(NSInteger)minimumPercent;

/**
 * @brief Look up the shared entry for a file transfer purpose.
 * @chinese 精确查询当前配置中指定用途的共用条目。
 *
 * @param purpose
 * EN: File transfer purpose to look up.
 * CN: 要查询的文件传输用途。
 *
 * @return
 * EN: The shared percentage for this exact purpose, or nil if no shared rule exists. A configured minimum of zero returns @0.
 * CN: 返回该用途的共用百分比。未配置共用规则时返回 nil，显式设置为零时返回 @0。
 */
- (nullable NSNumber *)batteryLimitForPurpose:(TSFileTransferPurpose)purpose;

/**
 * @brief Look up the platform entry for this exact purpose.
 * @chinese 精确查询当前配置中指定平台和用途的条目，默认配置也包含出厂条目。
 *
 * @param purpose
 * EN: File transfer purpose to look up.
 * CN: 要查询的文件传输用途。
 *
 * @param sdkType
 * EN: SDK platform that uses the rule.
 * CN: 这条规则适用的 SDK 平台。
 *
 * @return
 * EN: The platform-specific percentage, or nil if that override is absent, even if a shared rule exists.
 * CN: 返回该平台的专属百分比。未配置专属规则时返回 nil，即使该用途已有共用规则。
 */
- (nullable NSNumber *)batteryLimitForPurpose:(TSFileTransferPurpose)purpose sdkType:(TSSDKType)sdkType;

#pragma mark - SDK 传输预检

/**
 * @brief Resolve the configured battery minimum for a transfer.
 * @chinese 查询本次传输应采用的配置门槛。
 *
 * @discussion
 * [EN]: For each purpose, look up the platform rule first, then the shared rule.
 *       AI dial previews can inherit the dial installation rule. Ordinary files can fall back to TSFileTransferPurposeDefaultFile.
 *       Main and camera firmware upgrades use only rules for their respective purposes.
 * [CN]: 每个用途先查平台专属规则，再查共用规则。AI 表盘预览可继承表盘安装规则。
 *       普通文件仍未匹配时，再查 TSFileTransferPurposeDefaultFile。主固件和相机固件升级各自只查本用途的规则。
 *
 * @param purpose
 * EN: Purpose of the transfer being checked.
 * CN: 本次传输的用途。
 *
 * @param sdkType
 * EN: Platform handling this transfer.
 * CN: 执行本次传输的 SDK 平台。
 *
 * @return
 * EN: The matching App minimum or the exact factory minimum. Returns nil if neither exists or the input is invalid. Zero is valid.
 * CN: 优先取 App 规则，其次取该平台该用途的出厂值。两者均无或参数无效时返回 nil。@0 是有效门槛。
 */
- (nullable NSNumber *)configuredMinimumPercentForPurpose:(TSFileTransferPurpose)purpose sdkType:(TSSDKType)sdkType;

/**
 * @brief Resolve a minimum and identify whether it came from the App.
 * @chinese 查询生效门槛，并标明是否命中了 App 配置的规则。
 * @param purpose EN: Transfer purpose. CN: 传输用途。
 * @param sdkType EN: Platform performing the transfer. CN: 执行传输的平台。
 * @param isCustom EN: Receives YES for a matching App rule, including zero. Pass NULL to ignore.
 *                 CN: 命中 App 规则时写入 YES，含显式设置为零；可传 NULL。
 * @return EN: Effective minimum, or nil if no rule matches or the input is invalid.
 *         CN: 生效门槛。未匹配规则或参数无效时返回 nil。
 */
- (nullable NSNumber *)configuredMinimumPercentForPurpose:(TSFileTransferPurpose)purpose
                                                  sdkType:(TSSDKType)sdkType
                                                 isCustom:(BOOL * _Nullable)isCustom;

/**
 * @brief Compare a device battery reading with the required minimum.
 * @chinese 用设备电量读数检查本次传输的门槛。
 *
 * @param percent
 * EN: Device reading as a whole percentage from 0 to 100. Pass nil if the reading is unavailable.
 * CN: 设备电量读数，应为 0 至 100 的整数百分比。未取得读数时传 nil。
 *
 * @param minimum
 * EN: Inclusive minimum percentage for this transfer.
 * CN: 本次传输所需的最低百分比，等于门槛即可通过。
 *
 * @param purpose
 * EN: Transfer purpose included in a low-battery error.
 * CN: 低电量错误中记录的传输用途。
 *
 * @param sdkType
 * EN: SDK platform included in a low-battery error.
 * CN: 低电量错误中记录的平台类型。
 *
 * @param domain
 * EN: Error domain for the operation.
 * CN: 本次业务使用的错误域。
 *
 * @param lowCode
 * EN: Error code for a valid reading below the minimum.
 * CN: 有效读数低于门槛时使用的业务错误码。
 *
 * @return
 * EN: Returns nil when the reading meets or exceeds the minimum. A missing reading returns a not-ready error.
 *     An invalid reading returns a data error. A valid reading below the minimum returns an error with code lowCode.
 * CN: 有效读数达到或超过门槛时返回 nil。缺少读数返回未就绪错误，读数无效返回数据错误。
 *     有效读数低于门槛时，返回错误码为 lowCode 的错误。
 */
+ (nullable NSError *)errorForBatteryPercent:(nullable NSNumber *)percent minimum:(NSNumber *)minimum
                                     purpose:(TSFileTransferPurpose)purpose sdkType:(TSSDKType)sdkType
                                      domain:(NSString *)domain lowCode:(NSInteger)lowCode;

@end

NS_ASSUME_NONNULL_END
