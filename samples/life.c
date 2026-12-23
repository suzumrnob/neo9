// ライフゲーム。Ctrl+C で止まります
#include <os9.h>
static u8 a[256][256], b[256][256];

int main(void) {
    Opt o = {3, 0, 80, 25, 1};
    I_GetStt(1, SS_Opt, &o);
    int w = o.cols, h = (o.rows - 1) * 2;
    srand((unsigned)F_Time());
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) a[y][x] = rand() % 4 == 0;
    printf("\x1b[2J\x1b[?25l");
    for (int g = 0;; g++) {
        static char s[200000];
        int n = sprintf(s, "\x1b[H"), last = -1;
        for (int y = 0; y < h; y += 2) {
            for (int x = 0; x < w; x++) {
                int c = (a[y][x] ? 2 : 0) | (a[y + 1][x] ? 1 : 0);
                if (c && last != y) n += sprintf(s + n, "\x1b[38;2;%d;200;%dm", 90 + y * 160 / h, 255 - y * 160 / h), last = y;
                n += sprintf(s + n, "%s", (const char *[]){" ", "▄", "▀", "█"}[c]);
            }
            if (y + 2 < h) s[n++] = '\n';
        }
        I_Write(1, s, n);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int c = 0;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) c += a[(y + dy + h) % h][(x + dx + w) % w];
            b[y][x] = c == 3 || (c == 4 && a[y][x]);
        }
        memcpy(a, b, sizeof a);
        F_Sleep(33);
    }
}
