# 端末から: mruby /h0/PKG/mruby/samples/gfx_clock.rb
# GFX (窓と 2D の絵): 針の時計。Esc で終わり
require "gfx"

SIZE = 360
MID = SIZE / 2

# 12 時を 0 として、1 周を 1.0 で数えた向きの点
def point(turn, length)
  a = (turn - 0.25) * 2 * Math::PI
  [MID + Math.cos(a) * length, MID + Math.sin(a) * length]
end

def hand(turn, length, width, color)
  Gfx.color(color)
  Gfx.pen(width)
  Gfx.line(MID, MID, *point(turn, length))
end

Gfx.open("Ruby の時計", SIZE, SIZE)
Gfx.loop do
  now = Time.now
  second = now.sec + now.usec / 1_000_000.0
  minute = now.min + second / 60
  hour = now.hour % 12 + minute / 60

  Gfx.clear(0x12172a)
  Gfx.color(0x1e2747)
  Gfx.disc(MID, MID, 165)
  Gfx.color(0xffffff)
  Gfx.font(22, Gfx::F_BOLD)
  (1..12).each do |n|
    x, y = point(n / 12.0, 138)
    Gfx.text(x - Gfx.textw(n.to_s) / 2, y - 14, n.to_s)
  end
  hand(hour / 12, 80, 9, 0xffffff)
  hand(minute / 60, 118, 5, 0x9fc4ff)
  hand(second / 60, 128, 2, 0xff7a45)
  Gfx.disc(MID, MID, 7)
end
