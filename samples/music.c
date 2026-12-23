// 音楽。楽譜の書き方は、昔の BASIC の PLAY 文と同じ (チャンネルは , で分ける)。曲はパッヘルベルのカノンの出だし
#include <gfx.h>
#include <snd.h>

int main(void)
{
    snd_play("T84 @3 V13 Q8, @1 V9 Q8, @1 V6 Q8, @5 V5 Q6");
    for (int i = 0; i < 2; i++) snd_play(
        "O3 L4 D <A B F# G D G A >,"
        "O5 L2 F#E D C# <B A B >C#,"
        "O5 L2 D C# <B A G F# G E >,"
        "O5 L8 DF#AG F#DF#E D<B>DA GBAG F#DEC#> D<F#AA <B>DF#A");
    gfx_open("カノン", 560, 200);
    double end = gfx_time() + snd_left(), all = snd_left();
    while (snd_left() > 0 && gfx_key() != 27) {           // 鳴っている間、波を描く
        double t = gfx_time() / 1000, p = 1 - (end - gfx_time()) / all;
        gfx_clear(0x12172a);
        gfx_pen(3);
        for (int k = 0; k < 4; k++) {
            gfx_color(gfx_hsv(20 + k * 60, 0.6, 1));
            double xy[282];
            for (int i = 0; i <= 140; i++) {
                xy[i * 2] = i * 4;
                xy[i * 2 + 1] = 95 + 34 * sin(i * 0.05 * (k + 1) + t * (2 + k)) * sin(i * 3.14159 / 140);
            }
            gfx_polyline(xy, 141);
        }
        gfx_color(0xff7a45);
        gfx_bar(0, 190, 560 * p, 4);
        gfx_show();
    }
    snd_stop();
    gfx_close();
    return 0;
}
