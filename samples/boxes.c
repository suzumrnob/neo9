// 3D の速さを測る。たくさんの箱を 1 コマごとに全部動かす。上下の矢印で数を変える。Esc で終わり
//   cc /h0/SAMPLES/boxes.c -o boxes; boxes
#include <g3.h>

int main(int ac, char **av)
{
    int n = ac > 1 ? atoi(av[1]) : 20000, k;
    char s[100] = "";
    double t0 = gfx_time(), calc = 0;
    int frames = 0;
    g3_open("箱の数", 900, 560);
    g3_sky(0x101828, 0x34405c);
    g3_ambient(0x60708c);
    while ((k = gfx_key()) != 27) {
        if (k == 256 + K_UP && n < 1000000) n = n * 3 / 2;
        if (k == 256 + K_DOWN && n > 1000) n = n * 2 / 3;
        double t = gfx_time() / 1000, b = gfx_time();
        int side = (int)ceil(sqrt(n));
        double R = side * .75;
        g3_camera(R * sin(t * .1), R * .42, R * cos(t * .1), 0, -R * .1, 0);
        for (int i = 0; i < n; i++) {
            double x = i % side - side / 2, z = i / side - side / 2, d = sqrt(x * x + z * z);
            double h = sin(d * .22 - t * 2) * 2.2 + sin(x * .13 + t) * 1.5;
            g3_color(gfx_hsv(200 + h * 28, .6, .95));
            g3_box(x, h, z, .8, .8 + fabs(h) * .3, .8);
        }
        calc += gfx_time() - b;
        frames++;
        if (gfx_time() - t0 > 500) {
            sprintf(s, "%d 個   %.0f コマ/秒   計算 %.1f ms", n, frames * 1000 / (gfx_time() - t0), calc / frames);
            frames = 0; calc = 0; t0 = gfx_time();
            gfx_clear(-1);
            gfx_font(20, F_BOLD); gfx_color(0xffffff);
            gfx_text(18, 32, s);
            puts(s);
        }
        g3_show();
    }
}
