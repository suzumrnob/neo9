// run: cc -sub curve.c; plot curve -8 8
// 副プログラムのモジュール: plot が動きながらこれをつなぎ、f を呼んでグラフを描く
#include <os9.h>

EXPORT("f") double f(double x) { return sin(x) + sin(x * 3) / 3 + sin(x * 5) / 5; }
EXPORT("title") const char *title(void) { return "矩形波に近づく波"; }
