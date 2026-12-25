# g3: やさしい 3D (help g3)。窓を閉じる、キー、文字は gfx のものを使う。  require "g3"
require "gfx"
require "neo9/api/g3"

module G3
  extend Neo9::CLib
  clib "g3"

  # 窓を開く。開けなければ例外
  def self.open(title, w, h)
    r = clib_function("open").call(title, w, h)
    raise "3D の窓を開けません (ERROR ##{-r})。このブラウザーで WebGL2 が使えるかを確かめてください" if r < 0
    r
  end

  # Esc か × まで、毎コマくり返す
  def self.loop
    until Gfx.down(27) != 0
      yield
      show
    end
    Gfx.close
  end

  # 向きと場所を覚えて、終わったら戻す
  def self.keep
    push
    yield
    pop
  end
end
