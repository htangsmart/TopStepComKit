Pod::Spec.new do |s|
    s.name             = 'TopStepComKit-Git'
    s.version          = '1.0.0-35'
    s.summary          = 'TopStepComKit SDK for iOS development'

    s.description      = <<-DESC
    TopStep SDK provides a comprehensive set of tools and interfaces for iOS development.
    It includes multiple modules that can be used independently based on your needs.
    DESC

    s.homepage         = 'https://github.com/htangsmart/TopStepComKit'
    s.license          = { :type => 'MIT', :file => 'LICENSE' }
    s.author           = { 'rd@hetangsmart.com' => 'tengzhang@topstep-tech.com' }
    s.source           = { :git => 'https://github.com/htangsmart/TopStepComKit.git', :tag => s.version.to_s }

    s.ios.deployment_target = '15.0'
    s.swift_versions = ['5.0']

    # 基础配置
    s.pod_target_xcconfig = {
        'VALID_ARCHS' => 'arm64',
        'EXCLUDED_ARCHS[sdk=iphonesimulator*]' => 'arm64 x86_64',
        'BUILD_LIBRARY_FOR_DISTRIBUTION' => 'YES',
        'HEADER_SEARCH_PATHS' => '$(inherited) ${PODS_ROOT}/TopStepComKit-Git/TopStepComKit-Git/Classes/**',
        'OTHER_LDFLAGS' => '$(inherited) -ObjC',
        'ONLY_ACTIVE_ARCH' => 'NO',
        'SWIFT_OPTIMIZATION_LEVEL' => '-Onone'
    }

    # 添加静态库支持
    s.static_framework = true

    # 默认安装完整 AI 及以下平台和 Fit 插件。FitCoreImp 与 FitAIImp 包含同名的
    # TopStepFitKit.framework、NpkCoreImp 与 NpkAIImp 包含同名的
    # TopStepNewPlatformKit.framework，各自必须互斥；默认选择支持 AI 的完整变体。
    s.default_subspecs = [
        'Interface',
        'ToolsAll',
        'ComKit',
        'AIImp',
        'FitAIImp',
        'FitOfflineMaps',
        'FitGPSAccelerate',
        'FwImp',
        'NpkAIImp'
    ]

    # Interface 只发布公共接口，Tools 提供共享工具与厂商运行库，适配器由 AIImp 共用。
    classes_dir = "#{s.name}/Classes"
    interface_dir = "#{classes_dir}/Interface"
    tools_dir = "#{classes_dir}/Tools"
    fit_dir = "#{classes_dir}/FitImp"
    ai_dir = "#{classes_dir}/AIImp"
    adapters_dir = "#{ai_dir}/Adapters"
    magic_dir = "#{tools_dir}/MagicHelper"
    buds_dir = "#{tools_dir}/AIBuds"

    # Interface subspec - contains the public SDK protocols and models.
    s.subspec 'Interface' do |interface|
        framework = "#{interface_dir}/TopStepInterfaceKit.xcframework"
        interface.vendored_frameworks = framework
        interface.preserve_paths = framework
        interface.dependency 'TopStepComKit-Git/ToolsCore'
    end

    # 普通表盘继续使用主库中的 DialFormat 和 PAR。
    s.subspec 'ToolsCore' do |tools|
        tools.vendored_frameworks = [
            "#{tools_dir}/TopStepToolKit.xcframework",
            "#{tools_dir}/PAR/TSParTool.xcframework"
        ]
        tools.dependency 'SSZipArchive'
    end

    # 保留独立 FFmpeg 入口，视频表盘复用这一份运行库。
    s.subspec 'FFmpeg' do |ffmpeg|
        ffmpeg.vendored_frameworks = [
            "#{tools_dir}/FFmpeg/TSavcodec.xcframework",
            "#{tools_dir}/FFmpeg/TSavdevice.xcframework",
            "#{tools_dir}/FFmpeg/TSavfilter.xcframework",
            "#{tools_dir}/FFmpeg/TSavformat.xcframework",
            "#{tools_dir}/FFmpeg/TSavutil.xcframework",
            "#{tools_dir}/FFmpeg/TSswresample.xcframework",
            "#{tools_dir}/FFmpeg/TSswscale.xcframework"
        ]
        ffmpeg.frameworks = %w[Foundation AudioToolbox CoreAudio CoreMedia CoreVideo AVFoundation VideoToolbox Security Accelerate]
        ffmpeg.libraries = 'z', 'bz2', 'iconv'
    end

    s.subspec 'ToolsDialVideo' do |video|
        video.vendored_frameworks = "#{tools_dir}/DialVideo/TopStepDialVideo.xcframework"
        video.frameworks = %w[Foundation UIKit AVFoundation CoreMedia CoreGraphics AudioToolbox CoreImage ImageIO]
        # Fit 按类名查找转码器，需要保留静态插件中的 Objective-C 类。
        video.user_target_xcconfig = { 'OTHER_LDFLAGS' => '$(inherited) -ObjC' }
        video.dependency 'TopStepComKit-Git/ToolsCore'
        video.dependency 'TopStepComKit-Git/FFmpeg'
    end

    # 完整工具入口继续包含视频表盘。
    s.subspec 'ToolsAll' do |tools|
        tools.dependency 'TopStepComKit-Git/ToolsCore'
        tools.dependency 'TopStepComKit-Git/ToolsDialVideo'
    end

    s.subspec 'Tools' do |tools|
        tools.subspec 'Starburst' do |starburst|
            starburst.vendored_frameworks = "#{tools_dir}/Starburst/StarburstSdk.framework"
            starburst.dependency 'AFNetworking', '~> 4.0'
            starburst.dependency 'SocketRocket'
        end
    end

    # ComKit subspec - contains the main interface
    s.subspec 'ComKit' do |comkit|
        comkit.vendored_frameworks = "#{classes_dir}/ComKit/TopStepComKit.xcframework"
        comkit.dependency 'TopStepComKit-Git/Interface'
        comkit.dependency 'TopStepComKit-Git/ToolsCore'
        comkit.preserve_paths = "#{classes_dir}/ComKit/TopStepComKit.xcframework"
    end

    # Fit 始终校验 Core、提交和通知符号，选装离线地图时再校验 OfflineMaps。
    fitcloud_version = '1.3.3-beta.22'
    fitcloud_check = {
        :name => 'Verify FitCloudKit',
        :execution_position => :before_compile,
        :input_files => ['$(PODS_ROOT)/Manifest.lock', '$(PODS_ROOT)/FitCloudKit/FitCloudKit/FitCloudKit.xcframework'],
        :script => <<~SCRIPT
            set -eu
            expected='#{fitcloud_version}'
            commit='da98ef0d546958fb53f8fea718c76eeac33a34cb'
            manifest="$PODS_ROOT/Manifest.lock"
            verify() {
                if [ "$2" != "$3" ]; then
                    echo "error: $1 expected $2, actual ${3:-missing}. Check Podfile and run pod install." >&2
                    exit 1
                fi
            }
            modules='Core'
            if grep -Eq '^  - (TopStepFitKit/OfflineMaps|TopStepComKit-Git/FitOfflineMaps|FitCloudKit/OfflineMaps) ' "$manifest"; then
                modules='Core OfflineMaps'
            fi
            for module in $modules; do
                actual=$(awk -v name="FitCloudKit/$module" '$1 == "-" && $2 == name && $3 != "(=" {
                    gsub(/[():]/, "", $3); print $3; exit
                }' "$manifest")
                verify "FitCloudKit/$module" "$expected" "$actual"
            done
            checkout=$(awk '/^CHECKOUT OPTIONS:/ { section=1; next }
                /^[^ ]/ { section=0 }
                section && /^  [^ ]/ { fit=($1 == "FitCloudKit:") }
                section && fit && $1 == ":commit:" { print $2; exit }' "$manifest")
            verify "FitCloudKit commit" "$commit" "$checkout"
            framework="$PODS_ROOT/FitCloudKit/FitCloudKit/FitCloudKit.xcframework"
            symbol='_FITCLOUDEVENT_WATCHSIDE_ENTERED_DANMAKU_PAGE_NOTIFY'
            for slice in ios-arm64 ios-arm64_x86_64-simulator; do
                binary="$framework/$slice/FitCloudKit.framework/FitCloudKit"
                if ! xcrun nm -gU "$binary" | grep -E "[[:space:]]$symbol$" > /dev/null; then
                    verify "FitCloudKit $slice symbol" "$symbol" "missing"
                fi
            done
        SCRIPT
    }

    # 两种 Fit 主库提供同名 TopStepFitKit，必须二选一。设备升级由 DFU 提供。
    fit_implementation = lambda do |fit, variant|
        frameworks = [
            "#{fit_dir}/#{variant}/TopStepFitKit.xcframework",
            "#{fit_dir}/Base/FitCloudWFKit.xcframework"
        ]
        fit.vendored_frameworks = frameworks
        fit.preserve_paths = frameworks
        fit.resources = "#{fit_dir}/Base/FitCloudWFKit.bundle"
        fit.frameworks = %w[UIKit Foundation CoreBluetooth CoreGraphics Accelerate]
        fit.script_phase = fitcloud_check
        fit.dependency 'TopStepComKit-Git/Interface'
        fit.dependency 'TopStepComKit-Git/ToolsCore'
        fit.dependency 'FitCloudKit', '= ' + fitcloud_version
        fit.dependency 'FitCloudDFUKit'
        fit.dependency 'FitCloudNWFKit'
    end

    # 纯 Fit 入口保留离线地图、GPS 星历加速和视频表盘。
    s.subspec 'FitCoreImp' do |fitcore|
        fit_implementation.call(fitcore, 'Core')
        fitcore.dependency 'TopStepComKit-Git/FitOfflineMaps'
        fitcore.dependency 'TopStepComKit-Git/FitGPSAccelerate'
        fitcore.dependency 'TopStepComKit-Git/ToolsDialVideo'
    end

    # Fit AI 设备桥接需搭配一个 AIKit 实现。地图、星历加速和视频表盘可独立选装。
    s.subspec 'FitAIImp' do |fitai|
        fit_implementation.call(fitai, 'AI')
    end

    # Fit 通过协议名查找实现类，宿主链接时必须保留静态插件的 Objective-C 类。
    s.subspec 'FitOfflineMaps' do |maps|
        maps.vendored_frameworks = "#{fit_dir}/OfflineMaps/TopStepFitOfflineMaps.xcframework"
        maps.dependency 'FitCloudKit/OfflineMaps', '= ' + fitcloud_version
        maps.user_target_xcconfig = { 'OTHER_LDFLAGS' => '$(inherited) -ObjC' }
    end

    s.subspec 'FitGPSAccelerate' do |gps|
        gps.vendored_frameworks = [
            "#{fit_dir}/GPSAccelerate/TopStepFitGPSAccelerate.xcframework",
            "#{fit_dir}/Base/FitCloudGPSAccelerate.xcframework",
            "#{fit_dir}/Base/FitCloudOTAGenKit.xcframework",
            "#{fit_dir}/Base/LogMate.xcframework"
        ]
        gps.frameworks = 'CoreLocation'
        gps.dependency 'FitCloudKit', '= ' + fitcloud_version
        gps.dependency 'FitCloudDFUKit'
        gps.dependency 'ReactiveObjC'
        gps.dependency 'MJExtension'
        gps.user_target_xcconfig = { 'OTHER_LDFLAGS' => '$(inherited) -ObjC' }
    end

    # Tools 的父入口仍只包含 Starburst。新工具与它平级，避免旧项目自动选中所有叶子。
    s.subspec 'ToolsMagicHelper' do |magic|
        magic.vendored_frameworks = [
            "#{magic_dir}/MagicHelper.framework",
            "#{magic_dir}/MicrosoftCognitiveServicesSpeech.xcframework"
        ]
        # Swift 导入只需要模块声明。Dscrow、QPlay、ONNX 和 VAD 模型均已在动态库中。
        magic.preserve_paths = "#{magic_dir}/onnxruntime_objc.framework"
        magic.dependency 'SocketRocket', '~> 0.7.1'
        magic.frameworks = %w[Foundation UIKit AVFoundation AudioToolbox CoreMedia CFNetwork Security SystemConfiguration QuartzCore]
        magic.libraries = 'c++'
    end

    # AIKit 各变体与可独立安装的工具共用一套依赖。
    s.subspec 'AIBuds' do |modules|
        frameworks = "#{buds_dir}/Frameworks"
        dependencies = "#{buds_dir}/Dependencies"
        modules.user_target_xcconfig = {
            'ALWAYS_EMBED_SWIFT_STANDARD_LIBRARIES' => 'YES',
            'LIBRARY_SEARCH_PATHS' => '$(inherited) "${TOOLCHAIN_DIR}/usr/lib/swift/${PLATFORM_NAME}" /usr/lib/swift'
        }

        modules.subspec 'Log' do |log|
            log.vendored_frameworks = "#{frameworks}/Base/AIBudsLog.xcframework"
            log.dependency 'zipzap'
        end

        modules.subspec 'Core' do |core|
            core.dependency 'TopStepComKit-Git/AIBuds/Log'
            core.vendored_frameworks = [
                "#{frameworks}/Base/AIBuds.xcframework",
                "#{frameworks}/Base/AIBudsFoundation.xcframework"
            ]
            core.frameworks = %w[Foundation CoreBluetooth CoreGraphics]
        end

        modules.subspec 'Audio' do |audio|
            audio.dependency 'TopStepComKit-Git/AIBuds/Core'
            audio.vendored_frameworks = [
                "#{frameworks}/AI/AIBudsAudio.xcframework",
                "#{dependencies}/Audio/ten_vad.framework"
            ]
            audio.resources = "#{frameworks}/AI/AIBudsAudio.bundle"
            audio.frameworks = %w[AVFoundation CoreAudio CoreMedia Accelerate]
        end

        modules.subspec 'AI' do |ai|
            ai.dependency 'TopStepComKit-Git/AIBuds/Audio'
            ai.dependency 'WCDB.swift', '2.1.16'
            ai.vendored_frameworks = [
                "#{frameworks}/AI/AIBudsAIFoundation.xcframework",
                "#{frameworks}/AI/AIBudsAI.xcframework"
            ]
            ai.frameworks = %w[AVFoundation UIKit CoreLocation]
        end

        modules.subspec 'XLFacility' do |facility|
            facility.dependency 'TopStepComKit-Git/AIBuds/Log'
            facility.dependency 'iOSLogBrowserSDK'
            facility.vendored_frameworks = "#{frameworks}/Base/AIBudsXLFacility.xcframework"
            facility.user_target_xcconfig = { 'OTHER_LDFLAGS' => '$(inherited) -ObjC' }
        end

        modules.subspec 'Dashboard' do |dashboard|
            dashboard.dependency 'TopStepComKit-Git/AIBuds/AI'
            dashboard.dependency 'TopStepComKit-Git/AIBuds/XLFacility'
            dashboard.dependency 'GCDWebServer'
            dashboard.dependency 'YYWebImage'
            dashboard.vendored_frameworks = "#{frameworks}/Extensions/AIBudsAIDashboard.xcframework"
            dashboard.resources = "#{frameworks}/Extensions/AIBudsAIDashboard.bundle"
        end

        modules.subspec 'CrashReporter' do |crash|
            crash.dependency 'TopStepComKit-Git/AIBuds/Log'
            crash.vendored_frameworks = "#{frameworks}/Extensions/AIBudsCrashReporter.xcframework"
        end

        modules.subspec 'VoiceAssistant' do |assistant|
            assistant.dependency 'TopStepComKit-Git/AIBuds/Core'
            assistant.dependency 'AFNetworking', '~> 4.0'
            assistant.vendored_frameworks = [
                "#{frameworks}/Extensions/AIBudsVoiceAssistant.xcframework",
                "#{dependencies}/Security/openssl.framework",
                "#{dependencies}/Security/MZEncryptSDK.framework"
            ]
        end

        modules.subspec 'LiveStream' do |stream|
            stream.dependency 'TopStepComKit-Git/AIBuds/Log'
            libraries = %w[libavcodec libavdevice libavfilter libavformat libavutil libswresample libswscale]
            stream.vendored_frameworks = ["#{frameworks}/Extensions/AIBudsLiveStream.xcframework"] +
                libraries.map { |name| "#{dependencies}/FFmpeg/#{name}.xcframework" }
            stream.libraries = 'z', 'bz2', 'iconv'
            stream.resources = "#{frameworks}/Extensions/AIBudsLiveStream.bundle"
            stream.frameworks = %w[Foundation CoreAudio CoreMedia AVFoundation UIKit QuartzCore Metal
                                   CoreVideo CoreGraphics CoreMotion Accelerate VideoToolbox]
        end
    end

    # 双厂商和单厂商入口共用各自的适配器。运行库仍走原有工具入口。
    s.subspec 'AIAdapters' do |adapters|
        adapters.subspec 'Codec' do |codec|
            codec.dependency 'TopStepComKit-Git/AIBuds/AI'
            codec.dependency 'libogg', '1.3.5'
            codec.dependency 'libopus', '1.1'
            codec.vendored_frameworks = "#{buds_dir}/Dependencies/Audio/TSLAME.xcframework"
        end

        adapters.subspec 'StarBurst' do |star|
            star.dependency 'TopStepComKit-Git/AIAdapters/Codec'
            star.dependency 'TopStepComKit-Git/Tools/Starburst'
            adapter = "#{adapters_dir}/AIBudsStarBurst.xcframework"
            star.vendored_frameworks = adapter
            star.resources = "#{adapter}/ios-arm64/AIBudsStarBurst.framework/StarburstVadAssets.bundle"
        end

        adapters.subspec 'MagicHelper' do |magic|
            magic.dependency 'TopStepComKit-Git/AIAdapters/Codec'
            magic.dependency 'TopStepComKit-Git/ToolsMagicHelper'
            magic.dependency 'AFNetworking', '~> 4.0'
            magic.vendored_frameworks = "#{adapters_dir}/AIBudsMagicHelper.xcframework"
        end
    end

    # 保留旧路径，避免在别名中重复声明框架和资源。
    s.subspec 'AIBudsModules' do |legacy|
        legacy.subspec('Log') { |item| item.dependency 'TopStepComKit-Git/AIBuds/Log' }
        legacy.subspec('Core') { |item| item.dependency 'TopStepComKit-Git/AIBuds/Core' }
        legacy.subspec('Audio') { |item| item.dependency 'TopStepComKit-Git/AIBuds/Audio' }
        legacy.subspec('AI') { |item| item.dependency 'TopStepComKit-Git/AIBuds/AI' }
        legacy.subspec('XLFacility') { |item| item.dependency 'TopStepComKit-Git/AIBuds/XLFacility' }
        legacy.subspec('Dashboard') { |item| item.dependency 'TopStepComKit-Git/AIBuds/Dashboard' }
        legacy.subspec('CrashReporter') { |item| item.dependency 'TopStepComKit-Git/AIBuds/CrashReporter' }
        legacy.subspec('VoiceAssistant') { |item| item.dependency 'TopStepComKit-Git/AIBuds/VoiceAssistant' }
        legacy.subspec('LiveStream') { |item| item.dependency 'TopStepComKit-Git/AIBuds/LiveStream' }
        legacy.subspec('Codec') { |item| item.dependency 'TopStepComKit-Git/AIAdapters/Codec' }
        legacy.subspec('StarBurst') { |item| item.dependency 'TopStepComKit-Git/AIAdapters/StarBurst' }
        legacy.subspec('MagicHelper') { |item| item.dependency 'TopStepComKit-Git/AIAdapters/MagicHelper' }
    end

    # 三个入口提供同名 TopStepAIKit，只能选一个。根 Pod 与 NpkAIImp 仍使用双厂商入口。
    ai_implementation = lambda do |ai, directory|
        ai.vendored_frameworks = "#{directory}/TopStepAIKit.xcframework"
        ai.frameworks = %w[Foundation CoreBluetooth CoreGraphics CoreAudio CoreMedia AVFoundation UIKit
                           QuartzCore Metal CoreVideo CoreMotion Accelerate VideoToolbox CoreLocation Network]
        ai.dependency 'TopStepComKit-Git/Interface'
        ai.dependency 'TopStepComKit-Git/ToolsCore'
    end

    s.subspec 'AIImp' do |ai|
        ai_implementation.call(ai, "#{ai_dir}/Full")
        ai.dependency 'TopStepComKit-Git/AIAdapters/StarBurst'
        ai.dependency 'TopStepComKit-Git/AIAdapters/MagicHelper'
        ai.dependency 'TopStepComKit-Git/AIBuds/Dashboard'
        ai.dependency 'TopStepComKit-Git/AIBuds/CrashReporter'
        ai.dependency 'TopStepComKit-Git/AIBuds/VoiceAssistant'
        ai.dependency 'TopStepComKit-Git/AIBuds/XLFacility'
    end

    s.subspec 'AIImpStarBurst' do |ai|
        ai_implementation.call(ai, "#{ai_dir}/StarBurst")
        ai.dependency 'TopStepComKit-Git/AIAdapters/StarBurst'
    end

    s.subspec 'AIImpMagicHelper' do |ai|
        ai_implementation.call(ai, "#{ai_dir}/MagicHelper")
        ai.dependency 'TopStepComKit-Git/AIAdapters/MagicHelper'
    end

    # FwImp subspec
    #
    # @note
    # EN: FwImp only supports arm64 (real device), does NOT support simulator (x86_64/arm64-simulator).
    # CN: FwImp仅支持arm64真机，不支持模拟器（x86_64/arm64-simulator）。
    s.subspec 'FwImp' do |fwimp|
        fwimp.vendored_frameworks = [
            "#{classes_dir}/FwImp/TopStepPersimwearKit.xcframework",
            "#{classes_dir}/FwImp/persimwearSDK.framework"
        ]
        fwimp.preserve_paths = [
            "#{classes_dir}/FwImp/TopStepPersimwearKit.xcframework",
            "#{classes_dir}/FwImp/persimwearSDK.framework",
            "#{classes_dir}/FwImp/WearApi.bundle"
        ]
        fwimp.resources = [
            "#{classes_dir}/FwImp/WearApi.bundle"
        ]
        fwimp.frameworks = ['Foundation', 'UIKit']
        fwimp.libraries = ['z', 'bz2', 'sqlite3']

        fwimp.dependency 'TopStepComKit-Git/Interface'
        fwimp.dependency 'TopStepComKit-Git/ToolsCore'
        fwimp.dependency 'ReactiveObjC'
    end


    # NpkImp/Base 共用本地二进制：BleMeta 协议底座 + 表盘视频编码/压缩库。
    # TopStepNewPlatformKit.xcframework 按 Core / AI 两个变体分别位于 NpkImp/Core 与 NpkImp/AI。
    npk_base_frameworks = [
        "#{classes_dir}/NpkImp/Base/TopStepBleMetaKit.xcframework",
        "#{classes_dir}/NpkImp/Base/h264encoder.framework"
    ]
    npk_base_libraries = [
        "#{classes_dir}/NpkImp/Base/libTscCompressor.a"
    ]

    # NpkCoreImp subspec - Core 变体 + NpkImp/Base 共用二进制。
    # 不可与 NpkAIImp 同时安装：两者都提供 TopStepNewPlatformKit.framework。
    s.subspec 'NpkCoreImp' do |npkcore|
        npkcore.vendored_frameworks = npk_base_frameworks + [
            "#{classes_dir}/NpkImp/Core/TopStepNewPlatformKit.xcframework"
        ]
        npkcore.vendored_libraries = npk_base_libraries
        npkcore.preserve_paths = npk_base_frameworks + npk_base_libraries + [
            "#{classes_dir}/NpkImp/Core/TopStepNewPlatformKit.xcframework"
        ]
        npkcore.frameworks = ['Foundation', 'UIKit']

        npkcore.dependency 'TopStepComKit-Git/Interface'
        npkcore.dependency 'TopStepComKit-Git/ToolsDialVideo'
        npkcore.dependency 'Protobuf'
    end

    # NpkAIImp subspec - AI 变体（Core + NPK AI DeviceBridge）+ NpkImp/Base 共用二进制，依赖 AIImp。
    # 不可与 NpkCoreImp 同时安装：两者都提供 TopStepNewPlatformKit.framework。
    s.subspec 'NpkAIImp' do |npkai|
        npkai.ios.deployment_target = '15.0'
        npkai.vendored_frameworks = npk_base_frameworks + [
            "#{classes_dir}/NpkImp/AI/TopStepNewPlatformKit.xcframework"
        ]
        npkai.vendored_libraries = npk_base_libraries
        npkai.preserve_paths = npk_base_frameworks + npk_base_libraries + [
            "#{classes_dir}/NpkImp/AI/TopStepNewPlatformKit.xcframework"
        ]
        npkai.frameworks = ['Foundation', 'UIKit']

        npkai.dependency 'TopStepComKit-Git/Interface'
        npkai.dependency 'TopStepComKit-Git/ToolsDialVideo'
        npkai.dependency 'TopStepComKit-Git/AIImp'
        npkai.dependency 'Protobuf'
    end

    # NpkImp subspec - 向后兼容别名（已弃用）。
    # 历史上 NpkImp 只发布 Core 实现，这里映射到 NpkCoreImp；需要 AI 请显式改用 NpkAIImp。
    s.subspec 'NpkImp' do |npkimp|
        npkimp.dependency 'TopStepComKit-Git/NpkCoreImp'
    end

end
