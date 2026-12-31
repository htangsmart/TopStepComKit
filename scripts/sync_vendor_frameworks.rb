# frozen_string_literal: true

require 'cocoapods-core'
require 'cfpropertylist'
require 'digest'
require 'fileutils'
require 'open3'
require 'set'
require 'tmpdir'
require 'fiddle/import'

ROOT = File.expand_path('..', __dir__)
SOURCES = File.expand_path(ENV.fetch('TOPSTEP_SOURCE_ROOT') {
  File.basename(ROOT) == 'TopStepComKit-github-backup' ? '../TopStepComKit_backup' : '../TopStepComKit'
}, ROOT)
CLASSES = File.join(ROOT, 'TopStepComKit-Git/Classes')
PRODUCTS = %w[TopStepFitKit/AI TopStepFitKit/WhatsApp TopStepFitKit/MAX TopStepFitKit/Telegram TopStepNewPlatformKit/AI
              TopStepBudsKit/AI TopStepToolKit/All TopStepAIKit/Providers/AIBudsLegacyMicrosoftSpeech
              TopStepAIKit/Providers/AIWoQi].freeze
GROUPS = %w[FitImp NpkImp Foundation AIImp BudsImp].freeze
SUBSPECS = %w[FitCoreImp FitAIImp FitChatCore FitWhatsappcore FitWhatsApp FitMAX FitTelegram NpkCoreImp NpkAIImp NpkImp AIImp
              BudsImp BudsAIImp AIBudsCore ToolsCore ToolsAll FFmpeg PAR MagicHelper].freeze
SDK_OUTPUTS = %w[Foundation/TopStepToolKit Foundation/TopStepInterfaceKit AIImp/TopStepAIKit
                 NpkImp/Base/TopStepBleMetaKit FitImp/Core/TopStepFitKit FitImp/AI/TopStepFitKit
                 NpkImp/Core/TopStepNewPlatformKit NpkImp/AI/TopStepNewPlatformKit
                 BudsImp/Core/TopStepBudsKit BudsImp/AI/TopStepBudsKit].map { |p| "#{p}.xcframework" }.to_set
PROVIDER = 'TopStepAIKit/SDK/Providers/AIBuds/'
TOOLS = 'TopStepToolKit/TopStepToolKit/'
HEADER_KITS = %w[AIBudsAI AIBudsAIFoundation AIBudsAudio AIBudsMagicHelper AIBudsStarBurst
                 AIBudsAIDashboard AIBudsCrashReporter AIBudsVoiceAssistant AIBudsXLFacility].freeze
ROUTES = {
  'TopStepFitKit/Vendor/' => 'FitImp/Base/',
  'TopStepNewPlatformKit/SDK/Frameworks/' => 'NpkImp/Base/',
  'TopStepBudsKit/Vendor/' => 'BudsImp/Base/',
  'TopStepAIKit/SDK/Providers/AIWoQi/Frameworks/' => 'AIImp/',
  "#{TOOLS}JieLi/" => 'BudsImp/Base/', "#{TOOLS}LogMate/" => 'FitImp/Base/',
  "#{TOOLS}FFmpeg/" => 'Foundation/FFmpeg/', "#{TOOLS}PAR/" => 'Foundation/PAR/',
  "#{TOOLS}AIBuds/Runtime/" => 'Foundation/AIBudsCore/',
  "#{TOOLS}LAME/" => 'AIImp/Providers/AIBuds/Dependencies/Audio/'
}.freeze
GLOB_FLAGS = File::FNM_EXTGLOB | File::FNM_PATHNAME

