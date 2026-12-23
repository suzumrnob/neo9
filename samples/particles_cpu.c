// particles.c と同じ粒の動きを、WebGPU を使わず CPU だけで計算して描く。速さは、窓の題に出る「コマ/秒」で比べる
//   cc particles_cpu.c; particles_cpu        (オプションは要らない。particles_cpu 個数 でも始められる)
// ↑↓ で数を 2 倍、半分に。マウスに集まり、押すと散る。Esc で終わり
#include <gfx.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 960
#define H 600
#define MAX 4000000
typedef struct { float x, y, vx, vy; } P;
static P *p;                                            // 大きな場所は、始まってから malloc で取る
static float (*light)[3];                               // 重なった粒の光を足していく所

static float rnd(unsigned n) { unsigned x = n * 747796405u + 2891336453u; x = ((x >> ((x >> 28) + 4)) ^ x) * 277803737u; return ((x >> 22) ^ x) / 4294967295.0f; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static void init(int n) {
    for (int i = 0; i < n; i++) {
        float a = rnd(i) * 6.2831853f, r = sqrtf(rnd(i + 77777777u)) * 0.9f;
        p[i] = (P){ cosf(a) * r, sinf(a) * r, -sinf(a) * 0.5f, cosf(a) * 0.5f };
    }
}

// particles.c のシェーダー go と同じ計算。GPU は何千個も同時に、ここでは 1 つずつ順に進める
static void go(int n, float mx, float my, int push, float time, float dt) {
    for (int i = 0; i < n; i++) {
        P o = p[i];
        float dx = mx - o.x, dy = my - o.y, l = sqrtf(dx * dx + dy * dy), h = rnd(i + 33333333u), k = rnd(i + 55555555u), ux, uy, wx, wy;
        if (l > 0.001f) { ux = dx / l; uy = dy / l; } else { ux = cosf(h * 6.2831853f); uy = sinf(h * 6.2831853f); }
        if (push) {
            float s = -(0.6f + 2.4f * k) * fmaxf(0, 1 - l / 2.6f);
            wx = ux * s; wy = uy * s;
        } else {
            float r = 0.06f + 0.8f * sqrtf(h), arm = sinf(2 * atan2f(dy, dx) + 9 * r + time * 0.8f);
            float in = clampf((l - r * (1 + 0.2f * arm)) * 3, -1.5f, 2.5f), turn = 0.5f / (0.35f + r);
            wx = ux * in - uy * turn; wy = uy * in + ux * turn;
        }
        float f = 1 - expf(-dt * (1.5f + 4 * k + 4 * push));
        o.vx += (wx - o.vx) * f; o.vy += (wy - o.vy) * f;
        o.x += o.vx * dt; o.y += o.vy * dt;
        p[i] = o;
    }
}

static void draw(int n, float gain) {
    unsigned *px = gfx_pixels();
    memset(light, 0, W * H * sizeof *light);
    for (int i = 0; i < n; i++) {
        float x = (p[i].x * H / W + 1) * (W / 2), y = (1 - p[i].y) * (H / 2);
        if (!(x >= 0 && x < W && y >= 0 && y < H)) continue;
        float s = clampf((sqrtf(p[i].vx * p[i].vx + p[i].vy * p[i].vy) - 0.35f) * 1.1f, 0, 1), *c = light[(int)y * W + (int)x];
        c[0] += (0.12f + 0.88f * s) * gain; c[1] += (0.3f + 0.15f * s) * gain; c[2] += (1 - 0.88f * s) * gain;
    }
    for (int i = 0; i < W * H; i++) {
        int r = fminf(light[i][0] + 0.01f, 1) * 255, g = fminf(light[i][1] + 0.015f, 1) * 255, b = fminf(light[i][2] + 0.04f, 1) * 255;
        px[i] = 0xff000000u | b << 16 | g << 8 | r;
    }
}

int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 1000000, quit = 0;
    n = n < 1 ? 1 : n > MAX ? MAX : n;
    p = malloc(MAX * sizeof *p); light = malloc(W * H * sizeof *light);
    if (!p || !light) { puts("メモリーが足りません"); return 1; }
    float mx = 0, my = 0;
    double busy = 0;
    char s[120];
    gfx_open("粒 (CPU)", W, H); gfx_keepopen(1); gfx_fps(0);
    init(MAX);
    double start = gfx_time(), last = start;
    while (!quit) {
        GEvent ev;
        while (gfx_event(&ev)) {
            if (ev.type == EV_CLOSE || (ev.type == EV_KEY && ev.a == K_ESC)) quit = 1;
            if (ev.type == EV_KEY && ev.a == K_UP) n = n > MAX / 2 ? MAX : n * 2;
            if (ev.type == EV_KEY && ev.a == K_DOWN) n = n > 1 ? n / 2 : 1;
        }
        if (gfx_mousex() >= 0) { mx = (gfx_mousex() * 2.f / W - 1) * W / H; my = 1 - gfx_mousey() * 2.f / H; }
        double now = gfx_time();
        float dt = fmin((now - last) / 1000, 0.05);
        last = now;
        go(n, mx, my, gfx_mouseb() ? 1 : 0, (now - start) / 1000, dt);
        draw(n, clampf(90000.f / n, 0.02f, 0.8f));
        double t = gfx_time() - now;
        busy = busy ? busy + (t - busy) * 0.1 : t;
        gfx_color(0xffffff);
        snprintf(s, sizeof s, "%d 個  CPU の計算と絵 %.0f ミリ秒   ↑↓ 数  Esc 終わり", n, busy);
        gfx_text(10, 8, s);
        gfx_show();
    }
    gfx_close();
    return 0;
}
