/* part.c: 部品のモジュールをつないで呼ぶ。lib/fiddle/import.rb が使う */
#include <mruby.h>
#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/string.h>
#include <mruby/variable.h>
#include <mruby/internal.h>
#include <stdlib.h>
#include <string.h>
#include <os9.h>
#include "neo9_hint.h"

/* ----- モジュールの中を読む (WebAssembly の区画) ----- */
typedef struct { uint8_t *b; uint32_t n, p; } Wasm;

static uint32_t w_num(Wasm *w) {
  uint32_t v = 0;
  for (int s = 0; w->p < w->n && s < 35; s += 7) {
    uint8_t c = w->b[w->p++];
    v |= (uint32_t)(c & 127) << s;
    if (c < 128) break;
  }
  return v;
}
static const char *w_str(Wasm *w, uint32_t *n) {
  *n = w_num(w);
  if (*n > w->n - w->p) *n = 0, w->p = w->n;
  const char *s = (char*)w->b + w->p;
  w->p += *n;
  return s;
}
static void w_limits(Wasm *w) { uint32_t f = w_num(w); w_num(w); if (f & 1) w_num(w); }

static int w_open(Wasm *w, int k) {
  uint8_t h[4];
  memset(w, 0, sizeof *w);
  if (F_CpyMem(-1 - k, 53, 4, h) != 4) return 0;
  w->n = h[0] | h[1] << 8 | h[2] << 16 | (uint32_t)h[3] << 24;
  if (w->n < 8 || !(w->b = (uint8_t*)malloc(w->n))) return 0;
  for (uint32_t o = 0; o < w->n;) {
    int r = F_CpyMem(-1 - k, o, w->n - o, w->b + o);
    if (r <= 0) { free(w->b); return 0; }
    o += r;
  }
  return 1;
}
/* 区画 id の初めへ。なければ 0 */
static int w_sect(Wasm *w, int id) {
  w->p = 8;
  while (w->p < w->n) {
    int i = w->b[w->p++];
    uint32_t z = w_num(w);
    if (i == id) return 1;
    if (z > w->n - w->p) return 0;
    w->p += z;
  }
  return 0;
}

/* Neo9.exports(k): 外から呼べる関数の名前と型 { "add" => "iii" }。型は F$Call と同じ書き方 */
static mrb_value n9_exports(mrb_state *mrb, mrb_value self) {
  mrb_int k;
  Wasm w;
  mrb_get_args(mrb, "i", &k);
  mrb_value h = mrb_ary_new(mrb);
  if (!w_open(&w, (int)k)) return h;
  uint32_t *fn = NULL, *ty = NULL, nf = 0, nt = 0, l;
  if (w_sect(&w, 1)) {                         /* 型 */
    nt = w_num(&w);
    ty = (uint32_t*)calloc(nt + 1, 4);
    for (uint32_t i = 0; i < nt; i++) {
      ty[i] = w.p++;
      for (int j = 0; j < 2; j++) { l = w_num(&w); w.p += l; }
    }
  }
  fn = (uint32_t*)calloc(w.n / 2 + 1, 4);
  if (w_sect(&w, 2)) for (uint32_t n = w_num(&w); n && w.p < w.n; n--) {   /* 借りる関数も番号に入る */
    w_str(&w, &l); w_str(&w, &l);
    int kind = w.b[w.p++];
    if (kind == 0) fn[nf++] = w_num(&w);
    else if (kind == 1) { w.p++; w_limits(&w); }
    else if (kind == 2) w_limits(&w);
    else if (kind == 3) w.p += 2;
    else { w.p++; w_num(&w); }
  }
  if (w_sect(&w, 3)) for (uint32_t n = w_num(&w); n && w.p < w.n; n--) fn[nf++] = w_num(&w);
  if (w_sect(&w, 7)) for (uint32_t n = w_num(&w); n && w.p < w.n; n--) {
    const char *s = w_str(&w, &l);
    int kind = w.b[w.p++];
    uint32_t i = w_num(&w), at = w.p;
    if (kind || i >= nf || fn[i] >= nt) continue;
    char sig[64], *q = sig + 1;
    int arena = mrb_gc_arena_save(mrb);
    mrb_ary_push(mrb, h, mrb_str_new(mrb, s, l));
    w.p = ty[fn[i]] + 1;
    #define KIND(c) ((c) == 0x7f ? 'i' : (c) == 0x7e ? 'l' : (c) == 0x7d ? 'f' : (c) == 0x7c ? 'd' : '?')
    for (uint32_t a = w_num(&w); a; a--) { int c = w.b[w.p++]; if (q < sig + 62) *q++ = KIND(c); }
    sig[0] = w_num(&w) ? KIND(w.b[w.p]) : 'v';
    w.p = at;
    mrb_ary_push(mrb, h, mrb_str_new(mrb, sig, q - sig));
    mrb_gc_arena_restore(mrb, arena);
  }
  free(fn); free(ty); free(w.b);
  return h;
}

