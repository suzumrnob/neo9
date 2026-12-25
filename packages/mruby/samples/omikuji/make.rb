# run: mruby /h0/PKG/mruby/samples/omikuji/make.rb
# おみくじを、命令にまとめて、配るファイルにするところまで通して動かす
FROM = "/h0/PKG/mruby/samples/omikuji/"

def copy(name, to = name)
  File.open(to, "w") { |f| f.write File.read(FROM + name) } unless File.exist?(to)
end

def step(text, command)
  puts "", "* " + text, "$ " + command
  system(command) || exit(1)
end

# 今いる場所に、なければ写す。書きかえたものはそのまま使う
copy "omikuji.rb"
copy "kuji.rb"
Dir.mkdir("omikuji_pkg") unless Dir.exist?("omikuji_pkg")
copy "neo9.json", "omikuji_pkg/neo9.json"

step "1 つの命令にまとめる", "mruby build omikuji.rb -o omikuji_pkg/omikuji"
step "動かす", "omikuji_pkg/omikuji neo9さん"
step "配るファイルにする", "pkg make omikuji_pkg"
puts "", "もらった人は  pkg install omikuji-1.0.n9p  で入れて、omikuji で動かします", "mruby は要りません"
