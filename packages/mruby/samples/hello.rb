# run: mruby hello.rb neo9
# ファイルを動かす見本。あいさつ、くり返し、エラーの受け止め、neo9 の命令
name = ARGV[0] || "みなさん"
puts "こんにちは、#{name}さん"

%w(月 火 水 木 金 土 日).each_with_index do |day, i|
  puts "#{i + 1} 日目は#{day}曜日" if i < 3
end

def share(yen, people)
  yen / people
rescue ZeroDivisionError
  "人数が 0 なので分けられません"
end

puts "1000 円を 4 人で: #{share(1000, 4)}"
puts "1000 円を 0 人で: #{share(1000, 0)}"

files = `dir /h0/SAMPLES`.split
puts "/h0/SAMPLES には #{files.size} 個のファイルがあります"
