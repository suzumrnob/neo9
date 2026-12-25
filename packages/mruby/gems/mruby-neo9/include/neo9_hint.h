#ifndef NEO9_HINT_H
#define NEO9_HINT_H
const char *neo9_hint_find(const char *cls, const char *msg);   /* 例外の日本語の説明。なければ 0 */
void neo9_hint_text(const char *cls, const char *msg);
void neo9_hint(mrb_state *mrb, struct RObject *exc);
void neo9_at_exit(mrb_state *mrb);                              /* at_exit に渡されたものを動かす */
int neo9_main(mrb_state *mrb, int argc, char **argv, int *status);   /* まとめた命令と mruby build */
void neo9_bundle_init(mrb_state *mrb, struct RClass *m);
void neo9_part_init(mrb_state *mrb, struct RClass *m);
#endif
