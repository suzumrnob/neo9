/* require.c: ほかの .rb を読むことと、終わりの処理。どちらも Ruby と同じ名前と動き */
#include <mruby.h>
#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/compile.h>
#include <mruby/debug.h>
#include <mruby/error.h>
#include <mruby/irep.h>
#include <mruby/proc.h>
#include <mruby/string.h>
#include <mruby/variable.h>
#include <stdio.h>
#include <string.h>
#include "neo9_hint.h"

/* Neo9.load_file(path): ファイルを、いちばん外側のプログラムとして動かす */
static mrb_value n9_load_file(mrb_state *mrb, mrb_value self) {
  const char *path;
  mrb_get_args(mrb, "z", &path);
  FILE *f = fopen(path, "rb");
  if (!f) mrb_sys_fail(mrb, path);
  mrb_ccontext *c = mrb_ccontext_new(mrb);
  mrb_ccontext_filename(mrb, c, path);
  c->capture_errors = TRUE;
  mrb_value v = mrb_load_detect_file_cxt(mrb, f, c);
  fclose(f);
  mrb_ccontext_free(mrb, c);
  if (mrb->exc) {
    mrb_value e = mrb_obj_value(mrb->exc);
    mrb->exc = 0;
    if (mrb_undef_p(v)) e = mrb_exc_new_str(mrb, mrb_obj_class(mrb, e), mrb_format(mrb, "%s: %v", path, e));   /* 書き方のまちがい */
    mrb_exc_raise(mrb, e);
  }
  return mrb_true_value();
}

/* Neo9.hint(e): 例外の日本語の説明。なければ nil */
static mrb_value n9_hint_m(mrb_state *mrb, mrb_value self) {
  mrb_value e;
  mrb_get_args(mrb, "o", &e);
  mrb_value s = mrb_obj_as_string(mrb, e);
  const char *h = neo9_hint_find(mrb_obj_classname(mrb, e), mrb_string_value_cstr(mrb, &s));
  return h ? mrb_str_new_cstr(mrb, h) : mrb_nil_value();
}

/* require_relative: 呼んだファイルのある所から探す */
static mrb_value n9_require_relative(mrb_state *mrb, mrb_value self) {
  mrb_value name;
  mrb_get_args(mrb, "S", &name);
  const char *file = 0;
  mrb_callinfo *ci = mrb->c->ci;
  if (ci > mrb->c->cibase && ci[-1].proc && !MRB_PROC_CFUNC_P(ci[-1].proc)) file = mrb_debug_get_filename(mrb, ci[-1].proc->body.irep, 0);
  mrb_value mod = mrb_obj_value(mrb_module_get(mrb, "Neo9"));
  return mrb_funcall(mrb, mod, "require_from", 2, file ? mrb_str_new_cstr(mrb, file) : mrb_nil_value(), name);
}

static mrb_value n9_at_exit_m(mrb_state *mrb, mrb_value self) {
  mrb_value b, a;
  mrb_get_args(mrb, "&!", &b);
  a = mrb_gv_get(mrb, mrb_intern_lit(mrb, "__at_exit"));
  if (!mrb_array_p(a)) { a = mrb_ary_new(mrb); mrb_gv_set(mrb, mrb_intern_lit(mrb, "__at_exit"), a); }
  mrb_ary_push(mrb, a, b);
  return b;
}

void neo9_at_exit(mrb_state *mrb) {
  mrb_value a = mrb_gv_get(mrb, mrb_intern_lit(mrb, "__at_exit"));
  if (!mrb_array_p(a)) return;
  struct RObject *exc = mrb->exc;
  mrb->exc = 0;
  mrb_gv_set(mrb, mrb_intern_lit(mrb, "$!"), exc ? mrb_obj_value(exc) : mrb_nil_value());
  while (RARRAY_LEN(a)) {
    mrb_funcall(mrb, mrb_ary_pop(mrb, a), "call", 0);
    if (mrb->exc && !exc) { exc = mrb->exc; mrb_gc_protect(mrb, mrb_obj_value(exc)); }
    mrb->exc = 0;
  }
  mrb->exc = exc;
}

void mrb_mruby_neo9_gem_init(mrb_state *mrb) {
  struct RClass *m = mrb_define_module(mrb, "Neo9");
  mrb_define_module_function(mrb, m, "load_file", n9_load_file, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, m, "hint", n9_hint_m, MRB_ARGS_REQ(1));
  mrb_define_method(mrb, mrb->kernel_module, "require_relative", n9_require_relative, MRB_ARGS_REQ(1));
  mrb_define_method(mrb, mrb->kernel_module, "at_exit", n9_at_exit_m, MRB_ARGS_BLOCK());
  neo9_bundle_init(mrb, m);
  neo9_part_init(mrb, m);
}

void mrb_mruby_neo9_gem_final(mrb_state *mrb) { (void)mrb; }
