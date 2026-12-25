# run: mruby /h0/PKG/mruby/samples/omikuji/make.rb
# まとめて配る見本。このファイルと kuji.rb を、1 つの命令 omikuji にする
require_relative "kuji"

name = ARGV[0] || "あなた"
kuji = Kuji.new
puts "#{name}の運勢は「#{kuji.luck}」"
puts "  #{kuji.advice}"
