# run: calc /h0/PKG/calc/samples/kaimono.csv ! mruby /h0/PKG/calc/samples/takai.rb
# calc の窓で数を直して閉じると、答えの入った表が届く。金額の多い順に棒で出す
rows = $stdin.read.split("\n").map { |l| l.split(",") }
items = rows[1..-1].reject { |r| r[1].to_s.empty? }.sort_by { |r| -r[3].to_f }
most = items.map { |r| r[3].to_f }.max
items.each { |r| puts "#{"#" * (r[3].to_f / most * 30).round} #{r[0]} #{r[3]} 円" }
