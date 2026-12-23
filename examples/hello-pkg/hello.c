// パッケージの見本。このディレクトリを GitHub に置くだけで、だれでも pkg install で入れられる
#include <gfx.h>

int main(void)
{
    char s[200] = "";
    FILE *f = fopen("/h0/PKG/hello-pkg/neo9.txt", "r");      // 一緒に入れたデータは /h0/PKG/名前 にある
    if (f) { fgets(s, sizeof s, f); fclose(f); }
    s[strcspn(s, "\n")] = 0;
    gfx_open("パッケージの見本", 420, 160);
    while (gfx_key() != 27) {
        double t = gfx_time() / 600;
        gfx_grad(0, 0, 420, 160, 0x1b2a49, 0x3f6b8c);
        gfx_font(28, F_BOLD);
        gfx_color(gfx_hsv(t * 40, 0.35, 1));
        gfx_text(210 - gfx_textw(s) / 2, 58 + 10 * sin(t), s);
        gfx_show();
    }
    gfx_close();
}
