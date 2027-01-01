require "/h0/PKG/r/r.rb"
x = [1, 2, 3, 4, 5, 6]
y = [2.1, 3.9, 6.2, 7.8, 10.1, 12.2]
p R.mean(x)
p R.sd(y)
p R.cor(x, y)
p R.quantile(y, [0.25, 0.75])
p R.eval("coef(lm(mpg ~ wt, mtcars))")
puts R.call("t.test", x, y)
p R.toupper("neo9 \"q\"")
big = (1..10000).map { |i| i * 0.5 }
t = Time.now; p R.mean(big); puts "10000 in  #{((Time.now - t) * 1000).round} ms"
t = Time.now; p R.sort(big).size; puts "10000 io  #{((Time.now - t) * 1000).round} ms"
t = Time.now; 200.times { R.mean(x) }; puts "200 calls #{((Time.now - t) * 1000).round} ms"
R.plot(x, y, main: "KYU", pch: 19, col: "red")
puts "plot ok"
