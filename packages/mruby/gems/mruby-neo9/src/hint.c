/* hint.c: 例外の名前と文から、何が起きて、どうすればよいかを日本語で出す */
#include <mruby.h>
#include <stdio.h>
#include <string.h>
#include "neo9_hint.h"

static const struct { const char *cls, *in, *say; } n9_hints[] = {   /* 上から順に、in が文の中にあれば当たり */
  { "LoadError", "-- json", "この mruby に JSON はまだ入っていません" },
  { "LoadError", "", "その名前の .rb はありません\n隣のファイルは require_relative \"名前\"、\n今いる場所のファイルは require \"./名前\" と書きます" },
  { "NoMethodError", "for NilClass", "値が nil (何も入っていない) のまま使おうとしました\nその前に値が入っているか、p で中を見て確かめてください" },
  { "NoMethodError", "for Object", "その名前の変数やメソッドはありません\nつづりと、先に値を入れたか、def で作ったかを確かめてください" },
  { "NoMethodError", "", "その名前のメソッドはありません\nつづりと、どの種類の値に使っているかを確かめてください" },
  { "NameError", "constant Regexp", "この mruby に正規表現 (/.../) はまだありません\ninclude? や index、split、start_with? で代わりにできます" },
  { "NameError", "constant JSON", "この mruby に JSON はまだ入っていません" },
  { "NameError", "", "その名前の変数や定数はありません\nつづりと、先に値を入れたかを確かめてください" },
  { "ArgumentError", "wrong number of arguments", "渡した値の数が合いません\ngiven が渡した数、expected が要る数です" },
  { "ArgumentError", "invalid string for number", "数として読めない文字があります\n数字だけにするか、\"12\".to_i のように to_i を使ってください" },
  { "Fiddle::DLError", "がありません", "名前のつづりと、先に部品を作ったかを確かめてください\n部品は /h0/CMDS か今いる場所に置きます。作り方は help part" },
  { "Fiddle::DLError", "main のある", "部品として作り直してください。作り方は help part" },
  { "Fiddle::DLError", "", "作り方と、型の書き方は help part にあります" },
  { "TypeError", "番目の引数は", "宣言の型に合う値を渡してください" },
  { "TypeError", "", "値の種類が合いません (数と文字を足した、など)\nto_s で文字に、to_i で数にそろえてください" },
  { "ZeroDivisionError", "", "0 で割りました\n割る数が 0 でないか、先に確かめてください" },
  { "KeyError", "", "その名前の項目はありません\nkeys で、ある名前を確かめてください" },
  { "FrozenError", "", "変えられない値を変えようとしました\ndup で写しを作ってから変えてください" },
  { "SystemStackError", "", "メソッドが自分を呼び続けています\n終わる条件を確かめてください" },
  { "SyntaxError", "", "書き方がまちがっているか、途中で終わっています\n行の番号のあたりで、end や ) や \" の数を確かめてください" },
  { "Errno::ENOENT", "", "その名前のファイルやフォルダーはありません\ndir で名前を、pd で今いる場所を確かめてください" },
};

const char *neo9_hint_find(const char *cls, const char *msg) {
  for (size_t i = 0; i < sizeof n9_hints / sizeof *n9_hints; i++) if (!strcmp(cls, n9_hints[i].cls) && strstr(msg, n9_hints[i].in)) return n9_hints[i].say;
  return 0;
}

void neo9_hint_text(const char *cls, const char *msg) {
  const char *p = neo9_hint_find(cls, msg);
  if (!p) return;
  fflush(stdout);
  fputs("  ", stderr);
  for (; *p; p++) { fputc(*p, stderr); if (*p == '\n') fputs("  ", stderr); }
  fputc('\n', stderr);
}

void neo9_hint(mrb_state *mrb, struct RObject *exc) {
  int ai = mrb_gc_arena_save(mrb);
  mrb_value e = mrb_obj_value(exc);
  const char *c = mrb_obj_classname(mrb, e);
  mrb->exc = 0;
  mrb_value s = mrb_obj_as_string(mrb, e);
  mrb->exc = 0;
  neo9_hint_text(c ? c : "", mrb_string_p(s) ? mrb_string_value_cstr(mrb, &s) : "");
  mrb_gc_arena_restore(mrb, ai);
}