def source_files
  specs = {}
  queue = PRODUCTS.dup
  seen = Set.new
  files = Set.new
  until queue.empty?
    name = queue.shift
    next unless seen.add?(name)
    kit = name.split('/').first
    dir = File.join(SOURCES, kit)
    spec = specs[kit] ||= Pod::Specification.from_file(File.join(dir, "#{kit}.podspec"))
    sub = name == kit ? spec : spec.subspec_by_name(name)
    if name == kit
      defaults = spec.default_subspecs
      queue.concat(defaults.empty? ? spec.subspecs.map(&:name) : defaults.map { |s| "#{kit}/#{s}" })
    end
    consumer = sub.consumer(:ios)
    queue.concat(consumer.dependencies.map(&:name).select { |dep| dep.start_with?('TopStep') })
    (consumer.vendored_frameworks + consumer.vendored_libraries + consumer.resources).uniq.each do |pattern|
      paths = Dir.glob(pattern, base: dir)
      raise "源码缺项 #{name} → #{pattern}" if paths.empty?
      paths.reject { |p| consumer.exclude_files.any? { |ex| File.fnmatch?(ex, p, GLOB_FLAGS) } }
           .each { |p| files.add("#{kit}/#{p}") }
    end
  end
  files
end

Artifact = Struct.new(:source, :headers_only, :resource_bundle) do
  def source_paths
    [source, resource_bundle].compact.join(' + ')
  end
end

def vendor_layout
  entries = {}
  source_files.sort.each do |path|
    name = File.basename(path, '.*')
    src = File.join(SOURCES, path)
    headers = false
    if (prefix = ROUTES.keys.find { |p| path.start_with?(p) })
      target = ROUTES.fetch(prefix) + path.delete_prefix(prefix)
    elsif path.start_with?("#{PROVIDER}Frameworks/") && path.end_with?('.xcframework') && HEADER_KITS.include?(name)
      src = File.join(src, 'ios-arm64', "#{name}.framework")
      target = "AIImp/#{name}.framework"
      headers = true
    elsif ["#{PROVIDER}Dependencies/Security/openssl.framework", "#{PROVIDER}Dependencies/Security/MZEncryptSDK.framework"].include?(path)
      target = "AIImp/#{name}.framework"
      headers = true
    elsif %w[iOSLogBrowserSDK XLFacility].any? { |lib| path == "#{PROVIDER}Dependencies/Log/#{lib}.xcframework" }
      # 这两个静态库已吸收到 AIKit，独立交付的是 iOSLogBrowserSDK.bundle。
      next
    elsif path.start_with?(PROVIDER) && (path.end_with?('.bundle') || path.match?(%r{/Dependencies/(Audio|AI)/}))
      target = 'AIImp/Providers/AIBuds/' + path.delete_prefix(PROVIDER)
    elsif ["#{TOOLS}MagicHelper/Runtime/MagicHelper.xcframework",
           "#{TOOLS}MagicHelper/MicrosoftCognitiveServicesSpeech.xcframework"].include?(path)
      target = "Foundation/MagicHelper/#{File.basename(path)}"
    else
      raise "新增源码依赖缺少发布路径 #{path}"
    end
    raise "发布路径冲突 #{target}" if entries.key?(target) || SDK_OUTPUTS.include?(target)
    bundle = if path == "#{PROVIDER}Dependencies/AI/StarburstSdk.framework"
               File.join(SOURCES, PROVIDER, 'Frameworks/AI/AIBudsStarBurst.xcframework',
                         'ios-arm64/AIBudsStarBurst.framework/StarburstVadAssets.bundle')
             end
    entries[target] = Artifact.new(src, headers, bundle)
  end
  entries
end

