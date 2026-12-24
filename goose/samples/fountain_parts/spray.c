/* fountain.goose の部品 (C): 粒を動かして光らせる。覚えている粒は、このモジュールの中にある */
// run: cc -sub spray.c -o /h0/CMDS/spray ; goose /h0/PKG/goose/samples/fountain.goose
#include <os9.h>
#include <math.h>
#include <stdlib.h>
#define N 20000
#define GRAVITY 0.035f          /* 数字を変えてみましょう */
#define LIFE 110
static struct { float x, y, vx, vy; int color, life; } p[N];
static int next;

EXPORT("emit") void emit(double x, double y, int color, int n) {
    while (n--) {
        float a = rand() % 6283 * 0.001f, v = 0.2f + rand() % 1000 * 0.0014f;
        p[next].x = x; p[next].y = y;
        p[next].vx = cosf(a) * v; p[next].vy = sinf(a) * v - 0.9f;
        p[next].color = color; p[next].life = LIFE - rand() % 40;
        next = (next + 1) % N;
    }
}

static unsigned add(unsigned a, int c, int k) {         /* 光を足す。255 で止める */
    unsigned r = (a >> 16 & 255) + ((c >> 16 & 255) * k >> 8), g = (a >> 8 & 255) + ((c >> 8 & 255) * k >> 8), b = (a & 255) + ((c & 255) * k >> 8);
    return (r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b);
}

/* Goose の u32[:] は、「場所と個数」の 2 つの引数になる */
EXPORT("step") int step(unsigned *px, int len, int w, int h, double mx, double my, double pull) {
    int alive = 0;
    for (int i = 0; i < len; i++) px[i] = (px[i] >> 1 & 0x7f7f7f) + (px[i] >> 2 & 0x3f3f3f) + (px[i] >> 3 & 0x1f1f1f);     /* 前の絵を少し暗くして残す */
    for (int i = 0; i < N; i++) {
        if (p[i].life <= 0) continue;
        p[i].life--;
        alive++;
        if (pull > 0) {
            float dx = mx - p[i].x, dy = my - p[i].y, d = sqrtf(dx * dx + dy * dy) + 20;
            p[i].vx += dx / d * 0.22f; p[i].vy += dy / d * 0.22f;
        }
        p[i].vy += GRAVITY;
        p[i].x += p[i].vx; p[i].y += p[i].vy;
        int x = p[i].x, y = p[i].y, k = 40 + p[i].life * 2;
        if (x < 1 || y < 1 || x >= w - 1 || y >= h - 1) continue;
        unsigned *q = px + y * w + x;
        q[0] = add(q[0], p[i].color, k);
        q[1] = add(q[1], p[i].color, k / 3); q[-1] = add(q[-1], p[i].color, k / 3);
        q[w] = add(q[w], p[i].color, k / 3); q[-w] = add(q[-w], p[i].color, k / 3);
    }
    return alive;
}
