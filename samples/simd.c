// SIMD: 16 バイトをまとめて計算する。自動でまとめる場合と、手で書いた場合
#include <os9.h>
#include <wasm_simd128.h>
#define N 4096
static float x[N], y[N];

__attribute__((noinline)) static float dot1(void) {        // 小数の順番を変えられないので 1 つずつ
    float s = 0;
    for (int i = 0; i < N; i++) s += x[i] * y[i];
    return s;
}
__attribute__((noinline)) static float dot4(void) {
    v128_t a = wasm_f32x4_splat(0), b = a, c = a, d = a;
    for (int i = 0; i < N; i += 16) {
        a = wasm_f32x4_add(a, wasm_f32x4_mul(wasm_v128_load(x + i), wasm_v128_load(y + i)));
        b = wasm_f32x4_add(b, wasm_f32x4_mul(wasm_v128_load(x + i + 4), wasm_v128_load(y + i + 4)));
        c = wasm_f32x4_add(c, wasm_f32x4_mul(wasm_v128_load(x + i + 8), wasm_v128_load(y + i + 8)));
        d = wasm_f32x4_add(d, wasm_f32x4_mul(wasm_v128_load(x + i + 12), wasm_v128_load(y + i + 12)));
    }
    a = wasm_f32x4_add(wasm_f32x4_add(a, b), wasm_f32x4_add(c, d));
    return wasm_f32x4_extract_lane(a, 0) + wasm_f32x4_extract_lane(a, 1) + wasm_f32x4_extract_lane(a, 2) + wasm_f32x4_extract_lane(a, 3);
}

int main(void) {
    for (int i = 0; i < N; i++) x[i] = i * .001f, y[i] = 1 - i * .0001f;
    double t = F_Tick(); float s = 0;
    for (int k = 0; k < 50000; k++) { x[k % N] += .001f; s += dot1(); }
    double t1 = F_Tick();
    for (int k = 0; k < 50000; k++) { x[k % N] += .001f; s += dot4(); }
    double t2 = F_Tick();
    printf("1 つずつ %.0f ms、SIMD %.0f ms  (%g)\n", t1 - t, t2 - t1, s);
    return 0;
}
