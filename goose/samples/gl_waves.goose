// 端末から: goose /h0/PKG/goose/samples/gl_waves.goose
// OpenGL: 波のもよう。窓のすべての点の色を GPU が計算する。マウスの所から波が広がる。Esc で終わり
// extern "gl" と extern "gfx" で、モジュールの関数をそのまま呼ぶ
import std;

extern "gfx" {
    fn gfx_open(title: const u8&, w: i32, h: i32) -> i32 = "open";
    fn gfx_gl(samples: i32) -> i32 = "gl";     // この窓を OpenGL で描く
    fn gfx_show() = "show";
    fn gfx_close() = "close";
    fn gfx_down(key: i32) -> i32 = "down";
    fn gfx_mousex() -> i32 = "mousex";
    fn gfx_mousey() -> i32 = "mousey";
    fn gfx_time() -> f64 = "time";
}
extern "gl" {
    fn glCreateShader(kind: u32) -> u32;
    fn neo9ShaderSource(id: u32, source: const u8&);           // C の glShaderSource は番地の並びを取るので、短い形を使う
    fn glCompileShader(id: u32);
    fn glCreateProgram() -> u32;
    fn glAttachShader(program: u32, shader: u32);
    fn glLinkProgram(program: u32);
    fn glGetProgramiv(program: u32, what: u32, out: i32&);
    fn glGetProgramInfoLog(program: u32, size: i32, len: i32&, text: u8&);
    fn glUseProgram(program: u32);
    fn glGenVertexArrays(n: i32, id: u32&);
    fn glBindVertexArray(id: u32);
    fn glGetUniformLocation(program: u32, name: const u8&) -> i32;
    fn glUniform4f(at: i32, x: f32, y: f32, z: f32, w: f32);
    fn glDrawArrays(kind: u32, first: i32, count: i32);
}
const VERTEX_SHADER: u32 = 0x8B31;
const FRAGMENT_SHADER: u32 = 0x8B30;
const LINK_STATUS: u32 = 0x8B82;
const TRIANGLES: u32 = 4;

const W = 640;
const H = 400;

let vertex = """
#version 300 es
const vec2 q[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
void main() { gl_Position = vec4(q[gl_VertexID], 0, 1); }
""";
let fragment = """
#version 300 es
precision highp float;
uniform vec4 now;                          // マウスの場所、時刻、窓の高さ
out vec4 color;
void main() {
  vec2 p = gl_FragCoord.xy / now.w, m = now.xy / now.w;
  float h = 0.0;
  for (int i = 0; i < 5; i++) {
    float a = float(i) * 1.2566;
    vec2 c = m + 0.45 * vec2(cos(a + now.z * 0.3), sin(a + now.z * 0.3));
    h += sin(length(p - c) * 38.0 - now.z * 4.0);
  }
  h += 2.0 * sin(length(p - m) * 52.0 - now.z * 6.0);
  vec3 deep = vec3(0.04, 0.10, 0.28), light = vec3(0.35, 0.80, 0.95), foam = vec3(1.0, 0.95, 0.85);
  vec3 c = mix(deep, light, smoothstep(-4.0, 4.0, h));
  color = vec4(mix(c, foam, smoothstep(3.0, 6.0, h)), 1.0);
}
""";

fn compile(kind: u32, source: const u8[:]) -> u32 {
    let id = glCreateShader(kind);
    let text = str(source, "\0");
    neo9ShaderSource(id, text[0]);
    glCompileShader(id);
    return id;
}

fn main() {
    let title = "Goose と OpenGL\0";
    gfx_open(title[0], W, H);
    if gfx_gl(0) < 0 { print("このブラウザーでは OpenGL (WebGL2) が使えません"); return; }
    let program = glCreateProgram();
    glAttachShader(program, compile(VERTEX_SHADER, vertex));
    glAttachShader(program, compile(FRAGMENT_SHADER, fragment));
    glLinkProgram(program);
    var ok: i32 = 0;
    glGetProgramiv(program, LINK_STATUS, ok);
    if ok == 0 {
        var text: u8[>..] = [];
        text.resize(2000, 0);
        var len: i32 = 0;
        glGetProgramInfoLog(program, 2000, len, text[0]);
        print("シェーダーにまちがいがあります: ", text[..len]);
        return;
    }
    glUseProgram(program);
    var vao: u32 = 0;
    glGenVertexArrays(1, vao);
    glBindVertexArray(vao);
    let name = "now\0";
    let now = glGetUniformLocation(program, name[0]);
    while gfx_down(27) == 0 {
        glUniform4f(now, gfx_mousex(), H - gfx_mousey(), (gfx_time() / 1000.0) as f32, H);
        glDrawArrays(TRIANGLES, 0, 3);
        gfx_show();
    }
    gfx_close();
}
