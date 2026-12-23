// particles_cpu.c と同じ計算を、スレッドで手分けする。←→ でスレッドの数を変えると、速さの違いがその場で分かる
//   cc particles_mt.c -pthread -o particles_mt; particles_mt        (particles_mt 個数 スレッドの数 でも始められる)
// run: cc particles_mt.c -pthread -o particles_mt; particles_mt
// ↑↓ で数を 2 倍、半分に。マウスに集まり、押すと散る。Esc で終わり
#include <gfx.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define W 960
#define H 600
#define MAX 4000000
#define TMAX 16                                         // スレッドの数の上限 (main も 1 本と数える)
typedef struct { float x, y, vx, vy; } P;
static P *p;                                            // 大きな場所は、始まってから malloc で取る
static float (*light)[W * H][3];                        // 光を足していく所。取り合いにならないよう、スレッドごとに持つ

// 今回のコマの仕事。main が書き、全員が読む
static int n = 1000000, T, push;
static float mx, my, now_s, dt, gain;
static unsigned *px;

static float rnd(unsigned n) { unsigned x = n * 747796405u + 2891336453u; x = ((x >> ((x >> 28) + 4)) ^ x) * 277803737u; return ((x >> 22) ^ x) / 4294967295.0f; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static void init(int a, int b) {
    for (int i = a; i < b; i++) {
        float a = rnd(i) * 6.2831853f, r = sqrtf(rnd(i + 77777777u)) * 0.9f;
        p[i] = (P){ cosf(a) * r, sinf(a) * r, -sinf(a) * 0.5f, cosf(a) * 0.5f };
    }
}

// a 番から b 番の手前までの粒を動かす (計算は particles_cpu.c と同じ)
static void go(int a, int b) {
    for (int i = a; i < b; i++) {
        P o = p[i];
        float dx = mx - o.x, dy = my - o.y, l = sqrtf(dx * dx + dy * dy), h = rnd(i + 33333333u), k = rnd(i + 55555555u), ux, uy, wx, wy;
        if (l > 0.001f) { ux = dx / l; uy = dy / l; } else { ux = cosf(h * 6.2831853f); uy = sinf(h * 6.2831853f); }
        if (push) {
            float s = -(0.6f + 2.4f * k) * fmaxf(0, 1 - l / 2.6f);
            wx = ux * s; wy = uy * s;
        } else {
            float r = 0.06f + 0.8f * sqrtf(h), arm = sinf(2 * atan2f(dy, dx) + 9 * r + now_s * 0.8f);
            float in = clampf((l - r * (1 + 0.2f * arm)) * 3, -1.5f, 2.5f), turn = 0.5f / (0.35f + r);
            wx = ux * in - uy * turn; wy = uy * in + ux * turn;
        }
        float f = 1 - expf(-dt * (1.5f + 4 * k + 4 * push));
        o.vx += (wx - o.vx) * f; o.vy += (wy - o.vy) * f;
        o.x += o.vx * dt; o.y += o.vy * dt;
        p[i] = o;
    }
}

// a 番から b 番の手前までの粒の光を、自分の場所に足す
static void add(int a, int b, float (*l)[3]) {
    memset(l, 0, sizeof light[0]);
    for (int i = a; i < b; i++) {
        float x = (p[i].x * H / W + 1) * (W / 2), y = (1 - p[i].y) * (H / 2);
        if (!(x >= 0 && x < W && y >= 0 && y < H)) continue;
        float s = clampf((sqrtf(p[i].vx * p[i].vx + p[i].vy * p[i].vy) - 0.35f) * 1.1f, 0, 1), *c = l[(int)y * W + (int)x];
        c[0] += (0.12f + 0.88f * s) * gain; c[1] += (0.3f + 0.15f * s) * gain; c[2] += (1 - 0.88f * s) * gain;
    }
}

// 全員の光を合わせて、点 a から b の手前までの色を決める
static void mix(int a, int b) {
    for (int i = a; i < b; i++) {
        float r = 0.01f, g = 0.015f, u = 0.04f;
        for (int t = 0; t < T; t++) { r += light[t][i][0]; g += light[t][i][1]; u += light[t][i][2]; }
        px[i] = 0xff000000u | (int)(fminf(u, 1) * 255) << 16 | (int)(fminf(g, 1) * 255) << 8 | (int)(fminf(r, 1) * 255);
    }
}

// ----- 手分け -----  main が合図を出すと、T 本がそれぞれ自分の分をして、全員が終わるまで main は待つ
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t start = PTHREAD_COND_INITIALIZER, fin = PTHREAD_COND_INITIALIZER;
static int job, turn, left;

static void part(int t) {
    int a = (long long)n * t / T, b = (long long)n * (t + 1) / T;
    if (job == 0) init((long long)MAX * t / T, (long long)MAX * (t + 1) / T);
    if (job == 1) { go(a, b); add(a, b, light[t]); }
    if (job == 2) mix(W * H * t / T, W * H * (t + 1) / T);
}

static void *worker(void *arg) {
    int t = (int)arg, seen = 0;
    for (;;) {
        pthread_mutex_lock(&mu);
        while (turn == seen) pthread_cond_wait(&start, &mu);
        seen = turn;
        pthread_mutex_unlock(&mu);
        if (t >= T) continue;                           // 今は休み
        part(t);
        pthread_mutex_lock(&mu);
        if (!--left) pthread_cond_signal(&fin);
        pthread_mutex_unlock(&mu);
    }
}

static void all(int j) {
    pthread_mutex_lock(&mu);
    job = j; left = T - 1; turn++;
    pthread_cond_broadcast(&start);
    pthread_mutex_unlock(&mu);
    part(0);                                            // main も 1 人分働く
    pthread_mutex_lock(&mu);
    while (left) pthread_cond_wait(&fin, &mu);
    pthread_mutex_unlock(&mu);
}

int main(int argc, char **argv) {
    int cores = sysconf(_SC_NPROCESSORS_ONLN), most = 1, quit = 0;
    if (argc > 1) n = atoi(argv[1]);
    n = n < 1 ? 1 : n > MAX ? MAX : n;
    p = malloc(MAX * sizeof *p); light = malloc(TMAX * sizeof *light);
    if (!p || !light) { puts("メモリーが足りません"); return 1; }
    for (; most < TMAX; most++) {
        pthread_t t;
        if (pthread_create(&t, 0, worker, (void *)most)) break;
    }
    T = argc > 2 ? atoi(argv[2]) : cores;
    T = T < 1 ? 1 : T > most ? most : T;
    double busy = 0;
    char s[160];
    gfx_open("粒 (スレッド)", W, H); gfx_keepopen(1); gfx_fps(0);
    all(0);
    double first = gfx_time(), last = first;
    while (!quit) {                                     // 窓を触るのは main だけ
        GEvent ev;
        int was = T;
        while (gfx_event(&ev)) {
            if (ev.type == EV_CLOSE || (ev.type == EV_KEY && ev.a == K_ESC)) quit = 1;
            if (ev.type == EV_KEY && ev.a == K_UP) n = n > MAX / 2 ? MAX : n * 2;
            if (ev.type == EV_KEY && ev.a == K_DOWN) n = n > 1 ? n / 2 : 1;
            if (ev.type == EV_KEY && ev.a == K_RIGHT && T < most) T++;
            if (ev.type == EV_KEY && ev.a == K_LEFT && T > 1) T--;
        }
        if (T != was) busy = 0;
        if (gfx_mousex() >= 0) { mx = (gfx_mousex() * 2.f / W - 1) * W / H; my = 1 - gfx_mousey() * 2.f / H; }
        double now = gfx_time();
        dt = fmin((now - last) / 1000, 0.05); now_s = (now - first) / 1000; last = now;
        push = gfx_mouseb() ? 1 : 0; gain = clampf(90000.f / n, 0.02f, 0.8f); px = gfx_pixels();
        all(1); all(2);
        double t = gfx_time() - now;
        busy = busy ? busy + (t - busy) * 0.1 : t;
        gfx_color(0xffffff);
        snprintf(s, sizeof s, "%d 個  スレッド %d 本 (コア %d)  計算と絵 %.0f ミリ秒   ↑↓ 数  ←→ スレッド  Esc 終わり", n, T, cores, busy);
        gfx_text(10, 8, s);
        gfx_show();
    }
    gfx_close();
    return 0;                                           // main が戻ると、残りのスレッドも終わる
}
