class LoadError < ScriptError; end unless Object.const_defined?(:LoadError)

$LOAD_PATH = ["/h0/PKG/mruby/lib"]
$LOADED_FEATURES = []

module Neo9
  # 名前から .rb か .mrb を探す
  def self.find(name)
    path = ["/", "./", "../"].any? { |s| name.start_with?(s) }
    (path ? [name] : $LOAD_PATH.map { |d| d + "/" + name }).each do |f|
      f = File.expand_path(f)
      names = f.end_with?(".rb") || f.end_with?(".mrb") ? [f] : [f + ".rb", f + ".mrb"]
      names.each { |n| return n if File.file?(n) }
    end
    raise LoadError, "cannot load such file -- #{name}"
  end

  # エラーの表示が短くなるように、今いる場所の下は短い名前にする
  def self.short(f)
    here = Dir.getwd + "/"
    f.start_with?(here) ? f[here.size..-1] : f
  end

  # まとめた命令 (mruby build): 中のファイルと、require の書き方から中の名前への表
  FILES = {}
  NAMES = {}

  def self.start(list)
    main = list[0]
    n = list[1].to_i
    n.times { |i| FILES[list[2 + i * 2]] = list[3 + i * 2] }
    list[2 + n * 2..-1].each_slice(2) { |k, v| NAMES[k] = v }
    $0 = main
    run(FILES[main])
  end

  def self.require_inside(key)
    return false if $LOADED_FEATURES.include?(key)
    $LOADED_FEATURES << key
    run(FILES[key])
  end

  def self.require_from(file, name)
    key = NAMES["#{file}|#{name}"]
    return require_inside(key) if key
    require(name.start_with?("/") ? name : File.expand_path(name, file && file != "(mirb)" ? File.dirname(File.expand_path(file)) : Dir.getwd))
  end
end

module Kernel
  def require(name)
    key = Neo9::NAMES[name]
    return Neo9.require_inside(key) if key
    file = Neo9.find(name)
    return false if $LOADED_FEATURES.include?(file)
    $LOADED_FEATURES << file
    begin
      Neo9.load_file(Neo9.short(file))
    rescue Exception => e
      $LOADED_FEATURES.delete(file)
      raise e
    end
    true
  end

  def load(name)
    key = Neo9::NAMES[name]
    return Neo9.run(Neo9::FILES[key]) if key
    file = File.expand_path(name)
    file = Neo9.find(name) unless File.file?(file)
    Neo9.load_file(Neo9.short(file))
  end
end
