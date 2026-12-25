# gfx: 窓、2D の絵、キー、マウス (help gfx)。  require "gfx"
#   Gfx.open("題", 400, 300);  Gfx.color(0xff7a45);  Gfx.disc(200, 150, 30);  Gfx.show
require "neo9/clib"
require "neo9/api/gfx"

module Gfx
  extend Neo9::CLib
  clib "gfx"

  # 窓を開く。開けなければ例外
  def self.open(title, w, h)
    r = clib_function("open").call(title, w, h)
    raise "窓を開けません (ERROR ##{-r})" if r < 0
    r
  end

  # 点の並び [x, y, x, y ...]
  def self.poly(xy) (@poly ||= clib_function("poly")).call(xy, xy.size / 2) end
  def self.polyline(xy) (@polyline ||= clib_function("polyline")).call(xy, xy.size / 2) end
  def self.down?(key) down(key.is_a?(String) ? key.ord : key) != 0 end

  # できごとを 1 つ: [種類, a, b, c]。なければ nil
  def self.event
    b = "\0" * 16
    (@event ||= clib_function("event")).call(b) != 0 ? b.unpack("l4") : nil
  end

  # 点をまとめて置く。0xRRGGBB の並びを width * height 個
  def self.blit(colors)
    pixels.[]=(0, colors.size * 4, colors.map { |c| 0xff000000 | (c & 0xff) << 16 | c & 0xff00 | c >> 16 & 0xff }.pack("L*"))
  end

  # Esc か × まで、毎コマくり返す
  def self.loop
    until down(27) != 0
      yield
      show
    end
    close
  end
end
