// 絵の速さの測定。1 秒に何個描けるか
#include <gfx.h>
#define T(name, n, code) { double t = gfx_time(); for (int i = 0; i < n; i++) { code; } t = gfx_time() - t; \
    printf("%-28s %10.0f /秒\n", name, n / t * 1000); }

int main(void)
{
    gfx_open("絵の速さ", 640, 480);
    int im = gfx_image(32, 32);
    gfx_target(im); gfx_color(0x40c0ff); gfx_disc(16, 16, 15); gfx_target(0);
    for (int k = 0; k < 2; k++) {
        if (k) puts("---- 2 回目");
        T("点", 3000000, gfx_pset(i % 640, i / 640 % 480));
        T("線 (長さ約 400、なめらか)", 200000, gfx_color(i * 77); gfx_line(i % 640, 40, 639 - i % 640, 440));
        T("四角 100x100", 200000, gfx_color(i * 77); gfx_bar(i % 540, i % 380, 100, 100));
        gfx_alpha(128);
        T("半透明の四角 100x100", 100000, gfx_color(i * 77); gfx_bar(i % 540, i % 380, 100, 100));
        gfx_alpha(255);
        T("円 半径 20 (なめらか)", 100000, gfx_color(i * 77); gfx_disc(i % 640, i % 480, 20));
        T("絵 32x32", 500000, gfx_draw(im, i % 640, i % 480));
        T("絵 32x32 回転", 100000, gfx_sprite(im, i % 640, i % 480, 1, i));
        T("文字", 100000, gfx_text(i % 600, i % 460, "9"));
        T("画面全体を消す", 3000, gfx_clear(i));
        T("画面に出す (待たない)", 1000, gfx_flip());
    }
    gfx_close();
    return 0;
}
