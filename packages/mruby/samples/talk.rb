# run: mirb talk.rb
# 会話の見本。mirb は 1 行ごとに、答えを => のあとに出す。
# 端末で mirb と打てば、自分で 1 行ずつ試せる (exit で終わり)
1 + 2
name = "neo9"
name.upcase
name * 3
[3, 1, 2].sort
(1..10).select { |n| n.even? }
price = { "りんご" => 120, "みかん" => 80 }
price["りんご"] + price["みかん"]
price.map { |fruit, yen| "#{fruit}は#{yen}円" }
2 ** 100
`echo neo9 の命令も呼べます`
nil.size