def check_podspec(entries)
  legacy = File.join(CLASSES, 'Foundation/MagicHelper/onnxruntime_objc.framework')
  raise "请移除旧版 ONNX 头模块 #{legacy}" if File.exist?(legacy) || File.symlink?(legacy)
  spec = Pod::Specification.from_file(File.join(ROOT, 'TopStepComKit-Git.podspec'))
  candidates = entries.keys + SDK_OUTPUTS.to_a
  declared = Set.new
  spec.recursive_subspecs.each do |sub|
    c = sub.consumer(:ios)
    patterns = c.vendored_frameworks + c.vendored_libraries + c.resources + c.preserve_paths
    (patterns + c.resource_bundles.values.flatten).uniq.each do |pattern|
      path = pattern.delete_prefix('TopStepComKit-Git/Classes/')
      unless GROUPS.include?(path.split('/').first) && path != pattern
        raise "需要为 #{sub.name} 确认发布路径 #{pattern}" if SUBSPECS.include?(sub.name.split('/').last)
        next
      end
      # 从源码和发布目录两端展开，缺失的目标和通配符下残留的旧库都可见。
      paths = candidates.select { |p| File.fnmatch?(path, p, GLOB_FLAGS) } | Dir.glob(path, base: CLASSES)
      raise "发布声明没有对应产物 #{pattern}" if paths.empty?
      declared.merge(paths)
    end
  end
  unmapped = declared - SDK_OUTPUTS - entries.keys
  undeclared = entries.keys.to_set - declared
  raise "发布产物缺少源码映射 #{unmapped.to_a.join(', ')}" unless unmapped.empty?
  raise "源码依赖未在发布 podspec 声明 #{undeclared.to_a.join(', ')}" unless undeclared.empty?
end

def read_info(package)
  path = [File.join(package, 'Info.plist'), File.join(package, 'Resources/Info.plist')].find { |p| File.file?(p) }
  raise "缺少 Info.plist #{package}" unless path
  CFPropertyList.native_types(CFPropertyList::List.new(file: path).value)
end

def validate_magic_helper(src)
  framework = File.join(src, 'ios-arm64/MagicHelper.framework')
  version = read_info(framework)['CFBundleShortVersionString']
  raise "MagicHelper 要求 2.15.2，实际 #{version} #{framework}" unless version == '2.15.2'
  model = File.join(framework, 'MGBundle.bundle/silero_vad.onnx')
  raise "缺少内置 VAD 模型 #{model}" unless File.file?(model) && File.size?(model)
  identity, status = Open3.capture2('xcrun', 'otool', '-arch', 'arm64', '-D', File.join(framework, 'MagicHelper'))
  unless status.success? && identity.lines.map(&:strip).include?('@rpath/MagicHelper.framework/MagicHelper')
    raise "MagicHelper 必须是可共享的 arm64 动态库 #{framework}"
  end
end

def validate_source(asset)
  src = asset.source
  if asset.headers_only
    raise "缺少头文件 #{src}" if Dir.glob(File.join(src, 'Headers', '**', '*.h')).empty?
  elsif src.end_with?('.xcframework')
    validate_magic_helper(src) if File.basename(src) == 'MagicHelper.xcframework'
    libs = read_info(src).fetch('AvailableLibraries')
    raise "XCFramework 缺少切片 #{src}" if libs.empty?
    libs.each do |lib|
      slice = File.join(src, lib.fetch('LibraryIdentifier'), lib.fetch('LibraryPath'))
      validate_source(Artifact.new(slice, false))
    end
  elsif src.end_with?('.bundle')
    raise "资源包为空 #{src}" if (Dir.children(src) - ['.DS_Store']).empty?
  else
    binary = if src.end_with?('.framework')
               File.join(src, read_info(src).fetch('CFBundleExecutable', File.basename(src, '.framework')))
             else
               src
             end
    raise "缺少二进制 #{binary}" unless File.file?(binary) && File.size?(binary)
  end
end

def contents(path, headers_only = false)
  return nil unless File.exist?(path) || File.symlink?(path)
  files = {}
  visit = lambda do |relative|
    item = relative.empty? ? path : File.join(path, relative)
    if File.symlink?(item)
      files[relative] = [:link, File.readlink(item)]
    elsif File.directory?(item)
      files[relative] = :directory
      names = Dir.children(item) - ['.DS_Store']
      names &= %w[Headers Modules] if relative.empty? && headers_only
      names.each { |name| visit.call(relative.empty? ? name : File.join(relative, name)) }
    elsif File.file?(item)
      files[relative] = [File.stat(item).mode & 0o111, Digest::SHA256.file(item).hexdigest]
    else
      raise "无法比较该文件 #{item}"
    end
  end
  visit.call('')
  files
end

