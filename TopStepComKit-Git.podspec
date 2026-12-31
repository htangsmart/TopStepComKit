#
# Be sure to run `pod lib lint TopStepComKit-Git.podspec' to ensure this is a
# valid spec before submitting.
#
# Any lines starting with a # are optional, but their use is encouraged
# To learn more about a Podspec see https://guides.cocoapods.org/syntax/podspec.html
#

Pod::Spec.new do |s|
    s.name             = 'TopStepComKit-Git'
    s.version          = '1.0.0-40'
    s.summary          = 'TopStepComKit SDK for iOS development'
    
    # This description is used to generate tags and improve search results.
    #   * Think: What does it do? Why did you write it? What is the focus?
    #   * Try to keep it short, snappy and to the point.
    #   * Write the description between the DESC delimiters below.
    #   * Finally, don't worry about the indent, CocoaPods strips it!
    
    s.description      = <<-DESC
    TopStep SDK provides a comprehensive set of tools and interfaces for iOS development.
    It includes multiple modules that can be used independently based on your needs.
    DESC
    
    s.homepage         = 'https://github.com/htangsmart/TopStepComKit'
    # s.screenshots     = 'www.example.com/screenshots_1', 'www.example.com/screenshots_2'
    s.license          = { :type => 'MIT', :file => 'LICENSE' }
    s.author           = { 'rd@hetangsmart.com' => 'tengzhang@topstep-tech.com' }
    s.source           = { :git => 'https://github.com/htangsmart/TopStepComKit.git', :tag => s.version.to_s }
    # s.social_media_url = 'https://twitter.com/<TWITTER_USERNAME>'
    
    s.ios.deployment_target = '15.0'
    s.swift_versions = ['5.0']
    
    # 基础配置
    device_only_architectures = {
        'VALID_ARCHS' => 'arm64',
        'EXCLUDED_ARCHS[sdk=iphonesimulator*]' => 'arm64 x86_64'
    }
    s.pod_target_xcconfig = {
        'BUILD_LIBRARY_FOR_DISTRIBUTION' => 'YES',
        'HEADER_SEARCH_PATHS' => '$(inherited) ${PODS_ROOT}/TopStepComKit-Git/TopStepComKit-Git/Classes/**',
        'OTHER_LDFLAGS' => '$(inherited) -ObjC',
        'ONLY_ACTIVE_ARCH' => 'NO',
        'SWIFT_OPTIMIZATION_LEVEL' => '-Onone'
    }
    
    # 添加静态库支持
    s.static_framework = true
    
    # Buds 按需安装。FitCoreImp 与 FitAIImp 包含同名的
    # TopStepFitKit.framework、NpkCoreImp 与 NpkAIImp 包含同名的
    # TopStepNewPlatformKit.framework，各自必须互斥；默认选择支持 AI 的完整变体。
    s.default_subspecs = [
    'Interface',
    'ToolsAll',
    'ComKit',
    'FitAIImp',
    'FwImp',
    'NpkAIImp'
    ]
    
    # Interface subspec - contains the public SDK protocols and models.
    s.subspec 'Interface' do |interface|
        interface.vendored_frameworks =
        'TopStepComKit-Git/Classes/Foundation/TopStepInterfaceKit.xcframework'
        interface.preserve_paths =
        'TopStepComKit-Git/Classes/Foundation/TopStepInterfaceKit.xcframework'
    end
    
    # ToolKit 二进制包含 DialFormat 和 DialVideo，需要 PAR 和 FFmpeg。
    s.subspec 'ToolsCore' do |tools|
        tools.vendored_frameworks = 'TopStepComKit-Git/Classes/Foundation/TopStepToolKit.xcframework'
        tools.preserve_paths = 'TopStepComKit-Git/Classes/Foundation/TopStepToolKit.xcframework'
        tools.dependency 'SSZipArchive'
        tools.dependency 'TopStepComKit-Git/FFmpeg'
        tools.dependency 'TopStepComKit-Git/PAR'
    end
    
    s.subspec 'FFmpeg' do |ffmpeg|
        ffmpeg.vendored_frameworks = [
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSavcodec.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSavdevice.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSavfilter.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSavformat.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSavutil.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSswresample.xcframework',
        'TopStepComKit-Git/Classes/Foundation/FFmpeg/TSswscale.xcframework'
        ]
    end
    
    s.subspec 'PAR' do |par|
        par.vendored_frameworks = 'TopStepComKit-Git/Classes/Foundation/PAR/TSParTool.xcframework'
    end
    
    # 完整工具入口，包含可选的 MagicHelper 运行库。
    s.subspec 'ToolsAll' do |tools|
        tools.dependency 'TopStepComKit-Git/ToolsCore'
        tools.dependency 'TopStepComKit-Git/FFmpeg'
        tools.dependency 'TopStepComKit-Git/PAR'
        tools.dependency 'TopStepComKit-Git/MagicHelper'
    end
    
    s.subspec 'MagicHelper' do |magic|
        magic.vendored_frameworks = [
        'TopStepComKit-Git/Classes/Foundation/MagicHelper/MagicHelper.xcframework',
        'TopStepComKit-Git/Classes/Foundation/MagicHelper/MicrosoftCognitiveServicesSpeech.xcframework'
        ]
        magic.dependency 'SocketRocket', '0.7.1'
    end
    
    # ComKit subspec - contains the main interface
    s.subspec 'ComKit' do |comkit|
        comkit.vendored_frameworks = 'TopStepComKit-Git/Classes/ComKit/TopStepComKit.xcframework'
        comkit.dependency 'TopStepComKit-Git/Interface'
        comkit.dependency 'TopStepComKit-Git/ToolsCore'
        comkit.preserve_paths = 'TopStepComKit-Git/Classes/ComKit/TopStepComKit.xcframework'
    end
    
    # FitImp/Base 共用本地二进制。
    # FitCloud 系列与 RTK 系列全部以 xcframework 交付，不再通过 CocoaPods 引入同名 Pod。
    # FitCloudWFKit 通过 ToolsCore 复用提供同一 ParTool 类的 TSParTool。
    fit_base_frameworks = [
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudDFUKit.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudGPSAccelerate.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudKit.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudNWFKit.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudOTAGenKit.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudWFKit.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/LogMate.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/RTKLEFoundation.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/RTKLocalPlaybackSDK.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/RTKOTASDK.xcframework'
    ]
    fit_base_resources = [
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudDFUKit.bundle',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudKit.bundle',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudNWFKit.bundle',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudWFKit.bundle'
    ]
    # 两个 TopStepFitKit 变体均已静态链接 NetSockets 和 OfflineMaps。
    fit_base_paths = fit_base_frameworks + fit_base_resources + [
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudNetSockets.xcframework',
    'TopStepComKit-Git/Classes/FitImp/Base/FitCloudOfflineMaps.xcframework'
    ]
    
    # FitCoreImp subspec - Core 变体 + FitImp/Base 共用二进制。
    s.subspec 'FitCoreImp' do |fitcore|
        fitcore.pod_target_xcconfig = device_only_architectures
        fitcore.vendored_frameworks = fit_base_frameworks + [
        'TopStepComKit-Git/Classes/FitImp/Core/TopStepFitKit.xcframework'
        ]
        fitcore.preserve_paths = fit_base_paths + [
        'TopStepComKit-Git/Classes/FitImp/Core/TopStepFitKit.xcframework'
        ]
        fitcore.resources = fit_base_resources
        fitcore.frameworks = ['UIKit', 'Foundation', 'CoreBluetooth', 'CoreGraphics','Accelerate']
        
        fitcore.dependency 'TopStepComKit-Git/Interface'
        fitcore.dependency 'TopStepComKit-Git/ToolsCore'
        # 原先由 FitCloudDFUKit / FitCloudNWFKit 这两个 Pod 间接带入，
        # 改为本地 xcframework 后必须显式声明。
        fitcore.dependency 'iOSDFULibrary', '~> 4.13.0'
        fitcore.dependency 'zipzap', '~> 8.1.1'
        fitcore.dependency 'ReactiveObjC'
        fitcore.dependency 'MJExtension'
    end
    
    # FitAIImp subspec - AI 变体 + FitImp/Base 共用二进制。
    # 不可与 FitCoreImp 同时安装：两者都提供 TopStepFitKit.framework。
    s.subspec 'FitAIImp' do |fitai|
        fitai.pod_target_xcconfig = device_only_architectures
        fitai.ios.deployment_target = '15.0'
        fitai.vendored_frameworks = fit_base_frameworks + [
        'TopStepComKit-Git/Classes/FitImp/AI/TopStepFitKit.xcframework'
        ]
        fitai.preserve_paths = fit_base_paths + [
        'TopStepComKit-Git/Classes/FitImp/AI/TopStepFitKit.xcframework'
        ]
        fitai.resources = fit_base_resources
        fitai.frameworks = ['UIKit', 'Foundation', 'CoreBluetooth', 'CoreGraphics','Accelerate']
        
        fitai.dependency 'TopStepComKit-Git/Interface'
        fitai.dependency 'TopStepComKit-Git/ToolsCore'
        fitai.dependency 'TopStepComKit-Git/AIImp'
        fitai.dependency 'iOSDFULibrary', '~> 4.13.0'
        fitai.dependency 'zipzap', '~> 8.1.1'
        fitai.dependency 'ReactiveObjC'
        fitai.dependency 'MJExtension'
    end
    
    # 三个可选平台共享社交消息插件和本地化资源，宿主仍可任选 FitCoreImp 或 FitAIImp。
    s.subspec 'FitChatCore' do |chat|
        chat.vendored_frameworks = 'TopStepComKit-Git/Classes/FitImp/Base/WhatsApp/FitCloudSocialMessaging.xcframework'
        chat.resources = 'TopStepComKit-Git/Classes/FitImp/Base/WhatsApp/FitCloudSocialMessaging.bundle'
        chat.user_target_xcconfig = { 'OTHER_LDFLAGS' => '$(inherited) -ObjC' }
    end

    # WhatsApp 和 MAX 共用同一静态运行库，同时选装时只链接一次。
    s.subspec 'FitWhatsappcore' do |runtime|
        runtime.vendored_frameworks = 'TopStepComKit-Git/Classes/FitImp/Base/WhatsApp/Whatsappcore.xcframework'
        runtime.libraries = 'resolv', 'c++'
    end

    s.subspec 'FitWhatsApp' do |whatsapp|
        whatsapp.dependency 'TopStepComKit-Git/FitChatCore'
        whatsapp.dependency 'TopStepComKit-Git/FitWhatsappcore'
    end

    s.subspec 'FitMAX' do |max|
        max.dependency 'TopStepComKit-Git/FitChatCore'
        max.dependency 'TopStepComKit-Git/FitWhatsappcore'
    end
    
    s.subspec 'FitTelegram' do |telegram|
        telegram.dependency 'TopStepComKit-Git/FitChatCore'
        telegram.vendored_frameworks = 'TopStepComKit-Git/Classes/FitImp/Base/WhatsApp/TdJson.xcframework'
    end
    
    # 耳机设备和 AI 服务共用一份 AIBuds 动态运行库。
    s.subspec 'AIBudsCore' do |core|
        core.vendored_frameworks = [
        'TopStepComKit-Git/Classes/Foundation/AIBudsCore/AIBuds.xcframework',
        'TopStepComKit-Git/Classes/Foundation/AIBudsCore/AIBudsFoundation.xcframework',
        'TopStepComKit-Git/Classes/Foundation/AIBudsCore/AIBudsLog.xcframework'
        ]
        core.dependency 'zipzap'
    end
    
    # 两个变体均提供 TopStepBudsKit.framework，按需选择其中一个。
    { 'BudsImp' => 'Core', 'BudsAIImp' => 'AI' }.each do |name, variant|
        s.subspec name do |buds|
            buds.vendored_frameworks = [
            "TopStepComKit-Git/Classes/BudsImp/#{variant}/TopStepBudsKit.xcframework",
            'TopStepComKit-Git/Classes/BudsImp/Base/*.xcframework'
            ]
            buds.frameworks = ['Foundation', 'CoreBluetooth', 'CoreGraphics', 'UIKit', 'AVFoundation']
            buds.dependency 'TopStepComKit-Git/Interface'
            buds.dependency 'TopStepComKit-Git/ToolsCore'
            buds.dependency 'TopStepComKit-Git/AIBudsCore'
            buds.dependency 'TopStepComKit-Git/AIImp' if variant == 'AI'
            buds.dependency 'GCDWebServer'
            buds.dependency 'libopus', '1.1'
        end
    end
    
    # AIImp 同时提供 AIBuds 和 AIWoQi，共用一份动态 TSLAME。
    s.subspec 'AIImp' do |ai|
        ai.pod_target_xcconfig = device_only_architectures
        ai.ios.deployment_target = '15.0'
        ai.vendored_frameworks = [
        'TopStepComKit-Git/Classes/AIImp/TopStepAIKit.xcframework',
        'TopStepComKit-Git/Classes/AIImp/WQAITranslateSDK.xcframework',
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Dependencies/Audio/ten_vad.framework',
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Dependencies/Audio/TSLAME.xcframework',
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Dependencies/AI/StarburstSdk.framework'
        ]
        ai.preserve_paths = 'TopStepComKit-Git/Classes/AIImp/*.framework'
        
        ai.frameworks = [
        'Foundation', 'CoreBluetooth', 'CoreGraphics', 'CoreAudio', 'CoreMedia',
        'AVFoundation', 'UIKit', 'QuartzCore', 'Metal', 'CoreVideo', 'CoreMotion',
        'Accelerate', 'VideoToolbox', 'AudioToolbox'
        ]
        ai.libraries = 'z'
        
        ai.resources = [
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Frameworks/AI/AIBudsAudio.bundle',
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Frameworks/Extensions/AIBudsAIDashboard.bundle',
        'TopStepComKit-Git/Classes/AIImp/Providers/AIBuds/Dependencies/Log/iOSLogBrowserSDK.bundle'
        ]
        
        ai.dependency 'TopStepComKit-Git/Interface'
        ai.dependency 'TopStepComKit-Git/ToolsCore'
        ai.dependency 'TopStepComKit-Git/AIBudsCore'
        ai.dependency 'zipzap'
        ai.dependency 'SocketRocket'
        ai.dependency 'AFNetworking', '~> 4.0'
        ai.dependency 'WCDB.swift', '2.1.16'
        ai.dependency 'libogg', '1.3.5'
        ai.dependency 'libopus', '1.1'
        ai.dependency 'GCDWebServer'
        ai.dependency 'YYWebImage'
    end
    
    # FwImp subspec
    #
    # @note
    # EN: FwImp only supports arm64 (real device), does NOT support simulator (x86_64/arm64-simulator).
    # CN: FwImp仅支持arm64真机，不支持模拟器（x86_64/arm64-simulator）。
    s.subspec 'FwImp' do |fwimp|
        fwimp.pod_target_xcconfig = device_only_architectures
        fwimp.vendored_frameworks = [
        'TopStepComKit-Git/Classes/FwImp/TopStepPersimwearKit.xcframework',
        'TopStepComKit-Git/Classes/FwImp/persimwearSDK.framework'
        ]
        fwimp.preserve_paths = [
        'TopStepComKit-Git/Classes/FwImp/TopStepPersimwearKit.xcframework',
        'TopStepComKit-Git/Classes/FwImp/persimwearSDK.framework',
        'TopStepComKit-Git/Classes/FwImp/WearApi.bundle'
        ]
        fwimp.resources = [
        'TopStepComKit-Git/Classes/FwImp/WearApi.bundle'
        ]
        fwimp.frameworks = ['Foundation', 'UIKit']
        fwimp.libraries = ['z', 'bz2', 'sqlite3']
        
        fwimp.dependency 'TopStepComKit-Git/Interface'
        fwimp.dependency 'TopStepComKit-Git/ToolsCore'
        
    end
    
    
    # NpkImp/Base 共用本地二进制：BleMeta 协议底座 + 表盘视频编码/压缩库（与 FitImp/Base 同构）。
    # TopStepNewPlatformKit.xcframework 按 Core / AI 两个变体分别位于 NpkImp/Core 与 NpkImp/AI。
    npk_base_frameworks = [
    'TopStepComKit-Git/Classes/NpkImp/Base/TopStepBleMetaKit.xcframework',
    'TopStepComKit-Git/Classes/NpkImp/Base/h264encoder.framework'
    ]
    npk_base_libraries = [
    'TopStepComKit-Git/Classes/NpkImp/Base/libTscCompressor.a'
    ]
    
    # NpkCoreImp subspec - Core 变体 + NpkImp/Base 共用二进制。
    # 不可与 NpkAIImp 同时安装：两者都提供 TopStepNewPlatformKit.framework。
    s.subspec 'NpkCoreImp' do |npkcore|
        npkcore.pod_target_xcconfig = device_only_architectures
        npkcore.vendored_frameworks = npk_base_frameworks + [
        'TopStepComKit-Git/Classes/NpkImp/Core/TopStepNewPlatformKit.xcframework'
        ]
        npkcore.vendored_libraries = npk_base_libraries
        npkcore.preserve_paths = npk_base_frameworks + npk_base_libraries + [
        'TopStepComKit-Git/Classes/NpkImp/Core/TopStepNewPlatformKit.xcframework'
        ]
        npkcore.frameworks = ['Foundation', 'UIKit']
        
        npkcore.dependency 'TopStepComKit-Git/Interface'
        npkcore.dependency 'TopStepComKit-Git/ToolsCore'
        npkcore.dependency 'Protobuf', '>= 3.25.0'
    end
    
    # NpkAIImp subspec - AI 变体（Core + NPK AI DeviceBridge）+ NpkImp/Base 共用二进制，依赖 AIImp。
    # 不可与 NpkCoreImp 同时安装：两者都提供 TopStepNewPlatformKit.framework。
    s.subspec 'NpkAIImp' do |npkai|
        npkai.pod_target_xcconfig = device_only_architectures
        npkai.ios.deployment_target = '15.0'
        npkai.vendored_frameworks = npk_base_frameworks + [
        'TopStepComKit-Git/Classes/NpkImp/AI/TopStepNewPlatformKit.xcframework'
        ]
        npkai.vendored_libraries = npk_base_libraries
        npkai.preserve_paths = npk_base_frameworks + npk_base_libraries + [
        'TopStepComKit-Git/Classes/NpkImp/AI/TopStepNewPlatformKit.xcframework'
        ]
        npkai.frameworks = ['Foundation', 'UIKit']
        
        npkai.dependency 'TopStepComKit-Git/Interface'
        npkai.dependency 'TopStepComKit-Git/ToolsCore'
        npkai.dependency 'TopStepComKit-Git/AIImp'
        npkai.dependency 'Protobuf', '>= 3.25.0'
    end
    
    # NpkImp subspec - 向后兼容别名（已弃用）。
    # 历史上 NpkImp 只发布 Core 实现，这里映射到 NpkCoreImp；需要 AI 请显式改用 NpkAIImp。
    s.subspec 'NpkImp' do |npkimp|
        npkimp.dependency 'TopStepComKit-Git/NpkCoreImp'
    end
    
end
