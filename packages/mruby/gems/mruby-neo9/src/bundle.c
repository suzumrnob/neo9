/* bundle.c: Ruby のプログラムを 1 つの命令にまとめる (mruby build)。
   命令は、mruby のモジュールの終わりに、名前 "mruby" の区画を足したもの。区画の中は
     文字列の数、長さと中身 ...、区画の中身の長さ、"MRBX"   (数はどれも 4 バイト、小さい桁から)
   文字列は、初めのファイルの名前、ファイルの数、名前と命令の列 ...、require の書き方と名前 ...
   動くときは、自分のモジュールの終わりを F$CpyMem で読む */
#include <mruby.h>
#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/compile.h>
#include <mruby/dump.h>
#include <mruby/error.h>
#include <mruby/irep.h>
#include <mruby/proc.h>
#include <mruby/string.h>
#include <mruby/variable.h>
#include <mruby/internal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <os9.h>
#include "neo9_hint.h"

static uint32_t n9_u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* 自分のモジュールの from から n バイト */
static int n9_self_read(uint32_t from, uint32_t n, uint8_t *to) {
  static Prdsc d;
  if (F_GPrDsc(F_ID(), &d) < 0) return 0;
  while (n) {
    int r = F_CpyMem(-1 - (int)d.mod, from, n, to);
    if (r <= 0) return 0;
    from += r; to += r; n -= r;
  }
  return 1;
}
static uint32_t n9_self_size(void) {
  uint8_t b[4];
  return n9_self_read(53, 4, b) ? n9_u32(b) : 0;   /* 見出しの中の、モジュールの大きさ */
}

/* Neo9.self_module: 自分のモジュール全部 */
static mrb_value n9_self_module(mrb_state *mrb, mrb_value self) {
  uint32_t n = n9_self_size();
  mrb_value s = mrb_str_new(mrb, NULL, n);
  if (!n || !n9_self_read(0, n, (uint8_t*)RSTRING_PTR(s))) mrb_raise(mrb, E_RUNTIME_ERROR, "mruby のモジュールを読めません");
  return s;
}

/* Neo9.bundle: 自分に付いている文字列の並び。なければ nil */
static mrb_value n9_bundle(mrb_state *mrb, mrb_value self) {
  uint8_t t[8];
  uint32_t n = n9_self_size();
  if (n < 80 || !n9_self_read(n - 8, 8, t) || memcmp(t + 4, "MRBX", 4)) return mrb_nil_value();
  uint32_t z = n9_u32(t), o = 4;
  if (z < 4 || z > n - 8) return mrb_nil_value();
  uint8_t *b = (uint8_t*)mrb_malloc(mrb, z);
  mrb_value a = mrb_nil_value();
  if (n9_self_read(n - 8 - z, z, b)) {
    a = mrb_ary_new(mrb);
    for (uint32_t k = n9_u32(b); k && o + 4 <= z; k--) {
      uint32_t l = n9_u32(b + o);
      if (l > z - o - 4) break;
      int ai = mrb_gc_arena_save(mrb);
      mrb_ary_push(mrb, a, mrb_str_new(mrb, (char*)b + o + 4, l));
      mrb_gc_arena_restore(mrb, ai);
      o += 4 + l;
    }
  }
  mrb_free(mrb, b);
  return a;
}

/* Neo9.compile(source, name): 命令の列にする */
static mrb_value n9_compile(mrb_state *mrb, mrb_value self) {
  char *src, *name;
  mrb_int n;
  mrb_get_args(mrb, "sz", &src, &n, &name);
  mrb_ccontext *c = mrb_ccontext_new(mrb);
  mrb_ccontext_filename(mrb, c, name);
  c->capture_errors = TRUE;
  c->no_exec = TRUE;
  mrb_value v = mrb_load_nstring_cxt(mrb, src, n, c);
  mrb_ccontext_free(mrb, c);
  if (mrb->exc) {
    mrb_value e = mrb_obj_value(mrb->exc);
    mrb->exc = 0;
    mrb_exc_raise(mrb, mrb_exc_new_str(mrb, mrb_obj_class(mrb, e), mrb_format(mrb, "%s: %v", name, e)));
  }
  uint8_t *b = 0;
  size_t z = 0;
  if (mrb_dump_irep(mrb, mrb_proc_ptr(v)->body.irep, MRB_DUMP_DEBUG_INFO, &b, &z) != MRB_DUMP_OK) mrb_raisef(mrb, E_RUNTIME_ERROR, "%s: 命令の列にできません", name);
  mrb_value s = mrb_str_new(mrb, (char*)b, z);
  mrb_free(mrb, b);
  return s;
}

/* Neo9.run(bin): 命令の列を、いちばん外側のプログラムとして動かす */
static mrb_value n9_run(mrb_state *mrb, mrb_value self) {
  char *b;
  mrb_int n;
  mrb_get_args(mrb, "s", &b, &n);
  mrb_load_irep_buf(mrb, b, n);
  if (mrb->exc) {
    mrb_value e = mrb_obj_value(mrb->exc);
    mrb->exc = 0;
    mrb_exc_raise(mrb, e);
  }
  return mrb_true_value();
}

/* Neo9.write_module(file, wasm): モジュールの見出しを付けて書く。大きさを返す */
static mrb_value n9_write_module(mrb_state *mrb, mrb_value self) {
  char *file, *w;
  mrb_int n;
  u8 *m;
  mrb_get_args(mrb, "zs", &file, &w, &n);
  int z = mkmod((u8*)w, n, file, 0x11, 1, &m);
  if (z < 0) mrb_raise(mrb, E_RUNTIME_ERROR, "モジュールにできません");
  int f = I_Create(file, 2, 0x12f), r = f;
  if (f >= 0) { r = I_Write(f, m, z); I_Close(f); }
  free(m);
  if (r < 0) die(r, file);
  return mrb_fixnum_value(z);
}

/* まとめた命令として始まったときと、mruby build。どちらでもなければ 0 */
int neo9_main(mrb_state *mrb, int argc, char **argv, int *status) {
  mrb_value mod = mrb_obj_value(mrb_module_get(mrb, "Neo9")), args = mrb_ary_new(mrb);
  mrb_value b = n9_bundle(mrb, mod);
  int build = mrb_nil_p(b) && argc > 1 && !strcmp(argv[1], "build");
  if (mrb_nil_p(b) && !build) return 0;
  for (int i = build ? 2 : 1; i < argc; i++) mrb_ary_push(mrb, args, mrb_str_new_cstr(mrb, argv[i]));
  mrb_define_global_const(mrb, "ARGV", args);
  if (build) mrb_funcall(mrb, mod, "load_file", 1, mrb_str_new_cstr(mrb, "/h0/PKG/mruby/lib/neo9/build.rb"));
  else mrb_funcall(mrb, mod, "start", 1, b);
  neo9_at_exit(mrb);
  *status = 0;
  if (mrb->exc) {
    struct RObject *e = mrb->exc;
    MRB_EXC_CHECK_EXIT(mrb, e);
    mrb_print_error(mrb);
    neo9_hint(mrb, e);
    *status = 1;
  }
  mrb_close(mrb);
  return 1;
}

void neo9_bundle_init(mrb_state *mrb, struct RClass *m) {
  mrb_define_module_function(mrb, m, "self_module", n9_self_module, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, m, "bundle", n9_bundle, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, m, "compile", n9_compile, MRB_ARGS_REQ(2));
  mrb_define_module_function(mrb, m, "run", n9_run, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "write_module", n9_write_module, MRB_ARGS_REQ(2));
}
