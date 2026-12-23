// run: cc mandel_mt.c -lSDL2 -pthread; mandel_mt
// マンデルブロ集合。計算は SDL2 のスレッド、描くのは main という、ゲームでよくある形。計算の間も窓は止まらない
//   クリックかホイールで拡大、右クリックで縮小、←→ でスレッドの数、Space で同じ絵をもう 1 度、R で最初に戻る、Esc で終わり
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#define W 960
#define H 600
#define TMAX 16
#define ITER 3000

typedef struct { double x, y, s; } View;                // 真ん中の場所と、点 1 つの幅

// 全員で分け合うもの。触るときは mu を取る
static SDL_mutex *mu;
static SDL_cond *work;
static View view = { -0.65, 0, 3.4 / W };
static int turn, next = 0, left = H, T, quit;           // 何枚目の絵か、次の行、残りの行、働くスレッドの数
static Uint32 pix[H][W];

static Uint32 color(double x, double y)
{
    double a = 0, b = 0, aa = 0, bb = 0;
    int i = 0;
    for (; i < ITER && aa + bb < 64; i++) { b = 2 * a * b + y; a = aa - bb + x; aa = a * a; bb = b * b; }
    if (i == ITER) return 0xff05060c;
    float t = log2f(i + 2 - log2f(log2f(aa + bb) / 2)) * 1.1f;
    int r = 128 + 120 * sinf(t + 4.0f), g = 128 + 110 * sinf(t + 4.7f), u = 128 + 120 * sinf(t + 5.6f);
    return 0xff000000u | r << 16 | g << 8 | u;
}

// 計算する側: 空いている行を 1 つ取り、鍵を放して計算し、書き込む
static int worker(void *arg)
{
    int me = (int)(intptr_t)arg;
    Uint32 row[W];
    SDL_LockMutex(mu);
    while (!quit) {
        if (me >= T || next >= H) { SDL_CondWait(work, mu); continue; }
        int y = next++, t = turn;
        View v = view;
        SDL_UnlockMutex(mu);
        for (int x = 0; x < W; x++) row[x] = color(v.x + (x - W / 2) * v.s, v.y + (y - H / 2) * v.s);
        SDL_LockMutex(mu);
        if (t == turn) { SDL_memcpy(pix[y], row, sizeof row); left--; }     // 途中で絵が変わっていたら捨てる
    }
    SDL_UnlockMutex(mu);
    return 0;
}

static void again(View v, int threads)                  // 絵を最初から計算し直す
{
    SDL_LockMutex(mu);
    view = v; T = threads; turn++; next = 0; left = H;
    SDL_memset(pix, 0, sizeof pix);
    SDL_CondBroadcast(work);
    SDL_UnlockMutex(mu);
}

static View zoom(View v, int mx, int my, double k)      // 指した所を動かさずに、拡大か縮小
{
    if (v.s * k > 0.01 || v.s * k < 1e-15) return v;
    v.x += (mx - W / 2) * v.s * (1 - k); v.y += (my - H / 2) * v.s * (1 - k); v.s *= k;
    return v;
}

int main(int argc, char **argv)
{
    if (SDL_Init(SDL_INIT_VIDEO)) { SDL_Log("%s", SDL_GetError()); return 1; }
    SDL_Window *w = SDL_CreateWindow("mandel_mt", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
    SDL_Renderer *r = SDL_CreateRenderer(w, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    const View first = view;
    SDL_Thread *th[TMAX];
    int most = 0, shown = -1, cores = SDL_GetCPUCount(), mx = W / 2, my = H / 2;
    Uint32 start = SDL_GetTicks();
    mu = SDL_CreateMutex(); work = SDL_CreateCond();
    T = argc > 1 ? atoi(argv[1]) : cores;               // mandel_mt 1 のように、本数を決めて始められる
    T = SDL_clamp(T, 1, TMAX);
    while (most < TMAX && (th[most] = SDL_CreateThread(worker, "mandel", (void *)(intptr_t)most))) most++;
    if (!most) { SDL_Log("%s", SDL_GetError()); return 1; }
    if (T > most) T = most;

    for (int run = 1; run;) {
        SDL_Event e;
        View v = view;                                  // view と T を書き換えるのは main だけなので、読むのに鍵はいらない
        int n = T, redo = 0;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = 0;
            if (e.type == SDL_MOUSEMOTION) { mx = e.motion.x; my = e.motion.y; }
            if (e.type == SDL_MOUSEBUTTONDOWN) { v = zoom(v, e.button.x, e.button.y, e.button.button == SDL_BUTTON_RIGHT ? 2.5 : 0.4); redo = 1; }
            if (e.type == SDL_MOUSEWHEEL && e.wheel.y) { v = zoom(v, mx, my, e.wheel.y > 0 ? 0.8 : 1.25); redo = 1; }
            if (e.type == SDL_KEYDOWN) switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: run = 0; break;
                case SDLK_RIGHT: if (n < most) n++, redo = 1; break;
                case SDLK_LEFT: if (n > 1) n--, redo = 1; break;
                case SDLK_SPACE: redo = 1; break;
                case SDLK_r: v = first; redo = 1; break;
            }
        }
        if (redo) { again(v, n); start = SDL_GetTicks(); }

        SDL_LockMutex(mu);                              // 出来たところまでを写す
        SDL_UpdateTexture(tex, NULL, pix, sizeof pix[0]);
        int done = left == 0;
        SDL_UnlockMutex(mu);
        if (done && shown != turn) {
            char s[160];
            SDL_snprintf(s, sizeof s, "スレッド %d 本 (コア %d): %u ミリ秒   クリックで拡大  ←→ スレッド", T, cores, (unsigned)(SDL_GetTicks() - start));
            SDL_SetWindowTitle(w, s);
            shown = turn;
        }
        SDL_RenderCopy(r, tex, NULL, NULL);
        SDL_RenderPresent(r);
    }

    SDL_LockMutex(mu); quit = 1; SDL_CondBroadcast(work); SDL_UnlockMutex(mu);
    for (int i = 0; i < most; i++) SDL_WaitThread(th[i], NULL);
    SDL_Quit();
    return 0;
}
