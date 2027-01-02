# run: mruby yachin.rb
# 端末からは  mruby /h0/PKG/r/samples/yachin.rb [自分の表.csv]
# 表のファイルを読んで、広さと駅からの遠さで、家賃がどう決まるかを見る
# 自分の表で試すときは、1 行目に 3 つの名前、2 行目からに 3 つの数字を、コンマで区切って書く
require "/h0/PKG/r/r.rb"
lines = File.read(ARGV[0] || "/h0/PKG/r/samples/yachin.csv").split("\n").map { |l| l.chomp("\r") }.reject { |l| l.empty? }
names = lines.shift.split(",")
x, y, z = lines.map { |l| l.split(",").map { |v| v.to_f } }.transpose

puts "#{z.size} 件   #{names[2]}の平均 #{R.mean(z).round(2)}"
puts "#{names[0]}との相関 #{R.cor(x, z).round(2)}   #{names[1]}との相関 #{R.cor(y, z).round(2)}"

# 計算は R。z = a + b x + c y に合う a b c
a, b, c = R.eval("coef(lm(c(#{z.join(",")}) ~ c(#{x.join(",")}) + c(#{y.join(",")})))")
sign = ->(v) { "#{v < 0 ? "-" : "+"} #{v.abs.round(2)}" }
puts "#{names[2]} = #{a.round(2)} #{sign.(b)} × #{names[0]} #{sign.(c)} × #{names[1]}"

# 図は neo9。引っぱると回る
R.plot3d("#{names[2]}を決めるもの", xlab: names[0], ylab: names[1], zlab: names[2]) do |g|
  g.points(x, y, z, 0xd03030)
  puts "あてはまりの良さ #{g.fit("lm").round(2)} (1 が最高)"
end
