// やさしい 3D (g3) の見本。  cc /h0/SAMPLES/scene.c -o scene; scene
// マウスで引っぱると回り、ホイールで近づく。Esc で終わり
#include <g3.h>

int main(void)
{
    g3_open("g3 の見本", 860, 540);

    // 床に貼る市松模様を、gfx で描く
    int check = gfx_image(256, 256);
    gfx_target(check);
    for (int i = 0; i < 4; i++) {
        gfx_color(i == 0 || i == 3 ? 0xe9e4d8 : 0xb9b2a2);
        gfx_bar(i % 2 * 128, i / 2 * 128, 128, 128);
    }
    gfx_target(0);

    double yaw = 35, pitch = 22, dist = 13;
    int mx = 0, my = 0, drag = 0;
    for (;;) {
        GEvent e;
        while (gfx_event(&e)) {
            if (e.type == EV_KEY && e.a == K_ESC) return 0;
            if (e.type == EV_DOWN) drag = 1, mx = e.a, my = e.b;
            if (e.type == EV_UP) drag = 0;
            if (e.type == EV_MOVE && drag) {
                yaw -= (e.a - mx) * .4;
                pitch += (e.b - my) * .3;
                mx = e.a, my = e.b;
            }
            if (e.type == EV_WHEEL) dist *= e.c > 0 ? 1.1 : .9;
        }
        if (!drag) yaw += .15;
        pitch = fmin(85, fmax(3, pitch));
        double a = yaw * M_PI / 180, b = pitch * M_PI / 180, t = gfx_time() / 1000;
        g3_camera(dist * cos(b) * sin(a), 1 + dist * sin(b), dist * cos(b) * cos(a), 0, 1, 0);

        g3_color(0xffffff); g3_shine(.25);
        g3_texture(check); g3_tile(20);
        g3_floor(0, 0, 0, 40, 40);
        g3_texture(0);

        // 金の輪と、つやのある玉
        g3_shine(.9);
        g3_push();
        g3_move(0, 2.1, 0);
        g3_turn(t * 40, .3, 1, .2);
        g3_turn(90, 1, 0, 0);
        g3_color(0xe8b23a); g3_ring(0, 0, 0, 1.6, .28);
        g3_turn(t * 70, 1, 0, 0);
        g3_color(0xd9dee6); g3_ring(0, 0, 0, 1.05, .16);
        g3_pop();
        g3_color(0xc8412f); g3_ball(0, 2.1 + .1 * sin(t * 2), 0, .55);

        // まわりの柱
        g3_shine(.15);
        for (int i = 0; i < 12; i++) {
            double r = i * 30 * M_PI / 180, x = 5 * cos(r), z = 5 * sin(r), h = 1.4 + .8 * sin(t * 1.3 + i);
            g3_color(gfx_hsv(i * 30, .55, .95));
            g3_tube(x, h / 2, z, .32, h);
            g3_cone(x, h + .3, z, .5, .6);
        }
        // ガラスの箱と、小さな電球
        g3_alpha(90); g3_shine(1);
        g3_color(0x7fc4e8); g3_box(-2.6, .7, 2, 1.4, 1.4, 1.4);
        g3_color(0x9be07a); g3_box(2.8, .6, 1.6, 1.2, 1.2, 1.2);
        g3_alpha(255); g3_glow(1); g3_shine(0);
        double lx = 3 * cos(t), lz = 3 * sin(t);
        g3_color(0xffd890); g3_ball(lx, .5, lz, .12);
        g3_lamp(lx, .5, lz, 0xffb050, 4);
        g3_glow(0);

        gfx_clear(-1);
        gfx_color(0x203040); gfx_font(14, 0);
        gfx_text(14, 24, "引っぱると回る   ホイールで近づく   Esc で終わり");
        g3_show();
    }
}
