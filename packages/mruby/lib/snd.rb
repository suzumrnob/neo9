# snd: 音 (help snd)。  require "snd";  Snd.play("T120 L8 CDEFG");  Snd.wait
require "neo9/clib"
require "neo9/api/snd"

module Snd
  extend Neo9::CLib
  clib "snd"
  # 波形 (-1.0 から 1.0 の配列) を鳴らす。前の続きに並ぶ
  def self.pcm(samples, rate = 44100) (@pcm ||= clib_function("pcm")).call(samples, samples.size, rate) end
end
