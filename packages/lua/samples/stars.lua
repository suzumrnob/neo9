-- 星の中を飛ぶ。マウスで向き、Esc で終わり
local W, H, N = 640, 400, 1500
gfx.open("Lua の星空", W, H)
local s = {}
for i = 1, N do s[i] = {math.random() * 2 - 1, math.random() * 2 - 1, math.random()} end
while gfx.down(gfx.K_ESC) == 0 do
  local cx, cy = W - gfx.mousex(), H - gfx.mousey()
  gfx.alpha(90); gfx.color(0x0A0E1E); gfx.bar(0, 0, W, H); gfx.alpha(255)
  for i = 1, N do
    local p = s[i]
    p[3] = p[3] - 0.006
    if p[3] <= 0.01 then p[1], p[2], p[3] = math.random() * 2 - 1, math.random() * 2 - 1, 1 end
    local x, y, b = cx + p[1] / p[3] * 200, cy + p[2] / p[3] * 200, math.floor(255 * (1 - p[3]))
    gfx.color(gfx.rgb(b, b, 255)); gfx.disc(x, y, 0.5 + (1 - p[3]) * 2)
  end
  gfx.show()
end
gfx.close()
