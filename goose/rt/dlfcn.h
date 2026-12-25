/* neo9: Goose の extern "名前" { ... } を、neo9 のモジュールにつなぐ (F$Link と F$Entry)。
   名前の頭で、何で書いたモジュールかを決める:  "calc" は C、"basic09:calc" は BASIC09、"modula2:Calc" は Modula-2 */
#pragma once
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define RTLD_NOW 1
#define RTLD_LOCAL 2
__attribute__((import_module("os9"), import_name("F$Link"))) int n9_link(const char *name);
__attribute__((import_module("os9"), import_name("F$Entry"))) int n9_entry(int mod, const char *func);
__attribute__((import_module("os9"), import_name("F$Pkg"))) int n9_fetch(const char *name);
typedef struct { int mod, lang; char name[64]; } n9_dl;
static char n9_dlwhy[160];
static inline char *dlerror(void) { return n9_dlwhy; }
static inline void *dlopen(const char *a, int b) {
    int lang = !strncmp(a, "basic09:", 8) ? 1 : !strncmp(a, "modula2:", 8) ? 2 : 0;
    if (lang) {
        a += 8;
        setvbuf(stdout, 0, _IOLBF, 0);      /* 部品も自分で字を出すので、順番をそろえる */
    }
    int m = n9_link(a);
    if (m < 0 && !strcmp(a, "SDL2") && n9_fetch("sdl") >= 0) m = n9_link(a);     /* 初めてのときは取り寄せる */
    if (m < 0) {
        if ((m == -221 || m == -216) && !strcmp(a, "qtlib")) snprintf(n9_dlwhy, sizeof n9_dlwhy, "Qt が入っていません。先に  pkg qt  で入れてください (約 22 MB)");
        else if (m == -221 || m == -216) snprintf(n9_dlwhy, sizeof n9_dlwhy, "モジュールが見つかりません");
        else if (m == -249) snprintf(n9_dlwhy, sizeof n9_dlwhy, "main のあるプログラムです。部品は cc -sub などで作り、呼ぶ側のプログラムとは別の名前にしてください");
        else snprintf(n9_dlwhy, sizeof n9_dlwhy, "ERROR #%d", -m);
        return 0;
    }
    n9_dl *d = (n9_dl *)calloc(1, sizeof *d);
    if (!d) return 0;
    const char *leaf = strrchr(a, '/');
    snprintf(d->name, sizeof d->name, "%s", leaf ? leaf + 1 : a);
    d->mod = m;
    d->lang = lang;
    if (lang == 2) {        /* MODULE の BEGIN から END まで */
        char s[80];
        snprintf(s, sizeof s, "%s__init", d->name);
        int e = n9_entry(m, s);
        if (e >= 0) ((int (*)(void))(size_t)e)();
    }
    return d;
}
static inline void *dlsym(void *h, const char *sym) {
    n9_dl *d = (n9_dl *)h;
    char s[200];
    snprintf(s, sizeof s, "%s%s%s", d->lang == 2 ? d->name : "", d->lang == 2 ? "_" : "", sym);
    int e = n9_entry(d->mod, s);
    if (e < 0 && d->lang == 1) {        /* BASIC09 の名前は、大文字と小文字を区別しない */
        for (char *p = s; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        e = n9_entry(d->mod, s);
    }
    return e < 0 ? 0 : (void *)(size_t)e;
}
