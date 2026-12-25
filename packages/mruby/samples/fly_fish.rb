# 端末から: mruby /h0/PKG/mruby/samples/fly_fish.rb
# 端末の上を、魚の群れが数秒だけ泳ぐ。キーもマウスも端末に届く。
# mruby build fly_fish.rb で命令にして startup に書けば、起動のときに泳ぐ
require "gfx"

SECONDS = 8.0
COLORS = [0xff7a45, 0xffc145, 0x5cc8ff, 0xff8fb4, 0x8fe388]

Fish = Struct.new(:lag, :depth, :size, :color) do
  # 時刻 t の魚を描く
  def draw(t, width, height, unit)
    s = size * unit
    x = t / SECONDS * (width + 700 * unit) - lag * unit
    y = height * depth + Math.sin(t * 2 + lag) * 14 * unit
    tail = Math.sin(t * 14 + lag) * 9 * s

    Gfx.color(color)
    Gfx.tri(x - 20 * s, y, x - 44 * s, y - 15 * s + tail, x - 44 * s, y + 15 * s + tail)
    Gfx.tri(x - 6 * s, y - 12 * s, x + 8 * s, y - 12 * s, x - 14 * s, y - 25 * s)
    Gfx.ellipse(x, y, 28 * s, 15 * s)
    Gfx.alpha(120)
    Gfx.color(0xffffff)
    Gfx.ellipse(x + 2 * s, y + 6 * s, 18 * s, 6 * s)
    Gfx.alpha(255)
    Gfx.disc(x + 16 * s, y - 3 * s, 5 * s)
    Gfx.color(0x101828)
    Gfx.disc(x + 17.5 * s, y - 3 * s, 2.6 * s)
  end
end

school = (0...14).map do |i|
  Fish.new(30 + rand(560), 0.15 + rand * 0.7, 0.6 + rand * 0.6, COLORS[i % COLORS.size])
end

# open の代わりに overlay。大きさは端末と同じになる
if Gfx.overlay < 0
  puts "端末の画面がないので、泳がせません"
else
  start = Gfx.time
  while (t = (Gfx.time - start) / 1000) < SECONDS
    Gfx.clear(-1) # 透明に戻す
    school.each { |fish| fish.draw(t, Gfx.width, Gfx.height, Gfx.unit) }
    Gfx.show
  end
  Gfx.close
end
