// Modula-2 の部品モジュールが、呼ぶ側から借りるもの (InOut、Storage、MathLib0 など)。Goose のプログラムに一緒に入れる。中身は lang/m2rt.h
#define M2HOST
#include <m2rt.h>
static const char *const _m2nm[] = { "Goose" };
__attribute__((constructor)) static void n9m2_begin(void) { otty = 1; }      // 1 行ごとに出して、Goose の print と順番をそろえる
__attribute__((destructor)) static void n9m2_end(void) { InOut_Flush_(); }