/* Neo9.lent(k): 呼ぶ側から借りる名前の並び */
static mrb_value n9_lent(mrb_state *mrb, mrb_value self) {
  mrb_int k;
  Wasm w;
  uint32_t lm, l;
  mrb_get_args(mrb, "i", &k);
  mrb_value a = mrb_ary_new(mrb);
  if (!w_open(&w, (int)k)) return a;
  if (w_sect(&w, 2)) for (uint32_t n = w_num(&w); n && w.p < w.n; n--) {
    const char *m = w_str(&w, &lm), *s = w_str(&w, &l);
    int kind = w.b[w.p++];
    int env = lm == 3 && !memcmp(m, "env", 3), got = lm > 4 && !memcmp(m, "GOT.", 4);
    if (kind == 0) w_num(&w);
    else if (kind == 1) { w.p++; w_limits(&w); }
    else if (kind == 2) w_limits(&w);
    else if (kind == 3) w.p += 2;
    else { w.p++; w_num(&w); }
    if ((env && kind == 0) || got) mrb_ary_push(mrb, a, mrb_str_new(mrb, s, l));
  }
  free(w.b);
  return a;
}

/* Neo9.link(name): つないだ番号。だめなら負のエラー番号 */
static mrb_value n9_link(mrb_state *mrb, mrb_value self) {
  char *s;
  mrb_get_args(mrb, "z", &s);
  int k = F_Link(s);
  if (k < 0 && !strcmp(s, "SDL2") && F_Pkg("sdl") >= 0) k = F_Link(s);      /* 初めてのときは取り寄せる */
  return mrb_fixnum_value(k);
}
static mrb_value n9_entry(mrb_state *mrb, mrb_value self) {
  mrb_int k;
  char *s;
  mrb_get_args(mrb, "iz", &k, &s);
  return mrb_fixnum_value(F_Entry((int)k, s));
}

/* Neo9.call(func, sig, args): args は Integer、Float、String (中身の場所を渡す) */
static mrb_value n9_call(mrb_state *mrb, mrb_value self) {
  mrb_int f, n;
  char *sig;
  mrb_value *a;
  union { int32_t i; int64_t l; float f; double d; } v[64];
  mrb_get_args(mrb, "iza", &f, &sig, &a, &n);
  if (n > 63 || (size_t)n + 1 != strlen(sig)) mrb_raise(mrb, E_ARGUMENT_ERROR, "引数の数が合っていません");
  for (mrb_int i = 0; i < n; i++) {
    char c = sig[i + 1];
    if (mrb_string_p(a[i])) {
      if (!mrb_frozen_p(mrb_str_ptr(a[i]))) mrb_str_modify(mrb, mrb_str_ptr(a[i]));
      v[i].l = 0;
      v[i].i = (int32_t)(uintptr_t)RSTRING_PTR(a[i]);
    }
    else if (c == 'd') v[i].d = mrb_as_float(mrb, a[i]);
    else if (c == 'f') v[i].l = 0, v[i].f = (float)mrb_as_float(mrb, a[i]);
    else v[i].l = mrb_as_int(mrb, a[i]);
  }
  int r = F_Call((int)f, sig, v);
  if (r < 0) mrb_raisef(mrb, E_RUNTIME_ERROR, "ERROR #%d", -r);
  switch (sig[0]) {
    case 'i': return mrb_int_value(mrb, v[0].i);
    case 'l': return mrb_int_value(mrb, v[0].l);
    case 'f': return mrb_float_value(mrb, v[0].f);
    case 'd': return mrb_float_value(mrb, v[0].d);
  }
  return mrb_nil_value();
}

