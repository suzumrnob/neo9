// たくさんの玉。↑↓ で数を変え、マウスで引き寄せる。Esc で終わり
#include <gfx.h>
#define MAX 200000
static float x[MAX], y[MAX], vx[MAX], vy[MAX];
static unsigned char k[MAX];

static void move(int n, float mx, float my, int pull)
{
    for (int i = 0; i < n; i++) {
        if (pull) {
            float dx = mx - x[i], dy = my - y[i], d = dx * dx + dy * dy + 400;
            vx[i] += dx * 60 / d;
            vy[i] += dy * 60 / d;
        }
        vy[i] += 0.05f;
        x[i] += vx[i];
        y[i] += vy[i];
        if (x[i] < 0 || x[i] > 800) { vx[i] = -vx[i] * 0.9f; x[i] = x[i] < 0 ? 0 : 800; }
        if (y[i] < 0 || y[i] > 500) { vy[i] = -vy[i] * 0.9f; y[i] = y[i] < 0 ? 0 : 500; }
    }
}

int main(void)
{
    int n = 2000, ball[8];
    double busy = 0;
    char s[100];
    gfx_open("玉", 800, 500);
    for (int i = 0; i < 8; i++) {                       // 玉の絵を先に作っておく
        ball[i] = gfx_image(16, 16);
        gfx_target(ball[i]);
        gfx_color(gfx_hsv(i * 45, 0.75, 1));
        gfx_disc(8, 8, 7);
        gfx_color(0xffffff);
        gfx_alpha(170);
        gfx_disc(5.5, 5.5, 2);
        gfx_alpha(255);
    }
    gfx_target(0);
    for (int i = 0; i < MAX; i++) {
        x[i] = rand() % 800; y[i] = rand() % 500;
        vx[i] = (rand() % 200 - 100) / 40.0f; vy[i] = (rand() % 200 - 100) / 40.0f;
        k[i] = i & 7;
    }
    while (!gfx_down(K_ESC)) {
        double t = gfx_time();
        if (gfx_down(K_UP)) n += n / 40 + 1;
        if (gfx_down(K_DOWN)) n -= n / 40 + 1;
        n = n < 1 ? 1 : n > MAX ? MAX : n;
        move(n, gfx_mousex(), gfx_mousey(), gfx_mouseb() & 1);
        gfx_clear(0x141a2e);
        for (int i = 0; i < n; i++) gfx_draw(ball[k[i]], x[i] - 8, y[i] - 8);
        gfx_color(0xffffff);
        snprintf(s, sizeof s, "%d 個  計算と絵 %.1f ミリ秒   ↑↓ 数  マウス 引き寄せ  Esc 終わり", n, busy);
        gfx_text(10, 8, s);
        busy += (gfx_time() - t - busy) * 0.1;
        gfx_show();                                     // 出して、次のコマまで待つ
    }
    gfx_close();
    return 0;
}
