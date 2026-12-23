// 絵のいろいろ。窓と絵のモジュール gfx は、初めて使うときに F$Link でつながる
#include <gfx.h>

int main(void)
{
    gfx_open("絵のいろいろ", 640, 400);
    gfx_grad(0, 0, 640, 400, 0x1b2a49, 0xe8a87c);         // 夕焼け
    gfx_color(0xfff1c1);
    gfx_disc(480, 250, 60);
    for (int i = 0; i < 5; i++) {                          // 山
        gfx_color(gfx_hsv(250 + i * 8, 0.35, 0.45 - i * 0.07));
        double p[86] = {0};
        for (int x = 0; x <= 40; x++) {
            p[x * 2] = x * 16;
            p[x * 2 + 1] = 260 + i * 28 + 22 * sin(x * 0.31 + i * 2) + 10 * sin(x * 0.83 + i);
        }
        p[82] = 640; p[83] = 400; p[84] = 0; p[85] = 400;
        gfx_poly(p, 43);
    }
    gfx_color(0xffffff);
    for (int i = 0; i < 120; i++) {                        // 星
        gfx_alpha(80 + rand() % 170);
        gfx_disc(rand() % 640, rand() % 170, 0.6 + (rand() % 10) * 0.1);
    }
    gfx_alpha(255);
    gfx_pen(3);
    for (int i = 0; i < 12; i++) {                         // 線と弧
        gfx_color(gfx_hsv(i * 30, 0.7, 1));
        gfx_line(40, 40, 40 + 90 * cos(i * 0.13), 40 + 90 * sin(i * 0.13));
        gfx_arc(560, 80, 10 + i * 4, i * 25, i * 25 + 220);
    }
    gfx_color(0x101624);
    gfx_alpha(150);
    gfx_round(150, 30, 350, 90, 16);                       // 半透明の札
    gfx_alpha(255);
    gfx_color(0xffffff);
    gfx_font(34, F_BOLD);
    gfx_text(172, 40, "こんにちは、neo9");
    gfx_font(16, 0);
    gfx_text(174, 88, "どの言語からも同じモジュールで描けます");
    return 0;                                              // 閉じずに終わると、絵は残る
}
