require "/h0/PKG/r/r.rb"
n = 3000
x = (0...n).map { |i| (i * 7919 % n) * 10.0 / n }
y = (0...n).map { |i| (i * 104729 % n) * 10.0 / n }
z = (0...n).map { |i| Math.sin(x[i]) * 3 + y[i] * 0.5 + Math.sin(i * 1.3) }
t = Time.now
R.plot3d("3000 個の点となめらかな面") { |g| g.points(x, y, z); puts "r2 #{g.fit("loess")}" }
puts "#{((Time.now - t) * 1000).round} ms"
R.plot3d("波") { |g| g.surface(-3..3, -3..3) { |a, b| Math.sin(a) * Math.cos(b) } }
