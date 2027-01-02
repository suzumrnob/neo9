# run: mruby /h0/PKG/r/samples/houkei.rb 32 ! mruby fourier.rb 4
# 端末からは  mruby /h0/PKG/r/samples/houkei.rb 32 ! mruby /h0/PKG/r/samples/fourier.rb [重ねる波の数]
# 1 周期ぶんの波 (CSV: 時間,値) を読んで、sin と cos に分け、少しずつ足して元の形に戻していく
require "/h0/PKG/r/r.rb"
terms = (ARGV[0] || 4).to_i
v = $stdin.read.split("\n").drop(1).map { |l| l.split(",")[1].to_f }
n = v.size
if n < 4
  $stderr.puts "fourier: 時間,値 の CSV を、パイプか < で渡してください"
  exit 1
end

# 分けるのは R の fft。k 番目の波は a cos(kwt) + b sin(kwt)
f = R.eval("f <- fft(c(#{v.join(",")})); c(Re(f), Im(f))")
waves = (1..n / 2).map { |k| c = 2 * k == n ? 1.0 : 2.0; [k, c * f[k] / n, -c * f[n + k] / n] }
waves = waves.reject { |k, a, b| Math.sqrt(a * a + b * b) < 1e-6 }
mean = f[0] / n
shown = waves.first(terms)
puts "#{n} 回測ったので、#{n / 2} 倍の細かさの波まで分けられます。見つかった波は #{waves.size} 個"
part = ->(x, name) { x.abs < 1e-6 ? "" : " #{x < 0 ? "-" : "+"} #{x.abs.round(3)} #{name}" }
siki = shown.map { |k, a, b| w = k == 1 ? "wt" : "#{k}wt"; part.(a, "cos #{w}") + part.(b, "sin #{w}") }.join
puts "y = " + (siki[0, 3] == " + " ? siki[3..-1] : siki) + (waves.size > shown.size ? " + ..." : "")

# 図 1 (2 次元、R): 分けた波と、それを足した波を重ねる
list = ->(i) { "c(" + shown.map { |w| w[i] }.join(",") + ")" }
R.eval(<<"CODE")
t <- seq(0, 1, length.out = 801)
k <- #{list.(0)}; a <- #{list.(1)}; b <- #{list.(2)}
w <- sapply(seq_along(k), function(i) a[i] * cos(2*pi*k[i]*t) + b[i] * sin(2*pi*k[i]*t))
y <- #{mean} + rowSums(w)
matplot(t, w, type = "l", lty = 1, col = hcl.colors(length(k), "Dark 3"), ylim = range(w, y) * 1.1,
        xlab = "時間 (1 周期)", ylab = "", main = "#{shown.size} 個の波を足すと (黒)")
lines(t, y, lwd = 3)
points((0:#{n - 1}) / #{n}, c(#{v.join(",")}), pch = 20, col = "gray50")
CODE

# 図 2 (3 次元、neo9): 奥へ行くほど、足した波の数が増える
most = [waves.size, 24].min
if most > 1
  xs = (0..240).map { |i| i / 240.0 }
  sum = xs.map { mean }
  rows = waves.first(most).map do |k, a, b|
    sum = xs.each_with_index.map { |x, i| r = 2 * Math::PI * k * x; sum[i] + a * Math.cos(r) + b * Math.sin(r) }
  end
  R.plot3d("波を足していくと", xlab: "時間", ylab: "足した数", zlab: "") { |g| g.surface(xs, (1..most).to_a, rows.flatten) }
end
