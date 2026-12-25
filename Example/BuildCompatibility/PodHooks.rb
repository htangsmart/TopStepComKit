# frozen_string_literal: true

# Example 的构建兼容配置。SDK 模块在 Podfile 中选择。
module TopStepPodHooks
  APP_BUNDLES = %w[AIBudsAudio.bundle AIBudsAIDashboard.bundle].freeze
  FIT_HEADER = '$(PODS_ROOT)/../BuildCompatibility/TSDialTime+TopStepFitKitCompatibility.h'
  MIN_IOS = Gem::Version.new('15.0')

  # 预编译框架通过 @rpath 加载依赖。WCDB 单独链接 SQLCipher，App 继续使用系统 SQLite。
  def self.configure_linkage(installer, use_source, sdk_subspecs)
    dynamic = %w[AFNetworking SocketRocket SSZipArchive zipzap WCDB.swift WCDBOptimizedSQLCipher]
    dynamic << 'TopStepToolKit' if use_source
    dynamic << 'Protobuf' if use_source || sdk_subspecs.any? { |name| name.start_with?('Npk') }
    dynamic << 'ReactiveObjC' if sdk_subspecs.include?('FwImp')

    installer.pod_targets.each do |pod|
      next unless dynamic.include?(pod.name)

      def pod.static_framework?; false; end
      def pod.build_type; Pod::BuildType.dynamic_framework; end
    end
  end

  # VAD 和 Dashboard 从 Bundle.main 读取资源，由 App 复制动态工具库的这两个 bundle。
  def self.copy_app_bundles(installer)
    installer.aggregate_targets.each do |aggregate|
      toolkit = aggregate.pod_targets.find { |pod| pod.name == 'TopStepToolKit' }
      next unless toolkit&.build_as_dynamic_framework?

      bundles = toolkit.resource_paths.values.flatten.select { |path| APP_BUNDLES.include?(File.basename(path)) }
      next if bundles.empty?

      aggregate.resource_paths_by_config.each do |config, paths|
        next unless aggregate.pod_targets_for_build_configuration(config).include?(toolkit)

        paths.concat(bundles - paths)
      end
    end
  end

  def self.configure_build(installer)
    patch_afnetworking(installer.sandbox.root)

    installer.pods_project.targets.each do |target|
      if target.name == 'TopStepToolKit'
        phase = target.resources_build_phase
        phase.files_references.each do |ref|
          phase.remove_file_reference(ref) if APP_BUNDLES.include?(ref.display_name)
        end
      end

      target.build_configurations.each do |config|
        settings = config.build_settings
        current = settings['IPHONEOS_DEPLOYMENT_TARGET']
        if current.nil? || Gem::Version.new(current) < MIN_IOS
          settings['IPHONEOS_DEPLOYMENT_TARGET'] = MIN_IOS.to_s
        end

        case target.name
        when 'WCDB.swift'
          # AIBudsAI 依赖稳定的 Swift ABI。
          settings['BUILD_LIBRARY_FOR_DISTRIBUTION'] = 'YES'
        when 'TopStepFitKit'
          # 仅源码 FitKit 需要 TSDialTime 内部属性的可写声明。
          flags = Array(settings['OTHER_CFLAGS'] || '$(inherited)')
          settings['OTHER_CFLAGS'] = flags + ['-include', FIT_HEADER]
        when 'libopus'
          # 明确使用 celt/arch.h，避免匹配到 SpeexDSP 的同名头。
          settings['USE_HEADERMAP'] = 'NO'
          paths = settings['HEADER_SEARCH_PATHS'] || '$(inherited)'
          headers = %w[include celt src silk/float].map { |dir| %Q("$(PODS_ROOT)/libopus/#{dir}") }
          settings['HEADER_SEARCH_PATHS'] = "#{paths} #{headers.join(' ')}"
        end
      end
    end
  end

  # iOS 27 将 netinet6/in6.h 视为私有头。AFNetworking 已通过 netinet/in.h 引入其内容。
  def self.patch_afnetworking(root)
    Dir.glob(File.join(root, 'AFNetworking', 'AFNetworking', '*.m')).each do |file|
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
  end
end
