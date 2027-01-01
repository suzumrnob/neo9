// sheet.h: 表の中身。升目、式の計算、CSV の読み書き、行と列の出し入れ、元に戻す (窓は calc.c)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define COLS 256
#define ROWS 10000
enum { NONE, NUM, TEXT, ERR, WAIT };                                       // 升目の値の種類
enum { E_DIV = 1, E_VAL, E_REF, E_NAME, E_NUM, E_SYN, E_CIRC };
static const char *const ename[] = { "", "#DIV/0!", "#VALUE!", "#REF!", "#NAME?", "#NUM!", "#ERROR!", "#CIRC!" };
static const char *const ewhy[] = { "", "0 (または空の升目) で割っています。割る数を確かめてください",
    "計算に文字が混ざっています。指している升目が数字か確かめてください", "指していた升目が消えたか、表の外です。式を書き直してください",
    "知らない名前です。使えるのは SUM AVERAGE MIN MAX COUNT ROUND INT ABS SQRT と、A1 のような升目の名前です",
    "計算できない数になりました (負の数の平方根や、大きすぎる数)", "式の書き方が正しくありません。かっこの数や記号を確かめてください。例: =A1*B1",
    "式が自分自身を指して、ぐるぐる回っています。指す升目を直してください" };
typedef struct { char *s; double v; unsigned char k, st, e; } Cell;         // s は打ったままの文字。st は 0 まだ 1 計算中 2 済み 3 後回し
typedef struct { int k, e; double v; } Val;
static struct { Cell *c; int n; } R[ROWS];
static int nr, nc;                                                          // 使っている行と列の数

static void *need(void *p) { if (!p) { fputs("calc: メモリーが足りません。ほかのプログラムを閉じてください\n", stderr); exit(1); } return p; }
static char *dup_(const char *s, int n) { char *p = need(malloc(n + 1)); memcpy(p, s, n); p[n] = 0; return p; }
static Cell *at(int r, int c) { return r >= 0 && r < ROWS && c >= 0 && c < R[r].n ? R[r].c + c : 0; }
static const char *src(int r, int c) { Cell *p = at(r, c); return p && p->s ? p->s : ""; }
static Cell *room(int r, int c) {
    if (c >= R[r].n) { int n = c + 8 > COLS ? COLS : c + 8; R[r].c = need(realloc(R[r].c, n * sizeof(Cell))); memset(R[r].c + R[r].n, 0, (n - R[r].n) * sizeof(Cell)); R[r].n = n; }
    return R[r].c + c;
}
static void extent(void) { nr = nc = 0; for (int r = 0; r < ROWS; r++) for (int c = 0; c < R[r].n; c++) if (R[r].c[c].s) { nr = r + 1; if (c >= nc) nc = c + 1; } }

// ----- 元に戻す ----- 変えた升目の前の文字をためる。同じ番号のものを、ひとまとめに戻す
typedef struct { int g, r, c; char *s; } Old;
static Old *lg; static int ln, lcap, lcur, group, saved;
static int dirty(void) { return lcur != saved; }
static void step(void) {                                                    // ここから次のひとまとめ
    group++;
    if (lcur == ln && ln > 300000) { int k = ln / 2; while (k < ln && lg[k].g == lg[k - 1].g) k++; for (int i = 0; i < k; i++) free(lg[i].s); memmove(lg, lg + k, (ln - k) * sizeof *lg); ln -= k; lcur -= k; saved = saved >= k ? saved - k : -1; }
}
static void swap(Old *o) { Cell *p = room(o->r, o->c); char *t = p->s; p->s = o->s; o->s = t; }
static void set(int r, int c, const char *s) {                              // s は写す。空なら消す
    if (s && !*s) s = 0;
    const char *was = at(r, c) ? at(r, c)->s : 0; if (!s && !was || s && was && !strcmp(s, was)) return;
    while (ln > lcur) free(lg[--ln].s);
    if (saved > lcur) saved = -1;
    if (ln == lcap) lg = need(realloc(lg, (lcap = lcap ? lcap * 2 : 256) * sizeof *lg));
    lg[ln] = (Old){ group, r, c, s ? dup_(s, strlen(s)) : 0 }; swap(lg + ln); lcur = ++ln;
}
static Old *undo(void) { if (!lcur) return 0; int g = lg[lcur - 1].g; while (lcur && lg[lcur - 1].g == g) swap(lg + --lcur); return lg + lcur; }
static Old *redo(void) { if (lcur == ln) return 0; int g = lg[lcur].g; Old *o = lg + lcur; while (lcur < ln && lg[lcur].g == g) swap(lg + lcur++); return o; }

