# 税込みの値段を計算する。test/price_test.rb がこれを確かめる
def with_tax(price, rate = 10)
  raise ArgumentError, "値段は 0 以上です" if price < 0
  price + price * rate / 100
end

puts "1000 円は、税込みで #{with_tax(1000)} 円" if __FILE__ == $0
