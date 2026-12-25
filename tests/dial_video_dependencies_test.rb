# frozen_string_literal: true

require 'cocoapods'
require 'minitest/autorun'

# 递归检查实际 podspec，避免共享入口或 AI 厂商间接把视频库带回普通表盘。
class DialVideoDependenciesTest < Minitest::Test
  PLUGIN = 'TopStepDialVideo.xcframework'
  FFMPEG = %w[TSavcodec TSavdevice TSavfilter TSavformat TSavutil TSswresample TSswscale]
           .map { |name| "#{name}.xcframework" }.freeze

  def setup
    @spec = Pod::Specification.from_file(File.expand_path('../TopStepComKit-Git.podspec', __dir__))
  end

  def test_fit_ai_preserves_ordinary_dials_without_video
    %w[AIImpStarBurst AIImpMagicHelper AIImp].each do |ai|
      [[], %w[FitOfflineMaps FitGPSAccelerate]].each do |options|
        files = frameworks(%w[ComKit FitAIImp] + [ai] + options)
        assert_includes files, 'TopStepToolKit.xcframework'
        assert_includes files, 'TSParTool.xcframework'
        assert_empty files & (FFMPEG + [PLUGIN])
      end
    end
  end

  def test_fit_video_only_adds_shared_plugin_and_runtime
    base = %w[ComKit FitAIImp AIImpStarBurst]
    assert_equal (FFMPEG + [PLUGIN]).sort, (frameworks(base + ['ToolsDialVideo']) - frameworks(base)).sort
    assert_equal FFMPEG.sort, frameworks(['FFmpeg']).sort
    video = @spec.subspec_by_name("#{@spec.name}/ToolsDialVideo")
    assert_equal [video.name], @spec.subspecs.map(&:name).grep(/DialVideo\z/)
    assert_equal %W[#{@spec.name}/FFmpeg #{@spec.name}/ToolsCore], video.dependencies.map(&:name).sort
    assert_includes video.attributes_hash.dig('user_target_xcconfig', 'OTHER_LDFLAGS'), '-ObjC'
  end

  def test_existing_full_entries_include_video_once
    entries = %w[ToolsAll FitCoreImp NpkCoreImp NpkAIImp NpkImp].map { |name| [name] }
    (entries + [@spec.default_subspecs]).each do |selection|
      files = frameworks(selection)
      (FFMPEG + [PLUGIN]).each { |name| assert_equal 1, files.count(name), "#{selection} / #{name}" }
    end
  end

  private

  def frameworks(entries)
    pending = entries.map { |name| "#{@spec.name}/#{name}" }
    visited = {}
    until pending.empty?
      name = pending.shift
      next if visited.key?(name)

      component = @spec.subspec_by_name(name)
      visited[name] = Array(component.attributes_hash['vendored_frameworks'])
      pending.concat(component.dependencies.map(&:name).grep(%r{\A#{Regexp.escape(@spec.name)}/}))
    end
    visited.values.flatten.map { |path| File.basename(path) }
  end
end
