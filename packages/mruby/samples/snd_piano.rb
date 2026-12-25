# 端末から: mruby /h0/PKG/mruby/samples/snd_piano.rb
# SND (音): キーボードで弾くピアノ。A から K が白い鍵、W E T Y U が黒い鍵。Z で曲、Esc で終わり
require "gfx"
require "snd"

WHITE = { "A" => 0, "S" => 2, "D" => 4, "F" => 5, "G" => 7, "H" => 9, "J" => 11, "K" => 12 }
BLACK = { "W" => [1, 1], "E" => [3, 2], "T" => [6, 4], "Y" => [8, 5], "U" => [10, 6] }   # 音と、置く場所
SONG = "T132 L8 O4 CCGGAAG4 FFEEDDC4"

# ド (261.6 Hz) から半音いくつ上か
def hertz(n) 261.6256 * 2**(n / 12.0) end

8.times do |ch|
  Snd.wave(ch, Snd::W_TRIANGLE)
  Snd.vol(ch, 0.5)
end
held = {}
channel = 0

Gfx.open("Ruby のピアノ", 480, 240)
Gfx.loop do
  notes = WHITE.merge(BLACK) { |k, a, b| a }
  notes.each do |key, note|
    note = note[0] if note.is_a?(Array)
    down = Gfx.down?(key)
    if down && !held[key]
      Snd.tone(channel = (channel + 1) % 8, hertz(note), 450)
    end
    held[key] = down
  end
  Snd.play(SONG) if Gfx.key == "z".ord

  Gfx.clear(0x202840)
  Gfx.font(16, Gfx::F_BOLD)
  WHITE.keys.each_with_index do |key, i|
    Gfx.color(held[key] ? 0xffc27a : 0xf6f6f2)
    Gfx.round(i * 58 + 9, 20, 54, 200, 6)
    Gfx.color(0x445066)
    Gfx.text(i * 58 + 30, 190, key)
  end
  BLACK.each do |key, (note, place)|
    Gfx.color(held[key] ? 0xff7a45 : 0x181c2a)
    Gfx.round(place * 58 - 11, 20, 36, 120, 5)
    Gfx.color(0xb8c4e0)
    Gfx.text(place * 58 + 1, 112, key)
  end
end
