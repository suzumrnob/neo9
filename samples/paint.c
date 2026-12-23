// お絵かき。左の色を選び、マウスで描く。ホイールで太さ、右ボタンで塗りつぶし、C で消す
#include <gfx.h>

int main(void)
{
    static const int pal[] = {0x222222, 0xd8422a, 0xf0a030, 0xf2d94a, 0x4a9d4f, 0x3a7bd5, 0x7a4fbf, 0xffffff};
    int c = 0, px = 0, py = 0;
    double w = 6;
    GEvent e;
    gfx_open("お絵かき", 720, 460);
    gfx_clear(0xffffff);
    for (;;) {
        gfx_pen(1);
        gfx_color(0xddd7c9);
        gfx_bar(0, 0, 56, 460);
        for (int i = 0; i < 8; i++) {
            gfx_color(pal[i]);
            gfx_round(10, 12 + i * 44, 36, 34, 8);
            if (i == c) { gfx_color(0xc8421a); gfx_pen(3); gfx_box(6, 8 + i * 44, 44, 42); }
        }
        gfx_color(0x222222);
        gfx_disc(28, 415, w / 2);
        gfx_clip(56, 0, 664, 460);
        do {
            gfx_wait(&e);                                // マウスかキーを待つ
            gfx_color(pal[c]);
            gfx_pen(w);
            if (e.type == EV_DOWN && e.a >= 56 && e.c == 2) gfx_fill(e.a, e.b);
            else if (e.type == EV_DOWN) { px = e.a; py = e.b; if (px >= 56) gfx_disc(px + .5, py + .5, w / 2); }
            else if (e.type == EV_MOVE && (e.c & 1) && px >= 56) {
                gfx_line(px, py, e.a, e.b);
                gfx_disc(e.a + .5, e.b + .5, w / 2);
                px = e.a; py = e.b;
            }
            else if (e.type == EV_KEY && e.a == 'C') gfx_clear(0xffffff);
            else if (e.type == EV_KEY && e.a == K_ESC) { gfx_close(); return 0; }
        } while (!(e.type == EV_DOWN && e.a < 56) && e.type != EV_WHEEL && !(e.type == EV_KEY && e.a == 'C'));
        if (e.type == EV_DOWN && e.b < 12 + 8 * 44) c = (e.b - 8 < 0 ? 0 : e.b - 8) / 44 % 8;
        if (e.type == EV_WHEEL) w = w - e.c * 2 < 1 ? 1 : w - e.c * 2 > 48 ? 48 : w - e.c * 2;
        gfx_clip(0, 0, 0, 0);
    }
}
