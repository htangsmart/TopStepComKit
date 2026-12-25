# frozen_string_literal: true

require 'cocoapods'
require 'minitest/autorun'
require 'open3'
require 'tmpdir'

# 在 Demo 安装依赖后运行。设置 TOPSTEP_SOURCE_ROOT 可同时检查源码工程。
class FitCloudKitCompatibilityTest < Minitest::Test
  ROOT = File.expand_path('..', __dir__)
  PODS = File.join(ROOT, 'Example/Pods')
  VERSION = '1.3.3-beta.22'
  OLD_VERSION = '1.3.3-beta.20'
  COMMIT = 'da98ef0d546958fb53f8fea718c76eeac33a34cb'

  PLUGINS = {
    'OfflineMaps' => %w[TSFitOfflineMaps],
    'GPSAccelerate' => %w[TSFitEpo TSFitGPSLocationService]
  }.freeze
  PLUGIN_CLASSES = PLUGINS.values.flatten.freeze

  # 从实际 Podspec 读取脚本，避免测试另写一份检查逻辑。
  def setup
    @binary = Pod::Specification.from_file(File.join(ROOT, 'TopStepComKit-Git.podspec'))
    @variants = %w[FitCoreImp FitAIImp].map { |name| @binary.subspec_by_name("#{@binary.name}/#{name}") }
    @maps = [@binary.subspec_by_name("#{@binary.name}/FitOfflineMaps")]
    source = ENV['TOPSTEP_SOURCE_ROOT']
    unless source.to_s.empty?
      spec = Pod::Specification.from_file(File.join(source, 'TopStepFitKit/TopStepFitKit.podspec'))
      @variants << spec.subspec_by_name('TopStepFitKit/Base')
      @maps << spec.subspec_by_name('TopStepFitKit/OfflineMaps')
    end
  end

  # 主库固定 Core 版本，地图插件单独固定 OfflineMaps 版本。
  def test_dependencies
    interface = @binary.subspec_by_name("#{@binary.name}/Interface")
    firmware = @binary.subspec_by_name("#{@binary.name}/FwImp")
    assert_includes interface.dependencies.map(&:name), "#{@binary.name}/ToolsCore"
    assert_includes firmware.dependencies.map(&:name), 'ReactiveObjC'
    @variants.each do |variant|
      assert_version(variant, 'FitCloudKit')
      dependencies = variant.dependencies.map(&:name)
      %w[FitCloudDFUKit FitCloudNWFKit].each { |name| assert_includes dependencies, name }
      assert_empty dependencies & %w[FitCloudKit/OfflineMaps ReactiveObjC MJExtension]
      frameworks = Array(variant.attributes_hash['vendored_frameworks']).map { |path| File.basename(path) }
      assert_empty frameworks & %w[FitCloudGPSAccelerate.xcframework FitCloudOTAGenKit.xcframework LogMate.xcframework]
    end
    @maps.each { |maps| assert_version(maps, 'FitCloudKit/OfflineMaps') }
  end

  # 只有根 Pod 和纯 Fit 默认携带两个插件，AI 入口由宿主组合。
  def test_fit_plugin_selection
    core, ai = @variants
    %w[FitOfflineMaps FitGPSAccelerate].each do |name|
      plugin = @binary.subspec_by_name("#{@binary.name}/#{name}")
      assert_includes @binary.default_subspecs, name
      assert_includes core.dependencies.map(&:name), plugin.name
      refute_includes ai.dependencies.map(&:name), plugin.name
      assert_empty plugin.dependencies.map(&:name) & [core.name, ai.name]
      assert_includes plugin.attributes_hash.dig('user_target_xcconfig', 'OTHER_LDFLAGS'), '-ObjC'
    end
    gps = @binary.subspec_by_name("#{@binary.name}/FitGPSAccelerate")
    assert_equal %w[FitCloudDFUKit FitCloudKit MJExtension ReactiveObjC], gps.dependencies.map(&:name).sort
    assert_equal ['FitCloudKit/OfflineMaps'], @maps.first.dependencies.map(&:name)
  end

  # 拒绝单个模块降级、同版本异提交及缺少事件的二进制。
  def test_build_guard
    scripts = @variants.map do |variant|
      phase = variant.attributes_hash.fetch('script_phases')
      assert_equal 'before_compile', phase.fetch('execution_position').to_s
      phase.fetch('script')
    end
    scripts.uniq.each do |script|
      output, status = run_guard(script, PODS)
      assert status.success?, output
      Dir.mktmpdir do |root|
        { 'Core' => OLD_VERSION, 'OfflineMaps' => OLD_VERSION, 'commit' => 'bad' }.each do |name, value|
          output, status = run_guard(script, root, name => value)
          refute status.success?
          assert_includes output, "#{name} expected"
          assert_includes output, "actual #{value}"
        end
        output, status = run_guard(script, root, {})
        refute status.success?
        assert_includes output, 'ios-arm64 symbol'
        File.symlink(File.join(PODS, 'FitCloudKit'), File.join(root, 'FitCloudKit'))
        [nil, VERSION].each do |maps|
          output, status = run_guard(script, root, 'OfflineMaps' => maps)
          assert status.success?, output
        end
        @maps.each do |plugin|
          output, status = run_guard(script, root, 'OfflineMaps' => nil, 'selected' => plugin.name)
          refute status.success?
          assert_includes output, 'OfflineMaps expected'
        end
      end
    end
  end

  # 使用发给接入方的公开头文件，检查移除项和配置字段的类型。
  def test_published_contract
    base = File.join(ROOT, 'TopStepComKit-Git/Classes/Interface/TopStepInterfaceKit.xcframework')
    headers = Dir.glob(File.join(base, 'ios-*', 'TopStepInterfaceKit.framework/Headers'))
    assert headers.any? { |path| path.include?('/ios-arm64/') }
    assert headers.any? { |path| path.include?('-simulator/') }
    headers.each do |directory|
      refute_match(/\bcolorIndex\b/, File.read(File.join(directory, 'TSDanMuItem.h')))
      refute_match(/TSRealtimeDanMuErrorCode|32001|32002/, File.read(File.join(directory, 'TSRealtimeDanMuDefines.h')))
      assert_match(/UInt8\s+danMuColorIndex;/, File.read(File.join(directory, 'TSUgreenConfigModel.h')))
    end
  end

  # 按真实 podspec 路径检查两个静态插件，防止漏包、错包或带入主库。
  def test_published_fit_plugins
    PLUGINS.each do |feature, classes|
      plugin = @binary.subspec_by_name("#{@binary.name}/Fit#{feature}")
      framework = "TopStepFit#{feature}"
      path = "TopStepComKit-Git/Classes/FitImp/#{feature}/#{framework}.xcframework"
      assert_includes Array(plugin.attributes_hash['vendored_frameworks']), path
      assert_empty Dir.glob(File.join(ROOT, path, '**', '*.h'))
      %w[ios-arm64 ios-x86_64-simulator].each do |slice|
        library = File.join(ROOT, path, slice, "lib#{framework}.a")
        assert File.file?(library), library
        symbols, errors, status = Open3.capture3('xcrun', 'nm', '-gU', library)
        assert status.success?, errors
        names = symbols.scan(/_OBJC_CLASS_\$_(\w+)/).flatten
        assert_equal classes.sort, names.select { |name| PLUGIN_CLASSES.include?(name) }.sort, library
        refute_includes names, 'TSFitKitBase', library
      end
    end
  end

  # 检查每个实际发布的架构，防止只更新头文件或仅更新一种变体。
  def test_published_adapters
    classes = File.join(ROOT, 'TopStepComKit-Git/Classes')
    paths = {
      'FitImp' => %w[TopStepFitKit TSFitRealtimeDanMu],
      'NpkImp' => %w[TopStepNewPlatformKit TSNpkRealtimeDanMu],
      'FwImp' => %w[TopStepPersimwearKit TSFwRealtimeDanMu]
    }
    paths.each do |platform, (kit, adapter)|
      variants = platform == 'FwImp' ? [''] : %w[Core AI]
      variants.each do |variant|
        framework = File.join(classes, platform, variant, "#{kit}.xcframework")
        slices = Dir.glob(File.join(framework, 'ios-*', "#{kit}.framework", kit))
        assert slices.any? { |slice| slice.include?('/ios-arm64/') }, framework
        assert slices.any? { |slice| slice.include?('-simulator/') }, framework if platform == 'FitImp'
        slices.each do |slice|
          symbols, errors, status = Open3.capture3('xcrun', 'nm', slice)
          assert status.success?, errors
          %w[fetchDanMuItems: deleteDanMuAtIndex:completion: registerDeviceDidEnterDanMuPage:].each do |selector|
            assert symbols.include?("-[#{adapter} #{selector}]"), "#{slice} 缺少 #{selector}"
          end
          next unless platform == 'FitImp'

          headers = File.join(File.dirname(slice), 'Headers')
          assert File.directory?(headers), headers
          umbrella = File.read(File.join(headers, 'TopStepFitKit-umbrella.h'))
          PLUGIN_CLASSES.each do |name|
            refute symbols.include?('_OBJC_CLASS_$_' + name), "#{slice} 仍含 #{name}"
            refute_includes umbrella, "#{name}.h", headers
            refute File.exist?(File.join(headers, "#{name}.h")), "#{headers} 仍含 #{name}.h"
          end
          refute symbols.include?('_OBJC_CLASS_$_FitCloudGPSAccelerate'), slice
          assert symbols.include?('_FITCLOUDEVENT_WATCHSIDE_ENTERED_DANMAKU_PAGE_NOTIFY'), slice
          binary = File.binread(slice)
          refute binary.include?("setColorIndex:\0"), slice
          assert binary.include?("setDanmakuColorIndex:\0"), slice
        end
      end
    end
  end

  private

  def assert_version(variant, name)
    dependency = variant.dependencies.find { |candidate| candidate.name == name }
    refute_nil dependency, "#{variant.name} 缺少 #{name}"
    assert_equal Pod::Requirement.new("= #{VERSION}"), dependency.requirement
  end

  # 仅生成临时锁文件，已安装的 Pods 始终只读。
  def run_guard(script, root, overrides = nil)
    if overrides
      entries = ["  - FitCloudKit (#{VERSION}):", "    - FitCloudKit/Core (= #{VERSION})",
                 "  - FitCloudKit/Core (#{overrides.fetch('Core', VERSION)})"]
      maps = overrides.fetch('OfflineMaps', VERSION)
      entries << "  - FitCloudKit/OfflineMaps (#{maps})" if maps
      entries << "  - #{overrides['selected']} (1.0.0)" if overrides['selected']
      entries.concat(['', 'CHECKOUT OPTIONS:', '  FitCloudKit:', "    :commit: #{overrides.fetch('commit', COMMIT)}"])
      File.open(File.join(root, 'Manifest.lock'), 'w') { |file| file.puts('PODS:', *entries) }
    end
    Open3.capture2e({ 'PODS_ROOT' => root }, '/bin/sh', '-c', script)
  end
end
