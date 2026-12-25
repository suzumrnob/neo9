# 端末から: mruby /h0/PKG/mruby/samples/gl_cube.rb
# OpenGL: 回る立方体。マウスで傾きが変わる。Esc で終わり
# 名前は C の OpenGL と同じで、頭の gl と GL_ を省く:  glDrawArrays は GL.DrawArrays
require "opengl"

VERTEX = <<GLSL
#version 300 es
layout(location = 0) in vec3 place;
layout(location = 1) in vec3 paint;
uniform vec3 turn;                          // 横と縦の向き、窓の縦横の比
out vec3 color;
void main() {
  float a = cos(turn.x), b = sin(turn.x), c = cos(turn.y), d = sin(turn.y);
  vec3 p = vec3(place.x * a + place.z * b, place.y, place.z * a - place.x * b);
  p = vec3(p.x, p.y * c - p.z * d, p.y * d + p.z * c);
  gl_Position = vec4(p.x / turn.z, p.y, -p.z * 0.2, 2.6 - p.z);
  color = paint * (0.75 + 0.25 * p.z);
}
GLSL
FRAGMENT = <<GLSL
#version 300 es
precision highp float;
in vec3 color;
out vec4 result;
void main() { result = vec4(color, 1.0); }
GLSL

# 6 つの面を、三角 2 つずつで作る。頂点は 場所 x y z と 色 r g b
PAINT = [[1.0, 0.45, 0.3], [0.3, 0.6, 1.0], [1.0, 0.8, 0.3], [0.4, 0.85, 0.55], [0.8, 0.5, 1.0], [0.95, 0.95, 1.0]]
CORNERS = [[-1, -1], [1, -1], [1, 1], [-1, -1], [1, 1], [-1, 1]]
points = []
3.times do |axis|
  [-1, 1].each_with_index do |side, i|
    CORNERS.each do |u, v|
      place = [0, 0, 0]
      place[axis] = side
      place[(axis + 1) % 3] = u
      place[(axis + 2) % 3] = v
      points.push(*place.map { |n| n * 0.7 }, *PAINT[axis * 2 + i])
    end
  end
end

GL.open("Ruby と OpenGL", 480, 360)
program = GL.program(VERTEX, FRAGMENT)
GL.UseProgram(program)
turn = GL.GetUniformLocation(program, "turn")
GL.BindVertexArray(GL.gen(:VertexArrays))
GL.BindBuffer(GL::ARRAY_BUFFER, GL.gen(:Buffers))
GL.data(GL::ARRAY_BUFFER, points)
GL.VertexAttribPointer(0, 3, GL::FLOAT, 0, 24, 0)     # 24 バイトごとに、場所
GL.VertexAttribPointer(1, 3, GL::FLOAT, 0, 24, 12)    # その 12 バイト目から、色
GL.EnableVertexAttribArray(0)
GL.EnableVertexAttribArray(1)
GL.Enable(GL::DEPTH_TEST)
GL.ClearColor(0.07, 0.09, 0.17, 1)

GL.loop do
  GL.Viewport(0, 0, Gfx.width, Gfx.height)
  GL.Clear(GL::COLOR_BUFFER_BIT | GL::DEPTH_BUFFER_BIT)
  GL.Uniform3f(turn, Gfx.time / 1000, Gfx.mousey / 120.0 - 1, Gfx.width.to_f / Gfx.height)
  GL.DrawArrays(GL::TRIANGLES, 0, points.size / 6)
end
