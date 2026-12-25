# SDL 2。名前は C と同じで、頭の SDL_ を省く:  SDL_Init は SDL.Init、SDL_INIT_VIDEO は SDL::INIT_VIDEO
#   C の説明がそのまま役に立つ: https://wiki.libsdl.org/SDL2/
require "neo9/clib"
require "neo9/api/sdl2"

module SDL
  extend Neo9::CLib
  extend Fiddle::Importer
  clib "SDL2", "SDL_"

  Rect = struct ["int x", "int y", "int w", "int h"]
  class Rect
    def self.[](x, y, w, h)
      r = malloc
      Neo9.poke(r.to_i, [x, y, w, h].pack("l4"))
      r
    end
  end

  # できごと。どの種類にもあるのは type だけで、ほかは種類に合うものを読む
  class Event
    attr_reader :to_ptr

    def initialize() @to_ptr = Fiddle::Pointer.malloc(56) end
    def u32(at) @to_ptr[at, 4].unpack1("L") end
    def i32(at) @to_ptr[at, 4].unpack1("l") end
    def type() u32(0) end
    def sym() i32(20) end              # KEYDOWN KEYUP: キー (SDL::SDLK_LEFT など。英数字は "a".ord)
    def scancode() i32(16) end
    def repeat() @to_ptr[13] end
    def text() @to_ptr[12, 32].split("\0")[0].to_s end     # TEXTINPUT
    def x() i32(20) end                # MOUSEMOTION MOUSEBUTTONDOWN MOUSEBUTTONUP
    def y() i32(24) end
    def button() @to_ptr[16] end       # MOUSEBUTTON: 1 左 2 中 3 右
    def state() u32(16) end            # MOUSEMOTION: 押しているボタン
    def wheel() i32(20) end            # MOUSEWHEEL: 向き
    def window_event() @to_ptr[12] end # WINDOWEVENT: SDL::WINDOWEVENT_RESIZED など
    def data1() i32(16) end
    def data2() i32(20) end
  end

  # たまっているできごとを順に渡す
  def self.each_event
    e = @event ||= Event.new
    yield e while PollEvent(e.to_ptr) != 0
  end

  # うまくいかなければ、SDL の言うわけを付けて例外にする
  def self.check(r)
    bad = r.is_a?(Fiddle::Pointer) ? r.null? : r < 0
    raise "SDL: #{GetError()}" if bad
    r
  end
end
