# run: mirb kaiwa.rb
# 端末からは  mirb /h0/PKG/r/samples/kaiwa.rb
# 会話の見本。Ruby の配列を、そのまま R に渡して答えをもらう
# 端末で mirb と打てば、同じことを自分で 1 行ずつ試せる (exit で終わり)
require "/h0/PKG/r/r.rb"
x = [1, 2, 3, 4, 5]
y = [2.1, 3.9, 6.2, 7.8, 10.1]
# R の関数を、R.名前 で呼ぶ
R.mean(x)
R.sd(y)
R.cor(x, y)
R.quantile(y, [0.25, 0.75])
# 名前に点がある関数は R.call で
puts R.call("t.test", x, y)
# R の式をそのまま。mtcars は R に入っている車の表
R.eval("coef(lm(mpg ~ wt, mtcars))")
# まちがえても、会話は続く
R.nothing(1)
R.median(y)
