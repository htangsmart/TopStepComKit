# frozen_string_literal: true

require 'cocoapods'
require 'minitest/autorun'
require 'open3'
require 'tmpdir'

# 在 Demo 安装依赖后运行。设置 TOPSTEP_SOURCE_ROOT 可同时检查源码工程。
class FitCloudKitCompatibilityTest < Minitest::Test
  ROOT = File.expand_path('..', __dir__)
  PODS = File.join(ROOT, 'Example/Pods')
  VERSION = '1.3.3-beta.20'
  OLD_VERSION = '1.3.3-beta.19'
  COMMIT = 'fa5b7be4ee807c88458ce84f184df242f6da030e'

  # 从实际 Podspec 读取脚本，避免测试另写一份检查逻辑。
  def setup
    specs = { File.join(ROOT, 'TopStepComKit-Git.podspec') => %w[FitCoreImp FitAIImp] }
    source = ENV['TOPSTEP_SOURCE_ROOT']
    unless source.to_s.empty?
      specs[File.join(source, 'TopStepFitKit/TopStepFitKit.podspec')] = ['Core']
    end
    @variants = specs.flat_map do |path, names|
      spec = Pod::Specification.from_file(path)
      names.map { |name| spec.subspec_by_name("#{spec.name}/#{name}") }
    end
  end

  # 每个 Fit 变体都要精确约束主库及地图组件。
  def test_dependencies
    @variants.each do |variant|
      %w[FitCloudKit FitCloudKit/OfflineMaps].each do |name|
        dependency = variant.dependencies.find { |candidate| candidate.name == name }
        refute_nil dependency, "#{variant.name} 缺少 #{name}"
        assert dependency.requirement.satisfied_by?(Pod::Version.new(VERSION))
        refute dependency.requirement.satisfied_by?(Pod::Version.new(OLD_VERSION))
      end
    end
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
      end
    end
  end

  # 使用发给接入方的公开头文件，检查移除项和配置字段的类型。
  def test_published_contract
    base = File.join(ROOT, 'TopStepComKit-Git/Classes/Foundation/TopStepInterfaceKit.xcframework')
    headers = Dir.glob(File.join(base, 'ios-*', 'TopStepInterfaceKit.framework/Headers'))
    assert headers.any? { |path| path.include?('/ios-arm64/') }
    assert headers.any? { |path| path.include?('-simulator/') }
    headers.each do |directory|
      refute_match(/\bcolorIndex\b/, File.read(File.join(directory, 'TSDanMuItem.h')))
      refute_match(/TSRealtimeDanMuErrorCode|32001|32002/, File.read(File.join(directory, 'TSRealtimeDanMuDefines.h')))
      assert_match(/UInt8\s+danMuColorIndex;/, File.read(File.join(directory, 'TSUgreenConfigModel.h')))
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
        slices.each do |slice|
          symbols, errors, status = Open3.capture3('xcrun', 'nm', slice)
          assert status.success?, errors
          %w[fetchDanMuItems: deleteDanMuAtIndex:completion: registerDeviceDidEnterDanMuPage:].each do |selector|
            assert symbols.include?("-[#{adapter} #{selector}]"), "#{slice} 缺少 #{selector}"
          end
          next unless platform == 'FitImp'

          assert symbols.include?('_FITCLOUDEVENT_WATCHSIDE_ENTERED_DANMAKU_PAGE_NOTIFY'), slice
          binary = File.binread(slice)
          refute binary.include?("setColorIndex:\0"), slice
          assert binary.include?("setDanmakuColorIndex:\0"), slice
        end
      end
    end
  end

  private

  # 反例仅生成临时锁文件，已安装的 Pods 始终只读。
  def run_guard(script, root, overrides = nil)
    if overrides
      File.write(File.join(root, 'Manifest.lock'), <<~LOCK)
        PODS:
          - FitCloudKit (#{VERSION}):
            - FitCloudKit/Core (= #{VERSION})
          - FitCloudKit/Core (#{overrides.fetch('Core', VERSION)})
          - FitCloudKit/OfflineMaps (#{overrides.fetch('OfflineMaps', VERSION)}):
            - FitCloudKit/Core

        CHECKOUT OPTIONS:
          FitCloudKit:
            :commit: #{overrides.fetch('commit', COMMIT)}
      LOCK
    end
    Open3.capture2e({ 'PODS_ROOT' => root }, '/bin/sh', '-c', script)
  end
end