/* Neo9.quick(func, sig, kinds, args): 数と文字列だけの呼び出しを、調べながらすぐ呼ぶ。
   合わないものがあれば false を返し、くわしく調べる遅い道 (fiddle/import.rb) に任せる。kinds: i i32  u u32  l i64  f f32  d f64  s 文字列 */
static mrb_value n9_quick(mrb_state *mrb, mrb_value self) {
  mrb_int f, n;
  char *sig, *kind;
  mrb_value *a;
  union { int32_t i; int64_t l; float f; double d; } v[64];
  mrb_get_args(mrb, "izza", &f, &sig, &kind, &a, &n);
  if (n > 63 || (size_t)n != strlen(kind)) return mrb_false_value();
  for (mrb_int i = 0; i < n; i++) {
    char k = kind[i];
    v[i].l = 0;
    if (k == 'd' || k == 'f') {
      double x;
      if (mrb_float_p(a[i])) x = mrb_float(a[i]);
      else if (mrb_integer_p(a[i])) x = (double)mrb_integer(a[i]);
      else return mrb_false_value();
      if (k == 'd') v[i].d = x; else v[i].f = (float)x;
    }
    else if (k == 's') {
      if (!mrb_string_p(a[i])) return mrb_false_value();
      v[i].i = (int32_t)(uintptr_t)RSTRING_PTR(a[i]);
    }
    else {
      if (!mrb_integer_p(a[i])) return mrb_false_value();
      mrb_int x = mrb_integer(a[i]);
      if ((k == 'i' || k == 'u') && (x > 0xffffffffLL || x < -0x80000000LL)) return mrb_false_value();
      v[i].l = x;
    }
  }
  int r = F_Call((int)f, sig, v);
  if (r < 0) mrb_raisef(mrb, E_RUNTIME_ERROR, "ERROR #%d", -r);
  switch (sig[0]) {
    case 'i': return mrb_int_value(mrb, v[0].i);
    case 'l': return mrb_int_value(mrb, v[0].l);
    case 'f': return mrb_float_value(mrb, v[0].f);
    case 'd': return mrb_float_value(mrb, v[0].d);
  }
  return mrb_nil_value();
}

