# run: mruby graph.rb
# 端末からは  mruby /h0/PKG/r/samples/graph.rb
# 2 次元のグラフ。1 つずつ窓に出る
require "/h0/PKG/r/r.rb"
tsuki = (1..12).to_a
kion = [5.4, 6.1, 9.4, 14.3, 18.8, 21.9, 25.7, 26.9, 23.3, 18.0, 12.5, 7.7]   # 作った数字
R.plot(tsuki, kion, type: "b", pch: 19, col: "red", main: "月ごとの気温", xlab: "月", ylab: "度")
R.barplot(kion, col: "skyblue", main: "月ごとの気温 (棒)")
R.hist(R.rnorm(1000), main: "ばらつきの形", xlab: "値", col: "gold")
