/* mix.goose の部品 (C)。外から呼べるのは、EXPORT を付けた関数だけ */
// run: cc -sub stats.c -o /h0/CMDS/stats ; goose /h0/PKG/goose/samples/mix/mix.goose
#include <os9.h>
#include <stdlib.h>
static int n;
EXPORT("mean") double mean(const double *v, int len) {
    double s = 0;
    n++;
    for (int i = 0; i < len; i++) s += v[i];
    return len ? s / len : 0;
}
static int down(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? 1 : x > y ? -1 : 0;
}
EXPORT("sort") void sort(double *v, int len) { n++; qsort(v, len, sizeof *v, down); }
EXPORT("calls") int calls(void) { return n; }
