// SDL2 と OpenGL 3.3 の書き方のプログラム。1 点ずつ GPU で計算して、曲がった不思議な世界を描く
//   cc /h0/SAMPLES/shader.c -lSDL2 -lGL -o shader; shader       マウスで向きが変わる。Esc で終わり
// run: cc shader.c -lSDL2 -lGL -o shader; shader
#include <SDL.h>
#include <GL/gl.h>
#include <stdio.h>

static const char *VS =
    "#version 330 core\n"
    "const vec2 q[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));\n"
    "void main() { gl_Position = vec4(q[gl_VertexID], 0, 1); }\n";
static const char *FS =
    "#version 330 core\n"
    "layout(location = 0) out vec4 color;\n"
    "uniform vec3 size; uniform vec2 mouse;\n"
    "mat2 rot(float a) { float c = cos(a), s = sin(a); return mat2(c, -s, s, c); }\n"
    // 距離の関数: いちばん近い物までの長さ
    "float map(vec3 p) {\n"
    "  p.xy *= rot(p.z * 0.12);\n"
    "  vec3 q = abs(mod(p, 4.0) - 2.0);\n"
    "  float bars = min(min(max(q.x, q.y), max(q.y, q.z)), max(q.x, q.z)) - 0.22;\n"
    "  float ball = length(mod(p, 4.0) - 2.0) - 0.62 - 0.12 * sin(p.z * 2.0 + size.z * 3.0);\n"
    "  return min(bars, ball) * 0.8;\n"
    "}\n"
    "void main() {\n"
    "  vec2 uv = (gl_FragCoord.xy * 2.0 - size.xy) / size.y;\n"
    "  vec3 ro = vec3(0.0, 0.0, size.z * 2.2), rd = normalize(vec3(uv, 1.4));\n"
    "  rd.yz *= rot(-mouse.y); rd.xz *= rot(mouse.x);\n"
    "  float t = 0.05, d = 0.0; int i = 0;\n"
    "  for (; i < 90; i++) { d = map(ro + rd * t); if (d < 0.002 * t || t > 40.0) break; t += d; }\n"
    "  vec3 p = ro + rd * t, c = vec3(0.03, 0.04, 0.08);\n"
    "  if (t < 40.0) {\n"
    "    vec2 e = vec2(0.002, 0.0);\n"
    "    vec3 n = normalize(vec3(map(p + e.xyy) - map(p - e.xyy), map(p + e.yxy) - map(p - e.yxy), map(p + e.yyx) - map(p - e.yyx)));\n"
    "    vec3 base = 0.5 + 0.5 * cos(p.z * 0.25 + vec3(0.0, 2.1, 4.2));\n"
    "    float l = max(dot(n, normalize(vec3(0.4, 0.7, -0.6))), 0.0), ao = 1.0 - float(i) / 90.0;\n"
    "    c = base * (0.15 + 0.85 * l) * ao + pow(max(dot(reflect(rd, n), normalize(vec3(0.4, 0.7, -0.6))), 0.0), 40.0);\n"
    "    c = mix(c, vec3(0.03, 0.04, 0.08), 1.0 - exp(-t * 0.07));\n"
    "  }\n"
    "  color = vec4(pow(c, vec3(0.4545)), 1.0);\n"
    "}\n";

static GLuint compile(GLenum type, const char *s)
{
    GLuint id = glCreateShader(type);
    glShaderSource(id, 1, &s, NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) { char b[4000]; glGetShaderInfoLog(id, sizeof b, NULL, b); fprintf(stderr, "%s\n", b); exit(1); }
    return id;
}

int main(int argc, char *argv[])
{
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    int w = 720, h = 440;
    SDL_Window *win = SDL_CreateWindow("シェーダー", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!SDL_GL_CreateContext(win)) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    SDL_GL_SetSwapInterval(1);
    printf("OpenGL %s\n", glGetString(GL_VERSION));

    GLuint prog = glCreateProgram(), vao;
    glAttachShader(prog, compile(GL_VERTEX_SHADER, VS));
    glAttachShader(prog, compile(GL_FRAGMENT_SHADER, FS));
    glLinkProgram(prog);
    glUseProgram(prog);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    GLint size = glGetUniformLocation(prog, "size"), mouse = glGetUniformLocation(prog, "mouse");

    float mx = 0, my = 0;
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) { SDL_Quit(); return 0; }
            if (e.type == SDL_MOUSEMOTION) mx = (float)e.motion.x / w - 0.5f, my = (float)e.motion.y / h - 0.5f;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) w = e.window.data1, h = e.window.data2;
        }
        glViewport(0, 0, w, h);
        glUniform3f(size, w, h, SDL_GetTicks() / 1000.0f);
        glUniform2f(mouse, mx * 2, my * 2);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        SDL_GL_SwapWindow(win);
    }
}