def expected_contents(asset)
  files = contents(asset.source, asset.headers_only)
  bundle = asset.resource_bundle
  return files unless bundle

  %w[model.onnx vad.mvn].each do |name|
    model = File.join(bundle, name)
    raise "缺少 Starburst VAD 模型 #{model}" unless File.file?(model) && File.size?(model)
  end
  name = File.basename(bundle)
  resources = contents(bundle)
  if files.key?(name) && contents(File.join(asset.source, name)) != resources
    raise "Starburst 的两份模型资源内容冲突：#{bundle}"
  end
  resources.each do |relative, identity|
    files[relative.empty? ? name : File.join(name, relative)] = identity
  end
  files
end

def differences(entries)
  entries.each_with_object({}) do |(relative, asset), changes|
    validate_source(asset)
    desired = expected_contents(asset)
    current = contents(File.join(CLASSES, relative))
    changes[relative] = [desired, current] unless desired == current
  end
end

module MacRename
  extend Fiddle::Importer
  dlload Fiddle.dlopen(nil)
  extern 'int renamex_np(const char*, const char*, unsigned int)'
end

def exchange(left, right)
  return if MacRename.renamex_np(left, right, 2).zero? # Darwin RENAME_SWAP
  raise SystemCallError.new("交换 #{left} 和 #{right}", Fiddle.last_error)
end

def apply_changes(entries, changes, work)
  # 先准备并复核全部差异，再逐项原子替换；旧内容保留在暂存区直至回读成功。
  changes.each do |relative, (desired, _)|
    asset = entries.fetch(relative)
    staged = File.join(work, relative)
    FileUtils.mkdir_p(File.dirname(staged))
    if asset.headers_only
      Dir.mkdir(staged)
      paths = %w[Headers Modules].map { |name| File.join(asset.source, name) }.select { |p| File.directory?(p) }
      system('/bin/cp', '-cpR', *paths, staged, exception: true)
    else
      system('/bin/cp', '-cpR', asset.source, staged, exception: true)
      if asset.resource_bundle && !File.exist?(File.join(staged, File.basename(asset.resource_bundle)))
        system('/bin/cp', '-cpR', asset.resource_bundle, staged, exception: true)
      end
    end
    raise "暂存内容与来源不一致 #{relative}" unless contents(staged) == desired
  end
  installed = []
  begin
    changes.each do |relative, (_, previous)|
      target = File.join(CLASSES, relative)
      staged = File.join(work, relative)
      FileUtils.mkdir_p(File.dirname(target))
      raise "目标目录包含外部链接 #{relative}" unless File.realpath(File.dirname(target)) == File.dirname(target)
      raise "目标在检查后发生变化 #{relative}" unless contents(target) == previous
      previous ? exchange(staged, target) : File.rename(staged, target)
      installed << [staged, target, previous]
    end
    raise '同步后重新比对仍有差异' unless differences(entries).empty?
  rescue StandardError, Interrupt
    installed.reverse_each { |staged, target, previous| previous ? exchange(staged, target) : File.rename(target, staged) }
    raise
  end
end

def main
  unless [[], ['--check'], ['--apply']].include?(ARGV)
    abort '用法：ruby scripts/sync_vendor_frameworks.rb [--check | --apply]'
  end
  apply = ARGV == ['--apply']
  File.open(File.dirname(CLASSES)) do |lock|
    lock.flock(apply ? File::LOCK_EX : File::LOCK_SH)
    entries = vendor_layout
    check_podspec(entries)
    changes = differences(entries)
    puts "第三方交付项 #{entries.size}，一致 #{entries.size - changes.size}，待同步 #{changes.size}"
    changes.each { |path, (_, previous)| puts "#{previous ? '内容不同' : '缺失'}  #{path}" }
    return 0 if changes.empty?
    return 1 unless apply
    Dir.mktmpdir('.vendor-sync-', File.dirname(CLASSES)) { |work| apply_changes(entries, changes, work) }
    puts "同步完成，#{entries.size} 项已回读一致"
    0
  end
end

if $PROGRAM_NAME == __FILE__
  begin
    exit main
  rescue StandardError => error
    warn error.message
    exit 2
  end
end
