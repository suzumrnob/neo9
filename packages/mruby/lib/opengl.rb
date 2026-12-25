# OpenGL ES 3.0。名前は C と同じで、頭の gl と GL_ を省く:  glClear は GL.Clear、GL_TRIANGLES は GL::TRIANGLES
#   窓は  GL.open("題", 640, 400)  (gfx の窓) か、SDL.GL_CreateContext で
require "neo9/clib"
require "neo9/api/gl"
require "gfx"

module GL
  extend Neo9::CLib
  clib "gl", "gl", "GL_"

  # gfx の窓を、OpenGL で描く窓として開く。2D の文字などは 3D の上に重なる
  def self.open(title, w, h, samples = 4)
    Gfx.open(title, w, h)
    raise "このブラウザーでは OpenGL (WebGL2) が使えません" if Gfx.gl(samples) < 0
  end

  def self.loop(&b) Gfx.loop(&b) end

  # 番号を 1 つ作る: GL.gen(:Buffers)  GL.gen(:VertexArrays)  GL.gen(:Textures)
  def self.gen(kind)
    id = [0]
    __send__("Gen#{kind}", 1, id)
    id[0]
  end

  def self.info(what, id, status)
    ok = [0]
    __send__("Get#{what}iv", id, status, ok)
    return if ok[0] != 0
    b = "\0" * 2000
    __send__("Get#{what}InfoLog", id, b.bytesize, nil, b)
    raise "シェーダーにまちがいがあります\n" + b.split("\0")[0].to_s
  end

  def self.shader(type, source)
    id = CreateShader(type)
    source += "\0"
    ShaderSource(id, 1, [Neo9.address(source)], nil)
    CompileShader(id)
    info(:Shader, id, COMPILE_STATUS)
    id
  end

  # 頂点とフラグメントのシェーダーから、プログラムを作る
  def self.program(vertex, fragment)
    id = CreateProgram()
    AttachShader(id, shader(VERTEX_SHADER, vertex))
    AttachShader(id, shader(FRAGMENT_SHADER, fragment))
    LinkProgram(id)
    info(:Program, id, LINK_STATUS)
    id
  end

  # 数の配列を f32 にして、バッファーに入れる
  def self.data(target, floats, usage = STATIC_DRAW)
    s = floats.is_a?(String) ? floats : floats.pack("e*")
    BufferData(target, s.bytesize, s, usage)
  end
end
