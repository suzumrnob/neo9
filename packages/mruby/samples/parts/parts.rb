# run: mruby /h0/PKG/mruby/samples/parts/make.rb
# 部品の見本。流れは Ruby で書き、重い計算だけを Goose に任せる
require "fiddle/import"

module Fast
  extend Fiddle::Importer
  dlload "fast"                                  # fast.goose で作った部品
  extern "fn count_primes(n: i32) -> i32"        # fast.goose の行を、そのまま写す
  extern "fn mean(v: const f64[:]) -> f64"
  extern "fn sort_down(v: f64[:])"
  extern "fn shout(text: const u8[:]) -> const u8[:]"
end

# 同じ計算を Ruby で書いたもの
def count_primes(n)
  (2...n).count do |i|
    d = 2
    d += 1 while d * d <= i && i % d != 0
    d * d > i
  end
end

def time
  start = Time.now
  answer = yield
  [answer, ((Time.now - start) * 1000).round(1)]
end

n = 50_000
answer, ms = time { count_primes(n) }
puts "#{n} より小さい素数   Ruby  #{answer} 個 #{ms} ミリ秒"
answer, ms = time { Fast.count_primes(n) }
puts "                       Goose #{answer} 個 #{ms} ミリ秒"

scores = [72, 95, 58, 88, 67]
puts "平均 #{Fast.mean(scores)}"
Fast.sort_down(scores)                           # 配列の中身が並べかわる
puts "大きい順 #{scores}"
puts Fast.shout("hello from goose")
