// OpenGL ES 3.0 をそのまま使う見本。  cc /h0/SAMPLES/cube.c -lGL -o cube; cube
// run: cc cube.c -lGL -o cube; cube
// 窓は gfx で開き、gfx_gl で「GPU で描く窓」にする。シェーダーは、パソコンやスマホのものと同じ書き方
#include <GLES3/gl3.h>
#include <gfx.h>

static const char *VS =
    "#version 300 es\n"
    "layout(location=0) in vec3 p; layout(location=1) in vec3 n;"
    "uniform mat4 m, v; out vec3 nn, w;"
    "void main(){ vec4 q = m * vec4(p, 1); w = q.xyz; nn = mat3(m) * n; gl_Position = v * q; }";
static const char *FS =
    "#version 300 es\n"
    "precision highp float; in vec3 nn, w; out vec4 c; uniform vec3 eye; uniform float t;"
    "void main(){ vec3 n = normalize(nn), l = normalize(vec3(.4, .8, .6)), h = normalize(l + normalize(eye - w));"
    " vec3 k = .55 + .45 * cos(t + w.yzx * 1.4 + vec3(0, 2, 4));"
    " c = vec4(k * (.18 + .82 * max(dot(n, l), 0.)) + pow(max(dot(n, h), 0.), 60.) * .7, 1); }";

static GLuint shader(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, 0);
    glCompileShader(s);
    int ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[2000]; glGetShaderInfoLog(s, 2000, 0, log); puts(log); exit(1); }
    return s;
}

int main(void)
{
    gfx_open("OpenGL ES 3.0", 720, 480);
    if (gfx_gl(4) < 0) { puts("このブラウザーでは WebGL2 が使えません"); return 1; }
    printf("%s\n%s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    GLuint prog = glCreateProgram();
    glAttachShader(prog, shader(GL_VERTEX_SHADER, VS));
    glAttachShader(prog, shader(GL_FRAGMENT_SHADER, FS));
    glLinkProgram(prog);
    glUseProgram(prog);

    // 立方体: 6 つの面、それぞれ 2 つの三角形
    float vtx[36 * 6], *o = vtx;
    for (int f = 0; f < 6; f++) {
        static const int q[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
        int a = f / 2, s = f % 2 ? 1 : -1;
        for (int i = 0; i < 6; i++) {
            float p[3];
            p[a] = s; p[(a + 1) % 3] = q[i][0] * s; p[(a + 2) % 3] = q[i][1];
            for (int k = 0; k < 3; k++) *o++ = p[k];
            for (int k = 0; k < 3; k++) *o++ = k == a ? s : 0;
        }
    }
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof vtx, vtx, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, 24, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, 0, 24, (void *)12);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    int um = glGetUniformLocation(prog, "m"), uv = glGetUniformLocation(prog, "v"), ut = glGetUniformLocation(prog, "t");
    glUniform3f(glGetUniformLocation(prog, "eye"), 0, 0, 5);
    while (gfx_key() != 27) {
        float t = gfx_time() / 1000, f = 1 / tanf(.45f), a = 720.f / 480, n = .1f, r = 50;
        float cx = cosf(t * .7f), sx = sinf(t * .7f), cy = cosf(t), sy = sinf(t);
        float m[16] = {cy, sx * sy, -cx * sy, 0,  0, cx, sx, 0,  sy, -sx * cy, cx * cy, 0,  0, 0, 0, 1};
        float v[16] = {f / a, 0, 0, 0,  0, f, 0, 0,  0, 0, (r + n) / (n - r), -1,  0, 0, 5 * (r + n) / (r - n) + 2 * r * n / (n - r), 5};
        glClearColor(.07f, .09f, .15f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniformMatrix4fv(um, 1, 0, m);
        glUniformMatrix4fv(uv, 1, 0, v);
        glUniform1f(ut, t);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        // 2D の絵は、3D の上に重なる
        gfx_clear(-1);
        gfx_color(0xffffff);
        gfx_font(16, 0);
        gfx_text(16, 28, "3D の上に、いつもの gfx の文字");
        gfx_show();
    }
}