// ----- 升目の名前 ----- A1、$A$1
typedef struct { int r, c, ar, ac; } Ref;                                   // ar ac は $ が付いているか。表の外なら r = -1
static int alpha(int c) { return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z'; }
static int digit(int c) { return c >= '0' && c <= '9'; }
static int colname(char *o, int c) { int n = 0; if (c >= 26) o[n++] = 'A' + c / 26 - 1; o[n++] = 'A' + c % 26; o[n] = 0; return n; }
static int refname(char *o, Ref a) { char n[4]; if (a.r < 0 || a.r >= ROWS || a.c < 0 || a.c >= COLS) return sprintf(o, "#REF!"); colname(n, a.c); return sprintf(o, "%s%s%s%d", a.ac ? "$" : "", n, a.ar ? "$" : "", a.r + 1); }
static int isref(const char *s, Ref *a) {                                   // 升目の名前なら、その長さ
    const char *p = s; int c = 0, n = 0, r = 0; *a = (Ref){ 0 };
    if (*p == '$') a->ac = 1, p++;
    while (alpha(*p) && n < 4) c = c * 26 + (*p++ & 31), n++;
    if (!n || n > 3) return 0;
    if (*p == '$') a->ar = 1, p++;
    if (!digit(*p)) return 0;
    while (digit(*p)) { if (r < 1000000) r = r * 10 + *p - '0'; p++; }
    if (alpha(*p) || *p == '(' || *p == '_' || *p == '$' || *p == '.') return 0;
    a->r = r < 1 || r > ROWS || c > COLS ? -1 : r - 1; a->c = c - 1; return p - s;
}
// 式の中の升目の名前を、f で書きかえる。範囲なら b に終わりが入る
typedef struct { int kind, at, n, dr, dc; } Move;                           // kind 0 写す (dr dc ずらす)  1 行  2 列 (at から n 個。負なら消す)
static int slide(int i, const Move *m, int end) { if (m->n > 0) return i >= m->at ? i + m->n : i; int k = -m->n; return i < m->at ? i : i >= m->at + k ? i - k : end == 1 ? m->at : end == 2 ? m->at - 1 : -1; }
static void shift(Ref *a, Ref *b, const Move *m) {
    if (!m->kind) { Ref *v[2] = { a, b }; for (int i = 0; i < 2; i++) if (v[i] && v[i]->r >= 0) { if (!v[i]->ar) v[i]->r += m->dr; if (!v[i]->ac) v[i]->c += m->dc; if (v[i]->r < 0 || v[i]->r >= ROWS || v[i]->c < 0 || v[i]->c >= COLS) v[i]->r = -1; } return; }
    #define AX(p) (m->kind == 1 ? &(p)->r : &(p)->c)
    if (a->r < 0 || b && b->r < 0) return;
    if (!b) { int i = slide(*AX(a), m, 0); if (i < 0 || i >= (m->kind == 1 ? ROWS : COLS)) a->r = -1; else *AX(a) = i; return; }
    if (*AX(a) > *AX(b)) { Ref *t = a; a = b; b = t; }
    int i = slide(*AX(a), m, 1), j = slide(*AX(b), m, 2); if (i > j || j >= (m->kind == 1 ? ROWS : COLS)) a->r = b->r = -1; else *AX(a) = i, *AX(b) = j;
}
static char *rewrite(const char *s, const Move *m) {                        // 新しい文字を返す (free する)
    if (*s != '=') return dup_(s, strlen(s));
    char *o = need(malloc(strlen(s) * 4 + 16)), *q = o; int fresh = 1;      // 1 つの名前は "A1" から "#REF!" や "$AA$10000" まで伸びる
    while (*s) { Ref a, b; int n = fresh ? isref(s, &a) : 0;
        if (!n) { fresh = !(alpha(*s) || digit(*s) || *s == '_' || *s == '$' || *s == '.'); *q++ = *s++; continue; }
        s += n; int k = 0; const char *p = s; while (*p == ' ') p++;
        if (*p == ':') { p++; while (*p == ' ') p++; k = isref(p, &b); }
        shift(&a, k ? &b : 0, m);
        if (k && (a.r < 0 || b.r < 0)) q += sprintf(q, "#REF!"), s = p + k;
        else { q += refname(q, a); if (k) *q++ = ':', q += refname(q, b), s = p + k; }
        fresh = 0; }
    *q = 0; return o;
}
// 行か列を at の前に n 個足す (n が負なら消す)。表からはみ出すなら何もせず 0
static int structure(int kind, int a, int n) {
    if (n > 0 && (kind == 1 ? a < nr && nr + n > ROWS : a < nc && nc + n > COLS)) return 0;
    Move m = { kind, a, n }; Old *w = 0; int k = 0, cap = 0; step();
    for (int r = 0; r < nr; r++) for (int c = 0; c < R[r].n; c++) { char *s = R[r].c[c].s; if (!s) continue;
        int i = slide(kind == 1 ? r : c, &m, 0), r2 = kind == 1 ? i : r, c2 = kind == 1 ? c : i; char *t = i < 0 ? 0 : rewrite(s, &m);
        if (t && r2 == r && c2 == c && !strcmp(t, s)) { free(t); continue; }
        if (t) { if (k == cap) w = need(realloc(w, (cap = cap ? cap * 2 : 256) * sizeof *w)); w[k++] = (Old){ 0, r2, c2, t }; }
        set(r, c, 0); }
    for (int i = 0; i < k; i++) set(w[i].r, w[i].c, w[i].s), free(w[i].s);
    free(w); return 1;
}

// ----- 値 ----- 数字として読めるか (前後の空白と、1,234 の形もよい)
static int number(const char *s, double *v) {
    char b[64]; int n = 0, d = 0, comma = 0, g = 0, dot = 0; while (*s == ' ') s++;
    const char *e = s + strlen(s); while (e > s && e[-1] == ' ') e--;
    if (e == s || e - s > 60) return 0;
    if (*s == '+' || *s == '-') { if (*s == '-') b[n++] = '-'; s++; }
    for (; s < e; s++) {
        if (digit(*s)) b[n++] = *s, d++, g++;
        else if (*s == ',' && !dot && (comma ? g == 3 : g >= 1 && g <= 3)) comma = 1, g = 0;
        else if (*s == '.' && !dot && !(comma && g != 3)) b[n++] = '.', dot = 1;
        else if ((*s == 'e' || *s == 'E') && d && !comma) { b[n++] = 'e'; s++; if (s < e && (*s == '+' || *s == '-')) b[n++] = *s++; if (s == e) return 0; for (; s < e; s++) if (digit(*s)) b[n++] = *s; else return 0; break; }
        else return 0; }
    if (!d || comma && !dot && g != 3) return 0;
    b[n] = 0; *v = strtod(b, 0); return isfinite(*v);
}
static int deep, nest;                                                      // 升目をたどる深さ、かっこの深さ
static Val cell(int r, int c);
static Val bad(int e) { return (Val){ ERR, e, 0 }; }
static Val num(double v) { return isfinite(v) ? (Val){ NUM, 0, v } : bad(E_NUM); }
static void sp(const char **p) { while (**p == ' ') ++*p; }
static Val expr(const char **p);
static Val asnum(Val a) { return a.k == TEXT ? bad(E_VAL) : a.k == NONE ? num(0) : a; }
typedef struct { double sum, lo, hi; int n; Val x; } Sum;
static void take(Sum *s, Val a) { if (a.k == NUM) { if (!s->n || a.v < s->lo) s->lo = a.v; if (!s->n || a.v > s->hi) s->hi = a.v; s->sum += a.v; s->n++; } else if (a.k >= ERR && s->x.k != WAIT && (!s->x.k || a.k == WAIT)) s->x = a; }
static void takes(Sum *s, Ref a, Ref b) {
    if (a.r < 0 || b.r < 0) { take(s, bad(E_REF)); return; }
    int r1 = a.r < b.r ? a.r : b.r, r2 = a.r + b.r - r1, c1 = a.c < b.c ? a.c : b.c, c2 = a.c + b.c - c1;
    for (int r = r1; r <= r2 && r < nr; r++) for (int c = c1; c <= c2 && c < R[r].n; c++) if (R[r].c[c].s) take(s, cell(r, c));
}
static Val call(const char *f, int n, const char **p) {
    static const char *const F[] = { "SUM", "AVERAGE", "MIN", "MAX", "COUNT", "ROUND", "INT", "ABS", "SQRT" }; int id = -1;
    for (int i = 0; i < 9; i++) if ((int)strlen(F[i]) == n) { int j = 0; while (j < n && (f[j] & ~32) == F[i][j]) j++; if (j == n) id = i; }
    if (id < 0) return bad(E_NAME);
    Sum s = { 0 }; double x[2] = { 0, 0 }; int k = 0; ++*p; sp(p);
    if (**p == ')') { ++*p; return bad(E_SYN); }
    for (;;) { Ref a, b; sp(p); int l = id < 5 ? isref(*p, &a) : 0; const char *q = *p + l; sp(&q); int done = 0;
        if (l && (*q == ',' || *q == ')')) takes(&s, a, a), *p = q, done = 1;
        else if (l && *q == ':') { q++; sp(&q); l = isref(q, &b); if (!l) return bad(E_SYN); takes(&s, a, b); *p = q + l; done = 1; }
        if (!done) { Val v = asnum(expr(p)); if (v.k == ERR && v.e == E_SYN) return v; if (v.k == NUM && k < 2) x[k] = v.v; take(&s, v); }
        k++; sp(p); if (**p == ',') { ++*p; continue; } if (**p != ')') return bad(E_SYN); ++*p; break; }
    if (id >= 5 && (k > 2 || k > 1 && id != 5)) return bad(E_SYN);
    if (s.x.k) return s.x;
    switch (id) { case 0: return num(s.sum); case 1: return s.n ? num(s.sum / s.n) : bad(E_DIV); case 2: return num(s.n ? s.lo : 0); case 3: return num(s.n ? s.hi : 0); case 4: return num(s.n);
        case 5: { char b[40]; double q = pow(10, trunc(x[1])), y; if (!isfinite(q) || q == 0) return num(x[1] > 0 ? x[0] : 0); y = x[0] * q; if (!isfinite(y) || fabs(y) >= 1e15) return num(x[0]); sprintf(b, "%.15g", y); return num(round(strtod(b, 0)) / q); }   // 1.005 を 1.01 に丸められるように、見えている 15 けたで丸める
        case 6: return num(floor(x[0])); case 7: return num(fabs(x[0])); default: return x[0] < 0 ? bad(E_NUM) : num(sqrt(x[0])); }
}
static Val prim(const char **p) {
    sp(p); Ref a; int n;
    if (**p == '(') { ++*p; Val v = expr(p); sp(p); if (v.k == ERR && v.e == E_SYN) return v; if (**p != ')') return bad(E_SYN); ++*p; return v; }
    if (digit(**p) || **p == '.') { char b[64]; int k = 0, d = 0, t = 0; const char *q = *p;
        while (digit(*q) || *q == '.' && !t) { if (*q == '.') t = 1; else d = 1; if (k > 60) return bad(E_SYN); b[k++] = *q++; }
        if ((*q == 'e' || *q == 'E') && (digit(q[1]) || (q[1] == '+' || q[1] == '-') && digit(q[2]))) { b[k++] = *q++; b[k++] = *q++; while (digit(*q)) { if (k > 60) return bad(E_SYN); b[k++] = *q++; } }
        b[k] = 0; *p = q; return d ? num(strtod(b, 0)) : bad(E_SYN); }
    if (!strncmp(*p, "#REF!", 5)) { *p += 5; return bad(E_REF); }
    if ((n = isref(*p, &a))) { *p += n; return a.r < 0 ? bad(E_REF) : cell(a.r, a.c); }
    if (alpha(**p)) { const char *f = *p; while (alpha(**p)) ++*p; n = *p - f; sp(p); if (**p == '(') return call(f, n, p); return bad(E_NAME); }
    return bad(E_SYN);
}
// 前に付く - は ^ より先 (=-2^2 は 4)。ほかの表ソフトと同じ
static Val sign(const char **p) {
    sp(p); if (nest > 60) return bad(E_SYN); nest++; Val v;
    if (**p == '-' || **p == '+') { int m = *(*p)++ == '-'; v = asnum(sign(p)); if (v.k == NUM && m) v.v = -v.v; }
    else { v = prim(p); sp(p); while (**p == '%') { ++*p; v = asnum(v); v.v /= 100; sp(p); } }
    nest--; return v;
}
static Val two(Val a, Val b, int o) {
    a = asnum(a); b = asnum(b); if (b.k == ERR && b.e == E_SYN) return b; if (a.k == WAIT || b.k == WAIT) return (Val){ WAIT }; if (a.k == ERR) return a; if (b.k == ERR) return b;
    switch (o) { case '+': return num(a.v + b.v); case '-': return num(a.v - b.v); case '*': return num(a.v * b.v); case '/': return b.v ? num(a.v / b.v) : bad(E_DIV); default: return num(pow(a.v, b.v)); }
}
static Val powr(const char **p) { Val a = sign(p); for (sp(p); **p == '^'; sp(p)) { ++*p; a = two(a, sign(p), '^'); } return a; }
static Val term(const char **p) { Val a = powr(p); for (sp(p); **p == '*' || **p == '/'; sp(p)) { int o = *(*p)++; a = two(a, powr(p), o); } return a; }
static Val expr(const char **p) { Val a = term(p); for (sp(p); **p == '+' || **p == '-'; sp(p)) { int o = *(*p)++; a = two(a, term(p), o); } return a; }
static Val cell(int r, int c) {
    Cell *p = at(r, c); if (!p || !p->s) return (Val){ NONE };
    if (p->st == 2) return (Val){ p->k, p->e, p->v };
    if (p->st == 1) return bad(E_CIRC);
    if (p->st == 3) return (Val){ WAIT };
    Val v;
    if (*p->s != '=') { double d; v = number(p->s, &d) ? num(d) : (Val){ TEXT }; }
    else { if (deep >= 100) return (Val){ WAIT };                           // 深すぎる。後の回に回す (recalc)
        p->st = 1; deep++; int was = nest; nest = 0; const char *q = p->s + 1; v = expr(&q); sp(&q); if (*q && !(v.k == ERR && v.e != E_REF)) v = bad(E_SYN); if (v.k == NONE) v = num(0); nest = was; deep--; p = at(r, c);
        if (v.k == WAIT) { p->st = 3; return v; } }
    p->k = v.k; p->e = v.e; p->v = v.v; p->st = 2; return v;
}
// 全部を計算し直す。長くつながった式は、向きを変えながら何回かに分ける。進まなくなったら、残りは回っている
static void recalc(void) {
    extent(); int left = -1, was;
    for (int r = 0; r < nr; r++) for (int c = 0; c < R[r].n; c++) R[r].c[c].st = 0;
    for (int back = 0; ; back ^= 1) { was = left; left = 0;
        for (int r = 0; r < nr; r++) for (int c = 0; c < R[r].n; c++) if (R[r].c[c].st == 3) R[r].c[c].st = 0;
        for (int i = 0; i < nr; i++) { int r = back ? nr - 1 - i : i; for (int j = 0; j < R[r].n; j++) { int c = back ? R[r].n - 1 - j : j; if (R[r].c[c].s && !R[r].c[c].st && cell(r, c).k == WAIT) left++; } }
        left = 0; for (int r = 0; r < nr; r++) for (int c = 0; c < R[r].n; c++) if (R[r].c[c].s && R[r].c[c].st != 2) left++;
        if (!left) return;
        if (left == was) { for (int r = 0; r < nr; r++) for (int c = 0; c < R[r].n; c++) { Cell *p = R[r].c + c; if (p->s && p->st != 2) p->st = 2, p->k = ERR, p->e = E_CIRC; } return; } }
}
// 見せる文字。数字の式は 15 けたまで。ほかは打ったまま
static const char *show(int r, int c, char *b) { Cell *p = at(r, c); if (!p || !p->s) return ""; if (p->k == ERR) return ename[p->e]; if (*p->s != '=') return p->s; sprintf(b, "%.15g", p->v == 0 ? 0 : p->v); return b; }

// ----- CSV ----- (RFC 4180、UTF-8)
static int crlf, bom;
static char why[200];
static int utf8(const unsigned char *s, int n) { for (int i = 0; i < n;) { int c = s[i], k = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : -1; if (k < 0 || !c || i + k >= n + 0 && k) return 0; for (int j = 1; j <= k; j++) if ((s[i + j] & 0xc0) != 0x80) return 0; i += k + 1; } return 1; }
static void wipe(void) { for (int r = 0; r < ROWS; r++) { for (int c = 0; c < R[r].n; c++) free(R[r].c[c].s); free(R[r].c); R[r].c = 0; R[r].n = 0; } while (ln) free(lg[--ln].s); lcur = saved = 0; }
static int read_csv(FILE *f) {                                              // だめなら 0 で、わけは why
    char *b = 0; size_t n = 0, cap = 0, k; do { if (n + 65536 > cap) b = need(realloc(b, cap = cap * 2 + 65536)); k = fread(b + n, 1, 65536, f); n += k; } while (k);
    if (ferror(f)) { free(b); sprintf(why, "読んでいる途中で失敗しました"); return 0; }
    wipe(); char *p = b, *e = b + n; crlf = bom = 0; if (n >= 3 && !memcmp(b, "\xef\xbb\xbf", 3)) p += 3, bom = 1;
    if (!utf8((unsigned char *)p, e - p)) { free(b); sprintf(why, "文字の種類が UTF-8 ではありません。Excel なら「CSV UTF-8」を選んで保存し直してください"); return 0; }
    char *w = need(malloc(n + 1)); int r = 0, c = 0;
    while (p < e) { int m = 0;
        if (*p == '"') { char *q0 = p; for (p++;; p++) { if (p >= e) { int l = 1; for (char *q = b; q < q0; q++) l += *q == '\n'; sprintf(why, "%d 行目の引用符 \" が閉じていません。その行を直してください", l); goto no; } if (*p == '"') { if (p + 1 < e && p[1] == '"') p++; else { p++; break; } } w[m++] = *p; } }
        while (p < e && *p != ',' && *p != '\n' && !(*p == '\r' && (p + 1 == e || p[1] == '\n'))) w[m++] = *p++;
        if (r >= ROWS || c >= COLS) { sprintf(why, "表が大きすぎます。calc で開けるのは %d 行、%d 列までです", ROWS, COLS); goto no; }
        if (m) room(r, c)->s = dup_(w, m);
        if (p >= e) break;
        if (*p == ',') { p++; c++; if (p == e && c >= COLS) { sprintf(why, "列が多すぎます。%d 列までです", COLS); goto no; } continue; }
        if (*p == '\r') crlf = 1, p++; if (p < e) p++; r++; c = 0; }
    free(w); free(b); recalc(); return 1;
no: free(w); free(b); wipe(); recalc(); return 0;
}
static int write_csv(FILE *f, int values) {                                 // values なら、式のかわりに答えを書く。うまくいけば 1
    char b[40]; if (bom && !values) fputs("\xef\xbb\xbf", f);
    for (int r = 0; r < nr; r++) { for (int c = 0; c < nc; c++) { const char *s = values ? show(r, c, b) : src(r, c); if (c) fputc(',', f);
            if (strpbrk(s, ",\"\r\n")) { fputc('"', f); for (; *s; s++) { if (*s == '"') fputc('"', f); fputc(*s, f); } fputc('"', f); } else fputs(s, f); }
        fputs(crlf && !values ? "\r\n" : "\n", f); }
    return !fflush(f) && !ferror(f);
}