/* ----- メモリー (Fiddle::Pointer) ----- */
static void n9_range(mrb_state *mrb, mrb_int p, mrb_int n) {
  uint64_t top = (uint64_t)__builtin_wasm_memory_size(0) << 16;
  if (p <= 0 || n < 0 || (uint64_t)p + (uint64_t)n > top) mrb_raise(mrb, E_RANGE_ERROR, "ポインターが指す場所は、このプログラムのメモリーの外です");
}
static mrb_value n9_peek(mrb_state *mrb, mrb_value self) {
  mrb_int p, n;
  mrb_get_args(mrb, "ii", &p, &n);
  if (n < 0) {                                 /* 0 で終わる文字列 */
    n9_range(mrb, p, 0);
    uint64_t top = (uint64_t)__builtin_wasm_memory_size(0) << 16;
    n = (mrb_int)strnlen((char*)(uintptr_t)p, (size_t)(top - (uint64_t)p));
  }
  else n9_range(mrb, p, n);
  return mrb_str_new(mrb, (char*)(uintptr_t)p, n);
}
static mrb_value n9_poke(mrb_state *mrb, mrb_value self) {
  mrb_int p, n;
  char *s;
  mrb_get_args(mrb, "is", &p, &s, &n);
  n9_range(mrb, p, n);
  memcpy((void*)(uintptr_t)p, s, n);
  return mrb_nil_value();
}
static mrb_value n9_malloc(mrb_state *mrb, mrb_value self) {
  mrb_int n;
  mrb_get_args(mrb, "i", &n);
  void *p = n < 0 || n > 0x7fffffff ? NULL : calloc(1, n ? n : 1);
  if (!p) mrb_raise(mrb, E_RUNTIME_ERROR, "メモリーが足りません");
  return mrb_fixnum_value((mrb_int)(uintptr_t)p);
}
static mrb_value n9_free(mrb_state *mrb, mrb_value self) {
  mrb_int p;
  mrb_get_args(mrb, "i", &p);
  free((void*)(uintptr_t)p);
  return mrb_nil_value();
}

/* Neo9.global?(name): 関数でない、貸せるデータ */
static mrb_value n9_global(mrb_state *mrb, mrb_value self) {
  char *s;
  Wasm w;
  static char *all;
  static uint32_t len;
  mrb_get_args(mrb, "z", &s);
  if (!all) {
    static Prdsc d;
    uint32_t l;
    all = (char*)malloc(1);
    if (F_GPrDsc(F_ID(), &d) >= 0 && w_open(&w, d.mod)) {
      if (w_sect(&w, 7)) for (uint32_t n = w_num(&w); n && w.p < w.n; n--) {
        const char *q = w_str(&w, &l);
        int kind = w.b[w.p++];
        w_num(&w);
        if (kind != 3) continue;
        all = (char*)realloc(all, len + l + 1);
        memcpy(all + len, q, l);
        all[len + l] = 0;
        len += l + 1;
      }
      free(w.b);
    }
  }
  for (uint32_t i = 0; i < len; i += strlen(all + i) + 1) if (!strcmp(all + i, s)) return mrb_true_value();
  return mrb_false_value();
}
static mrb_value n9_module_id(mrb_state *mrb, mrb_value self) {
  static Prdsc d;
  return mrb_fixnum_value(F_GPrDsc(F_ID(), &d) < 0 ? -1 : d.mod);
}
/* 文字列の中身の場所。文字列が生きていて、長さを変えないあいだだけ正しい */
static mrb_value n9_address(mrb_state *mrb, mrb_value self) {
  mrb_value s;
  mrb_get_args(mrb, "S", &s);
  if (!mrb_frozen_p(mrb_str_ptr(s))) mrb_str_modify(mrb, mrb_str_ptr(s));
  return mrb_fixnum_value((mrb_int)(uintptr_t)RSTRING_PTR(s));
}

void neo9_part_init(mrb_state *mrb, struct RClass *m) {
  mrb_define_module_function(mrb, m, "exports", n9_exports, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "lent", n9_lent, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "link", n9_link, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "entry", n9_entry, MRB_ARGS_REQ(2));
  mrb_define_module_function(mrb, m, "call", n9_call, MRB_ARGS_REQ(3));
  mrb_define_module_function(mrb, m, "quick", n9_quick, MRB_ARGS_REQ(4));
  mrb_define_module_function(mrb, m, "global?", n9_global, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "module_id", n9_module_id, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, m, "address", n9_address, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "peek", n9_peek, MRB_ARGS_REQ(2));
  mrb_define_module_function(mrb, m, "poke", n9_poke, MRB_ARGS_REQ(2));
  mrb_define_module_function(mrb, m, "malloc", n9_malloc, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "free", n9_free, MRB_ARGS_REQ(1));
}
