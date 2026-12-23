/* Box3D が使う SSE2 の命令を、同じ働きの WebAssembly の SIMD に置きかえる */
#pragma once
#include <wasm_simd128.h>
/* 実数 4 つの型にしておく (v128_t は整数の型なので、{ 1.0f, ... } と書いた定数が整数の 1 になってしまう) */
typedef float __m128 __attribute__((__vector_size__(16), __aligned__(16)));
typedef v128_t __m128i, __m128d;
#define F static inline __attribute__((always_inline))
#define _MM_SHUFFLE(d, c, b, a) ((d) << 6 | (c) << 4 | (b) << 2 | (a))
#define _mm_shuffle_ps(a, b, m) (__m128)wasm_i32x4_shuffle(a, b, (m) & 3, (m) >> 2 & 3, ((m) >> 4 & 3) + 4, ((m) >> 6 & 3) + 4)
F __m128 _mm_add_ps(__m128 a, __m128 b) { return wasm_f32x4_add(a, b); }
F __m128 _mm_sub_ps(__m128 a, __m128 b) { return wasm_f32x4_sub(a, b); }
F __m128 _mm_mul_ps(__m128 a, __m128 b) { return wasm_f32x4_mul(a, b); }
F __m128 _mm_div_ps(__m128 a, __m128 b) { return wasm_f32x4_div(a, b); }
F __m128 _mm_min_ps(__m128 a, __m128 b) { return wasm_f32x4_pmin(b, a); }
F __m128 _mm_max_ps(__m128 a, __m128 b) { return wasm_f32x4_pmax(b, a); }
F __m128 _mm_sqrt_ps(__m128 a) { return wasm_f32x4_sqrt(a); }
F __m128 _mm_rsqrt_ps(__m128 a) { return wasm_f32x4_div(wasm_f32x4_splat(1), wasm_f32x4_sqrt(a)); }
F __m128 _mm_and_ps(__m128 a, __m128 b) { return wasm_v128_and(a, b); }
F __m128 _mm_or_ps(__m128 a, __m128 b) { return wasm_v128_or(a, b); }
F __m128 _mm_xor_ps(__m128 a, __m128 b) { return wasm_v128_xor(a, b); }
F __m128 _mm_andnot_ps(__m128 a, __m128 b) { return wasm_v128_andnot(b, a); }
F __m128 _mm_cmpeq_ps(__m128 a, __m128 b) { return wasm_f32x4_eq(a, b); }
F __m128 _mm_cmpge_ps(__m128 a, __m128 b) { return wasm_f32x4_ge(a, b); }
F __m128 _mm_cmpgt_ps(__m128 a, __m128 b) { return wasm_f32x4_gt(a, b); }
F __m128 _mm_cmple_ps(__m128 a, __m128 b) { return wasm_f32x4_le(a, b); }
F __m128 _mm_cmplt_ps(__m128 a, __m128 b) { return wasm_f32x4_lt(a, b); }
F int _mm_movemask_ps(__m128 a) { return wasm_i32x4_bitmask(a); }
F float _mm_cvtss_f32(__m128 a) { return wasm_f32x4_extract_lane(a, 0); }
F __m128 _mm_setzero_ps(void) { return wasm_f32x4_splat(0); }
F __m128 _mm_set1_ps(float x) { return wasm_f32x4_splat(x); }
F __m128 _mm_set_ps1(float x) { return wasm_f32x4_splat(x); }
F __m128 _mm_setr_ps(float a, float b, float c, float d) { return wasm_f32x4_make(a, b, c, d); }
F __m128 _mm_loadu_ps(const float *p) { return wasm_v128_load(p); }
F void _mm_storeu_ps(float *p, __m128 a) { wasm_v128_store(p, a); }
F __m128 _mm_load_ss(const float *p) { return wasm_v128_load32_zero(p); }
F __m128d _mm_load_sd(const double *p) { return wasm_v128_load64_zero(p); }
F __m128 _mm_castpd_ps(__m128d a) { return a; }
F __m128 _mm_castsi128_ps(__m128i a) { return a; }
F __m128i _mm_castps_si128(__m128 a) { return a; }
F __m128 _mm_movelh_ps(__m128 a, __m128 b) { return wasm_i64x2_shuffle(a, b, 0, 2); }
F __m128 _mm_unpacklo_ps(__m128 a, __m128 b) { return wasm_i32x4_shuffle(a, b, 0, 4, 1, 5); }
F __m128 _mm_unpackhi_ps(__m128 a, __m128 b) { return wasm_i32x4_shuffle(a, b, 2, 6, 3, 7); }
F __m128i _mm_add_epi32(__m128i a, __m128i b) { return wasm_i32x4_add(a, b); }
F __m128i _mm_set1_epi32(int x) { return wasm_i32x4_splat(x); }
F __m128i _mm_set_epi32(int d, int c, int b, int a) { return wasm_i32x4_make(a, b, c, d); }
F __m128i _mm_setr_epi32(int a, int b, int c, int d) { return wasm_i32x4_make(a, b, c, d); }
F int _mm_cvtsi128_si32(__m128i a) { return wasm_i32x4_extract_lane(a, 0); }
#undef F
