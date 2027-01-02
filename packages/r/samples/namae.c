// run: cc -I/h0/PKG/r namae.c /h0/PKG/r/rlib.c -o namae; namae
// R の関数を、R の名前で呼ぶ:  cc -I/h0/PKG/r /h0/PKG/r/samples/namae.c /h0/PKG/r/rlib.c -o namae; namae
#include <stdio.h>
#include "r.h"
enum { N = 50 };

int main(void) {
    double ten[N], jun[N], itsutsu[5];

    // 50 人分のテストの点を、乱数で作る (平均 60、ばらつき 12)
    r_set_seed(9);
    if (r_rnorm(N, 60, 12, ten) != N) { printf("R: %s\n", r_error()); return 1; }
    double heikin = r_mean(ten, N), sd = r_sd(ten, N);
    printf("平均 %.1f   ばらつき %.1f\n", heikin, sd);

    r_sort(ten, N, 0, jun);
    printf("低い 5 人");
    for (int i = 0; i < 5; i++) printf(" %.1f", jun[i]);
    printf("\n上から 1 割の線 %.1f\n", r_quantile(ten, N, 0.9));

    // 80 点は、上から何 % か
    printf("80 点は、上から約 %.1f %%\n", (1 - r_pnorm(80, heikin, sd)) * 100);

    // 釣りがね形 (正規分布) と言ってよいか。p が 0.05 より大きければ、おかしくはない
    printf("shapiro_test の p %.3f\n", r_shapiro_test(ten, N).p);

    // 表にない関数は、名前を文字で
    r_fn("fivenum"); r_vec(ten, N);
    int k = r_getv(itsutsu, 5);
    printf("fivenum");
    for (int i = 0; i < k; i++) printf(" %.1f", itsutsu[i]);
    printf("\n");

    r_hist(ten, N, "50 人の点 (C)");
    return 0;
}
