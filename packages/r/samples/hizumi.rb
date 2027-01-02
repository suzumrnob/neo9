# run: mruby hizumi.rb
# 端末からは  mruby /h0/PKG/r/samples/hizumi.rb
# 測る回数 (サンプリング) を増やすと、方形波のひずみがどう減るかを、4 つ並べて見る
require "/h0/PKG/r/r.rb"
R.eval(<<'CODE')
par(mfrow = c(2, 2), mar = c(2.5, 2.5, 2.5, 1))
for (n in c(8, 16, 64, 256)) {
  v <- sign(round(sin(2*pi*(0:(n-1))/n), 9))       # 方形波を n 回測る
  f <- fft(v) / n                                   # 波に分ける
  k <- 1:(n/2 - 1); t <- seq(0, 1, length.out = 1601)
  y <- Re(f[1]) + 2 * sapply(t, function(s) sum(Re(f[k+1]) * cos(2*pi*k*s) - Im(f[k+1]) * sin(2*pi*k*s)))
  plot(t, sign(sin(2*pi*t)), type = "l", col = "gray70", ylim = c(-1.35, 1.35), xlab = "", ylab = "",
       main = paste0(n, " 回測る (波 ", n/4, " 個)"))
  lines(t, y, col = "red", lwd = 2)
  if (n <= 64) points((0:(n-1))/n, v, pch = 20)
}
CODE
