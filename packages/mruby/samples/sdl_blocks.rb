# 端末から: mruby /h0/PKG/mruby/samples/sdl_blocks.rb
# SDL2: ブロックくずし。マウスで板を動かし、押すと玉が出る。Esc で終わり
# 名前は C の SDL と同じで、頭の SDL_ を省く:  SDL_RenderClear は SDL.RenderClear
require "sdl2"

W, H = 480, 360
COLORS = [[255, 99, 88], [255, 176, 66], [250, 224, 90], [96, 208, 140], [90, 160, 255]]

SDL.check SDL.Init(SDL::INIT_VIDEO)
window = SDL.check SDL.CreateWindow("Ruby と SDL2", SDL::WINDOWPOS_CENTERED, SDL::WINDOWPOS_CENTERED, W, H, 0)
screen = SDL.check SDL.CreateRenderer(window, -1, SDL::RENDERER_PRESENTVSYNC)

fill = ->(rect, r, g, b) do
  SDL.SetRenderDrawColor(screen, r, g, b, 255)
  SDL.RenderFillRect(screen, rect)
end

wall = -> { (0...5).flat_map { |row| (0...10).map { |col| [SDL::Rect[col * 48 + 2, row * 20 + 30, 44, 16], COLORS[row]] } } }
blocks = wall.call
paddle = SDL::Rect[200, H - 24, 80, 10]
ball = SDL::Rect[0, 0, 10, 10]
x, y, vx, vy = 235.0, H - 40.0, 0.0, 0.0
running = true

while running
  SDL.each_event do |e|
    case e.type
    when SDL::QUIT then running = false
    when SDL::KEYDOWN then running = false if e.sym == SDL::SDLK_ESCAPE
    when SDL::MOUSEMOTION then paddle.x = (e.x - 40).clamp(0, W - 80)
    when SDL::MOUSEBUTTONDOWN then vx, vy = 2.6, -4.0 if vy == 0
    end
  end

  x = paddle.x + 35.0 if vy == 0
  x += vx
  y += vy
  vx = -vx if x < 0 || x > W - 10
  vy = -vy if y < 0
  if y > H                                  # 落とした
    y, vx, vy = H - 40.0, 0.0, 0.0
  end
  ball.x = x.to_i
  ball.y = y.to_i
  if vy > 0 && SDL.HasIntersection(ball, paddle) != 0
    vy = -vy
    vx = (x + 5 - paddle.x - 40) / 9
  end
  if (hit = blocks.find { |rect, _| SDL.HasIntersection(ball, rect) != 0 })
    blocks.delete(hit)
    vy = -vy
    blocks = wall.call if blocks.empty?
  end

  SDL.SetRenderDrawColor(screen, 18, 23, 42, 255)
  SDL.RenderClear(screen)
  blocks.each { |rect, color| fill.call(rect, *color) }
  fill.call(paddle, 220, 228, 255)
  fill.call(ball, 255, 255, 255)
  SDL.RenderPresent(screen)
end
SDL.Quit
