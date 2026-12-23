-- 速さをみる
local function fib(n) if n < 2 then return n end return fib(n - 1) + fib(n - 2) end
local t = os.clock()
print(_VERSION, fib(32), string.format("%.0f ミリ秒", (os.clock() - t) * 1000))
