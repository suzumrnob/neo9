# run: mruby /h0/PKG/mruby/samples/parts/make.rb
# Goose の部品を作って、Ruby から呼ぶところまで通して動かす
FROM = "/h0/PKG/mruby/samples/parts/"

unless File.exist?("/h0/CMDS/goose")
  puts "Goose が入っていません。先に  pkg goose  で入れてください (約 30 MB)"
  exit 1
end

# 今いる場所に、なければ写す。書きかえたものはそのまま使う
["fast.goose", "parts.rb"].each do |name|
  File.open(name, "w") { |f| f.write File.read(FROM + name) } unless File.exist?(name)
end

["goose build --shared fast.goose", "mruby parts.rb"].each do |command|
  puts "$ " + command
  system(command) || exit(1)
end
