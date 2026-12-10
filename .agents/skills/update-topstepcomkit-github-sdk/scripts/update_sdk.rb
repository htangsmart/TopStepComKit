# frozen_string_literal: true

require 'optparse'
require_relative '../../../../scripts/sync_vendor_frameworks'
require_relative 'framework_inventory'

module DistributionUpdate
  module_function

  def select_targets(layout, scopes)
    return layout if scopes.empty?
    targets = {}
    scopes.each do |scope|
      matched = layout.select { |path, _| path == scope || path.start_with?(scope + '/') }
      raise "该模式下没有匹配的交付项：#{scope}" if matched.empty?
      targets.merge!(matched)
    end
    targets
  end

  def ios_version(package)
    return [nil, nil] unless File.file?(File.join(package, 'Info.plist'))
    slice = read_info(package).fetch('AvailableLibraries').find do |entry|
      entry['SupportedPlatform'] == 'ios' && !entry['SupportedPlatformVariant']
    end
    return [nil, nil] unless slice
    info = read_info(File.join(package, slice.fetch('LibraryIdentifier'), slice.fetch('LibraryPath')))
    info.values_at('CFBundleShortVersionString', 'CFBundleVersion')
  rescue StandardError => error
    warn "版本读取失败：#{package}（#{error.message}）"
    [nil, nil]
  end

  def versions(entries, expected_fit)
    fit = 'FitImp/Base/FitCloudKit.xcframework'
    raise '--expect-fit 需要选择 FitCloudKit' if expected_fit && !entries.key?(fit)
    [fit, 'BudsImp/Base/ABMate.xcframework'].each do |relative|
      next unless entries.key?(relative)
      source = entries.fetch(relative).source
      sources = { '本次源码输入' => source, '发布目录' => File.join(CLASSES, relative) }
      source_version = nil
      sources.each do |label, path|
        version, build = ios_version(path)
        puts "#{File.basename(relative)} #{label}：#{version || '未知'}（Build #{build || '未知'}） #{path}"
        source_version = version if label == '本次源码输入'
      end
      if relative == fit && expected_fit && source_version != expected_fit
        raise "Fit 源码为 #{source_version || '未知'}，与指定版本 #{expected_fit} 不符"
      end
    end
  end

  def report(entries, changes, applied: false, failed: false)
    additions = changes.count { |_, (_, previous)| previous.nil? }
    summary = if failed
                "未完成 #{changes.size}"
              elsif applied
                "本次新增 #{additions}，本次更新 #{changes.size - additions}"
              else
                "待新增 #{additions}，待更新 #{changes.size - additions}"
              end
    puts "第三方目标 #{entries.size} 项，原已一致 #{entries.size - changes.size}，#{summary}。"
    puts '| 名字 | 发布模块 | 来源绝对路径 | 目标绝对路径 | 本次结果 |'
    puts '| --- | --- | --- | --- | --- |'
    entries.sort.each do |relative, asset|
      status = if !changes.key?(relative)
                 '原已一致'
               elsif failed
                 '未完成，请复核'
               elsif changes.fetch(relative).last.nil?
                 applied ? '本次新增' : '待新增'
               else
                 applied ? '本次更新' : '待更新'
               end
      status += '（Headers/Modules）' if asset.headers_only
      fields = [File.basename(relative), relative.split('/').first, asset.source_paths, File.join(CLASSES, relative), status]
      puts '| ' + fields.map { |field| field.gsub('|') { '\\|' } }.join(' | ') + ' |'
    end
  end

  def run(args)
    modes = []
    scopes = []
    expected_fit = nil
    parser = OptionParser.new do |opt|
      opt.banner = '用法：ruby update_sdk.rb [--inventory | --check | --apply] [--only 发布相对路径] [--expect-fit 版本]'
      opt.on('--inventory', '盘点 Classes 实存框架、预期交付项及获取来源') { modes << :inventory }
      opt.on('--check', '只读预检（默认）') { modes << :check }
      opt.on('--apply', '同步所选第三方目标并回读') { modes << :apply }
      opt.on('--only PATH', '相对于 Classes 的目录或完整产物名，可重复') { |value| scopes << value.chomp('/') }
      opt.on('--expect-fit VERSION', '要求本次源码输入的 FitCloudKit 匹配指定版本') { |value| expected_fit = value }
    end
    parser.parse!(args)
    raise parser.banner unless args.empty? && modes.uniq.size <= 1
    apply = modes.include?(:apply)
    File.open(File.dirname(CLASSES)) do |lock|
      lock.flock(apply ? File::LOCK_EX : File::LOCK_SH)
      layout = vendor_layout
      if modes.include?(:inventory)
        raise '--expect-fit 适用于 --check 和 --apply' if expected_fit
        print_inventory(layout, scopes)
      end
      check_podspec(layout)
      return 0 if modes.include?(:inventory)
      entries = select_targets(layout, scopes)
      versions(entries, expected_fit)
      changes = differences(entries)
      if apply && !changes.empty?
        begin
          Dir.mktmpdir('.vendor-sync-', File.dirname(CLASSES)) { |work| apply_changes(entries, changes, work) }
        rescue StandardError, Interrupt
          report(entries, changes, failed: true)
          raise
        end
      end
      report(entries, changes, applied: apply)
      return !apply && !changes.empty? ? 1 : 0
    end
  end
end

if $PROGRAM_NAME == __FILE__
  begin
    exit DistributionUpdate.run(ARGV)
  rescue StandardError => error
    warn error.message
    exit 2
  end
end
