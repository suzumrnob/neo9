# mruby を neo9 用に 1 つの C ファイルにまとめる設定。使い方は recipe.mjs の始め
MRuby::Build.new('neo9') do |conf|
  conf.toolchain :clang
  conf.cc.flags << %w(--target=wasm32-wasip1 -mllvm -wasm-enable-sjlj -w -D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_PROCESS_CLOCKS)
  here = File.dirname(File.expand_path(__FILE__))
  conf.cc.include_paths << ENV['NEO9_LIB'] << "#{here}/include"
  conf.cc.defines << %w(MRB_UTF8_STRING MRB_INT64 MRB_NO_BOXING)
  conf.mrbcfile = ENV['NEO9_MRBC']
  conf.gem "#{here}/gems/hal-neo9-io"
  conf.gem "#{here}/gems/hal-neo9-dir"
  conf.gem "#{here}/gems/mruby-neo9"
  conf.gembox 'stdlib'
  conf.gembox 'stdlib-ext'
  conf.gem core: 'mruby-io'
  conf.gem core: 'mruby-dir'
  conf.gem core: 'mruby-errno'
  conf.gem core: 'mruby-error'
  conf.gem core: 'mruby-exit'
  conf.gem core: 'mruby-sleep'
  conf.gem core: 'mruby-strftime'
  conf.gembox 'math'
  conf.gembox 'metaprog'
end
