// run: cc langs.c; time langs
// 言語どうしの速さ比べ。BASIC09、Pascal、Modula-2 の speed と同じ計算
#include <math.h>
#include <stdio.h>
#include <string.h>
static char flag[1000001];
static double a[256][256], b[256][256], c[256][256];

int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

int main(void)
{
    int count = 0;
    printf("C\nfib(38)\n%d\n", fib(38));
    puts("sieve x20");
    for (int k = 0; k < 20; k++) {
        memset(flag, 1, sizeof flag);
        count = 0;
        for (int i = 2; i <= 1000000; i++)
            if (flag[i]) {
                count++;
                for (int j = i + i; j <= 1000000; j += i) flag[j] = 0;
            }
    }
    printf("%d\nmatrix 256 x5\n", count);
    for (int i = 0; i < 256; i++)
        for (int j = 0; j < 256; j++) { a[i][j] = i + j + 2; b[i][j] = i - j; }
    for (int n = 0; n < 5; n++) {
        memset(c, 0, sizeof c);
        for (int i = 0; i < 256; i++)
            for (int k = 0; k < 256; k++)
                for (int j = 0; j < 256; j++) c[i][j] += a[i][k] * b[k][j];
    }
    printf("%.0f\nloop 100M\n", c[3][5]);
    double s = 0;
    for (int i = 1; i <= 100000000; i++) s += 1 / ((double)i * i);
    printf("%.8f\n", sqrt(s * 6));
}
