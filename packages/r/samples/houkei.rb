# run: mruby houkei.rb 32 ! mruby /h0/PKG/r/samples/fourier.rb 4
# 端末からは  mruby /h0/PKG/r/samples/houkei.rb [サンプリングの数] ! mruby /h0/PKG/r/samples/fourier.rb
# 方形波の 1 周期を、決まった数だけ等しい間隔で測って、CSV で出す
n = (ARGV[0] || 32).to_i
unless (4..1024).include?(n)
  $stderr.puts "houkei: サンプリングの数は 4 から 1024 で書いてください"
  exit 1
end
puts "時間,値"
n.times do |i|
  s = Math.sin(2 * Math::PI * i / n)
  puts "#{i.to_f / n},#{s.abs < 1e-9 ? 0 : s > 0 ? 1 : -1}"   # 切りかわる瞬間は、まん中の 0
end
