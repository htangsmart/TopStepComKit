# frozen_string_literal: true

require 'find'

module DistributionUpdate
  module_function

  REPOSITORY_FRAMEWORKS = {
    'AIImp/WQAITranslateSDK.xcframework' => File.join(SOURCES, 'TopStepAIKit/SDK/Providers/AIWoQi/Frameworks/WQAITranslateSDK.xcframework')
  }.freeze

  def disk_frameworks(classes)
    paths = Set.new
    Find.find(classes, ignore_error: false) do |path|
      if path.end_with?('.framework', '.xcframework')
        paths << path.delete_prefix(classes + '/')
        Find.prune
      end
      Find.prune if path.end_with?('.bundle')
    end
    paths
  end

  def distribution_archive(relative)
    base = File.expand_path('../TopStepFramework', ROOT)
    case relative
    when 'ComKit/TopStepComKit.xcframework', 'Foundation/TopStepInterfaceKit.xcframework',
         'NpkImp/Base/TopStepBleMetaKit.xcframework'
      File.join(base, File.basename(relative))
    when %r{\A(?:Foundation|FitImp|NpkImp)/}
      File.join(base, 'ReleasePackages', relative)
    else
      File.join(base, relative)
    end
  end

  def legacy_replacement(relative)
    case relative
    when %r{\AFoundation/FFmpeg/lib(?:avcodec|avdevice|avfilter|avformat|avutil|swresample|swscale)\.xcframework\z}
      relative.sub('/lib', '/TS')
    when 'Foundation/PAR/ABParTool.xcframework'
      'Foundation/PAR/TSParTool.xcframework'
    end
  end

  def inventory_source(relative, layout)
    if (asset = layout[relative])
      mode = asset.headers_only ? '仅取 Headers/Modules' : '取同批依赖'
      [mode, asset.source_paths]
    elsif (source = REPOSITORY_FRAMEWORKS[relative])
      ['仓库保留，未单独声明安装入口', source]
    elsif SDK_OUTPUTS.include?(relative) || relative == 'ComKit/TopStepComKit.xcframework'
      archive = distribution_archive(relative)
      status = File.directory?(archive) ? '归档在场，待核对批次和内容' : '归档不在场，未验证二进制'
      [status, archive]
    elsif (replacement = legacy_replacement(relative)) && layout.key?(replacement)
      ['跳过旧名', "当前交付项 #{replacement}"]
    elsif %w[FwImp SJImp SJCoreImp].include?(relative.split('/').first) ||
          File.basename(relative, '.*').casecmp?('TdJson')
      ['范围外', '跳过']
    else
      ['来源待核对', '核对源码 podspec、交付 podspec 和打包脚本']
    end
  end

  def print_inventory(layout, scopes)
    disk = disk_frameworks(CLASSES)
    paths = disk | layout.keys | SDK_OUTPUTS | REPOSITORY_FRAMEWORKS.keys | ['ComKit/TopStepComKit.xcframework']
    selected = select_targets(paths.to_h { |path| [path, nil] }, scopes).keys.sort
    frameworks = selected.count { |path| disk.include?(path) }
    companions = selected.count { |path| path.end_with?('.bundle', '.a') }
    puts "实存 framework / XCFramework #{frameworks} 项（按外层包计），另列配套资源包与静态库 #{companions} 项。"
    puts '| Classes 相对路径 | 目标状态 | 获取方式 | 来源或说明 |'
    puts '| --- | --- | --- | --- |'
    selected.each do |path|
      state = File.exist?(File.join(CLASSES, path)) ? '存在' : '缺失'
      fields = [path, state, *inventory_source(path, layout)]
      puts '| ' + fields.map { |field| field.gsub('|') { '\\|' } }.join(' | ') + ' |'
    end
  end
end
