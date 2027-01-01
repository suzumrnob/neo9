// calc: CSV を読み書きする、小さな表。升目に数字か =A1*B1 のような式を入れる
//   calc [表.csv]        窓で開く。パイプの途中なら、閉じたときに答えを次へ渡す
//   calc -p [表.csv]     窓を出さずに、式を答えに変えて出す
//   cc calc.c -o calc
#include <gfx.h>
#include <unistd.h>
#include "sheet.h"
#define W 900
#define H 600
#define TB 36               // 上のボタンの高さ
#define EY 68               // 入力の行の下
#define GY 92               // 升目の上 (列の名前の下)
#define GX 52               // 升目の左
#define GB (H - 28)         // 升目の下
#define GR (W - 14)         // 升目の右
#define RH 24
#define LINES ((GB - GY) / RH)
#define BK K_BS

static char name[300];                                                      // 保存する先。なければ空
static int cr, cc, ar, ac, tr, tc, wide[COLS];                              // 今の升目、選んだ範囲のもう一方の端、左上に見えている升目、列の幅
static int mode;                                                            // 0 選ぶ 1 打ちこむ (矢印で決まる) 2 直す (矢印は文字の間) 3 名前を尋ねる
static char eb[4096]; static int en, ep;                                    // 打っている文字、長さ、字の間の位置 (バイト)
static int ps, pe, pr, pc, pr0, pc0, pt;                                    // 式に指した升目: eb の中の位置、今の升目、始めの升目、指している最中か
static char say[300]; static int shiftk, ctrlk, drag, bar, pipeout, done, after;
static volatile int sig;
static struct { char *s; int r, c; } *clip; static int cn, ch, cw, cr0, cc0; // 写したもの
static struct { char text[300]; const char *b[3]; int n, on, what; } Q;     // 尋ねる箱。what 1 閉じる 2 上書き

static void onsig(int s) { sig = s; }
static int lo(int a, int b) { return a < b ? a : b; }
static int hi(int a, int b) { return a > b ? a : b; }
static int clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static int put8(char *o, int c) { if (c < 0x80) { o[0] = c; return 1; } if (c < 0x800) { o[0] = 0xc0 | c >> 6; o[1] = 0x80 | c & 63; return 2; } if (c < 0x10000) { o[0] = 0xe0 | c >> 12; o[1] = 0x80 | c >> 6 & 63; o[2] = 0x80 | c & 63; return 3; } o[0] = 0xf0 | c >> 18; o[1] = 0x80 | c >> 12 & 63; o[2] = 0x80 | c >> 6 & 63; o[3] = 0x80 | c & 63; return 4; }
// 画面に出す形: 改行は ↵ にし、長すぎるものは切る
static const char *plain(const char *s, int n) { static char o[4400]; int k = 0; for (int i = 0; i < n && s[i] && k < 4300; i++) { if (s[i] == '\n') k += put8(o + k, 0x21b5); else if (s[i] == '\r' || s[i] == '\t') o[k++] = ' '; else o[k++] = s[i]; } while (k && k >= 4300 && (o[k - 1] & 0xc0) == 0x80) k--; if (k >= 4300 && k) k--; o[k] = 0; return o; }
static double textn(const char *s, int n) { return gfx_textw(plain(s, n)); }

// ----- 見える場所 -----
static int colx(int c) { int x = GX; for (int i = tc; i < c; i++) x += wide[i]; return x; }
static int lastcol(void) { int c = tc, x = GX; while (c < COLS && x + wide[c] <= GR) x += wide[c++]; return hi(tc, c - 1); }  // 全部見えている、いちばん右の列
static void look(int r, int c) { if (r < tr) tr = r; if (r >= tr + LINES) tr = r - LINES + 1; if (c < tc) tc = c; while (c > lastcol()) tc++; }
static void go(int r, int c, int ext) { cr = clamp(r, 0, ROWS - 1); cc = clamp(c, 0, COLS - 1); if (!ext) ar = cr, ac = cc; look(cr, cc); }
static int hit(int x, int y, int *r, int *c) { *r = clamp(tr + (y - GY) / RH, 0, ROWS - 1); if (y < GY) *r = hi(0, tr - 1); int q = GX, k = tc; while (k < COLS - 1 && q + wide[k] <= x) q += wide[k++]; *c = x < GX ? hi(0, tc - 1) : k; return x >= GX && x < GR && y >= GY && y < GB; }

// ----- 変える -----
static void fresh(void) { recalc(); ar = clamp(ar, 0, ROWS - 1); ac = clamp(ac, 0, COLS - 1); }
static void edit(int m, const char *s) { mode = m; en = ep = strlen(s); memcpy(eb, s, en + 1); pt = 0; }
static void reopen(void) { const char *s = src(cr, cc); if (strlen(s) > 4000) { strcpy(say, "この升目は文字が長すぎて、ここでは直せません"); return; } edit(2, s); }
// 全角で打った数字と式は、半角に直す (＝Ａ１＊２ でもよい)
static void half(char *s) {
    char t[4096]; int k = 0; double v; for (char *p = s; *p;) { unsigned char *q = (unsigned char *)p; if (q[0] == 0xef && (q[1] == 0xbc || q[1] == 0xbd)) { int u = (q[0] & 15) << 12 | (q[1] & 63) << 6 | q[2] & 63; if (u >= 0xff01 && u <= 0xff5e) { t[k++] = u - 0xfee0; p += 3; continue; } } if (q[0] == 0xe3 && q[1] == 0x80 && q[2] == 0x80) { t[k++] = ' '; p += 3; continue; } if (q[0] == 0xc3 && (q[1] == 0x97 || q[1] == 0xb7)) { t[k++] = q[1] == 0x97 ? '*' : '/'; p += 2; continue; } t[k++] = *p++; }
    t[k] = 0; if (*t == '=' || number(t, &v)) strcpy(s, t);
}
static void commit(void) { if (mode != 1 && mode != 2) return; mode = 0; half(eb); step(); set(cr, cc, eb); fresh(); }
static int sel(int *r1, int *c1, int *r2, int *c2) { *r1 = lo(cr, ar); *r2 = hi(cr, ar); *c1 = lo(cc, ac); *c2 = hi(cc, ac); return *r1 != *r2 || *c1 != *c2; }
static void copy(int cut) {
    int r1, c1, r2, c2; sel(&r1, &c1, &r2, &c2); for (int i = 0; i < cn; i++) free(clip[i].s); cn = 0;
    ch = r2 - r1 + 1; cw = c2 - c1 + 1; cr0 = r1; cc0 = c1; int cap = 0;
    for (int r = r1; r <= r2 && r < nr; r++) for (int c = c1; c <= c2 && c < nc; c++) if (*src(r, c)) cap++;
    clip = need(realloc(clip, (cap + 1) * sizeof *clip));
    for (int r = r1; r <= r2 && r < nr; r++) for (int c = c1; c <= c2 && c < nc; c++) if (*src(r, c)) clip[cn].s = dup_(src(r, c), strlen(src(r, c))), clip[cn].r = r - r1, clip[cn++].c = c - c1;
    if (cut) { step(); for (int i = 0; i < cn; i++) set(r1 + clip[i].r, c1 + clip[i].c, 0); fresh(); }
    sprintf(say, "%d 個の升目を%s。Ctrl+V で置きます (この窓の中だけ)", ch * cw, cut ? "切り取りました" : "写しました");
}
// 選んだ範囲が、写したもののちょうど何倍かなら、くり返して埋める。そうでなければ左上から 1 つだけ置く
static void paste(void) {
    if (!ch) { strcpy(say, "写したものがありません。先に Ctrl+C で写してください"); return; }
    int r1, c1, r2, c2; sel(&r1, &c1, &r2, &c2); int th = r2 - r1 + 1, tw = c2 - c1 + 1, ny = th % ch ? 1 : th / ch, nx = tw % cw ? 1 : tw / cw;
    if (r1 + ch * ny > ROWS || c1 + cw * nx > COLS) { strcpy(say, "表からはみ出すので置けません。もっと左上に置いてください"); return; }
    char *has = need(calloc(ch, cw)); for (int i = 0; i < cn; i++) has[clip[i].r * cw + clip[i].c] = 1;
    step(); for (int r = r1; r < r1 + ch * ny && r < nr; r++) for (int c = c1; c < c1 + cw * nx && c < nc; c++) if (!has[(r - r1) % ch * cw + (c - c1) % cw]) set(r, c, 0);
    free(has);
    for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) for (int i = 0; i < cn; i++) { Move m = { 0, 0, 0, r1 + y * ch - cr0, c1 + x * cw - cc0 }; char *t = rewrite(clip[i].s, &m); set(r1 + y * ch + clip[i].r, c1 + x * cw + clip[i].c, t); free(t); }
    fresh(); ar = r1; ac = c1; cr = r1 + ch * ny - 1; cc = c1 + cw * nx - 1;
}
static void clear_(void) { int r1, c1, r2, c2; sel(&r1, &c1, &r2, &c2); step(); for (int r = r1; r <= r2 && r < nr; r++) for (int c = c1; c <= c2 && c < nc; c++) set(r, c, 0); fresh(); }
// 合計と平均: 選んだ範囲のすぐ下に。1 つだけ選んでいるなら、その升目に、上 (なければ左) の続いた数字の分を
static void total(const char *f) {
    int r1, c1, r2, c2; char b[64], x[4], y[4];
    if (sel(&r1, &c1, &r2, &c2)) {
        if (r1 == r2) { if (c2 + 1 >= COLS || *src(r1, c2 + 1)) { strcpy(say, "右の升目が空いていないので、入れられません"); return; } colname(x, c1); colname(y, c2); sprintf(b, "=%s(%s%d:%s%d)", f, x, r1 + 1, y, r1 + 1); step(); set(r1, c2 + 1, b); fresh(); go(r1, c2 + 1, 0); return; }
        for (int c = c1; c <= c2; c++) if (r2 + 1 >= ROWS || *src(r2 + 1, c)) { strcpy(say, "すぐ下の行が空いていないので、入れられません。行を足してください"); return; }
        step(); for (int c = c1; c <= c2; c++) { colname(x, c); sprintf(b, "=%s(%s%d:%s%d)", f, x, r1 + 1, x, r2 + 1); set(r2 + 1, c, b); } fresh(); cr = ar = r2 + 1; cc = c1; ac = c2; look(cr, cc); return; }
    int r = cr, c = cc; if (*src(cr, cc)) { strcpy(say, "空いている升目を選んでから押してください。数字の列のすぐ下が便利です"); return; }
    while (r > 0 && cell(r - 1, cc).k == NUM) r--;
    while (c > 0 && cell(cr, c - 1).k == NUM) c--;
    colname(x, cc); if (r < cr) sprintf(b, "=%s(%s%d:%s%d)", f, x, r + 1, x, cr); else if (c < cc) { colname(x, c); colname(y, cc - 1); sprintf(b, "=%s(%s%d:%s%d)", f, x, cr + 1, y, cr + 1); } else { strcpy(say, "上にも左にも数字がありません。数字の列のすぐ下を選んでください"); return; }
    step(); set(cr, cc, b); fresh(); sprintf(say, "%s を入れました", b);
}
static void lines(int kind, int add) {
    int r1, c1, r2, c2; sel(&r1, &c1, &r2, &c2); int a = kind == 1 ? r1 : c1, n = kind == 1 ? r2 - r1 + 1 : c2 - c1 + 1;
    if (!structure(kind, a, add ? n : -n)) { sprintf(say, "表がいっぱいで足せません (%d 行、%d 列まで)", ROWS, COLS); return; }
    if (kind == 2) { if (add) { memmove(wide + a + n, wide + a, (COLS - a - n) * sizeof *wide); for (int i = a; i < a + n; i++) wide[i] = 84; } else { memmove(wide + a, wide + a + n, (COLS - a - n) * sizeof *wide); for (int i = COLS - n; i < COLS; i++) wide[i] = 84; } }
    fresh(); if (!add) { if (kind == 1) cr = ar = r1; else cc = ac = c1; }
    sprintf(say, "%d %sを%s。Ctrl+Z で戻せます", n, kind == 1 ? "行" : "列", add ? "足しました" : "消しました");
}
static void back(int re) { Old *o = re ? redo() : undo(); if (!o) { strcpy(say, re ? "やり直すものがありません" : "戻すものがありません"); return; } int r = o->r, c = o->c; fresh(); go(r, c, 0); }

// ----- 保存と終わり -----
static void ask(int what, const char *t, const char *a, const char *b, const char *c) { Q.what = what; Q.on = 0; Q.b[0] = a; Q.b[1] = b; Q.b[2] = c; Q.n = c ? 3 : 2; snprintf(Q.text, sizeof Q.text, "%s", t); }
static int save(void) {                                                     // 別の名前で書き終えてから入れかえる。途中で失敗しても、前のファイルは残る
    char t[320]; snprintf(t, sizeof t, "%s.new", name); FILE *f = fopen(t, "wb"); int ok = f && write_csv(f, 0); if (f && fclose(f)) ok = 0;
    if (ok && rename(t, name)) { remove(name); ok = !rename(t, name); if (!ok) { snprintf(say, sizeof say, "名前を変えられませんでした。表は %s に残っています", t); return 0; } }
    if (!ok) { remove(t); snprintf(say, sizeof say, "%.180s に保存できませんでした。場所と空きを確かめて、別の名前で試してください", name); name[0] = 0; return 0; }
    saved = lcur; snprintf(say, sizeof say, "%.200s に保存しました (式は式のまま)", name); return 1;
}
static void saveas(void) { strcpy(say, "保存する名前を打って Enter。やめるときは Esc"); edit(3, "hyou.csv"); ep = 4; }
static void savenow(void) { if (*name) { if (save() && after) done = 1; after = 0; } else saveas(); }
static void named(void) {                                                   // 名前が決まった
    while (en && eb[en - 1] == ' ') eb[--en] = 0;
    if (!en) { strcpy(say, "名前がありません。hyou.csv のように打ってください"); return; }
    if (en > 250) { strcpy(say, "名前が長すぎます"); return; }
    strcpy(name, eb); mode = 0; FILE *f = fopen(name, "rb"); if (f) { fclose(f); char b[300]; snprintf(b, sizeof b, "%.200s はもうあります。上書きしますか?", name); ask(2, b, "上書きする", "やめる", 0); Q.on = 1; return; }
    savenow();
}
static void leave(void) {
    commit(); if (!dirty()) { done = 1; return; }
    if (pipeout && !*name) ask(1, "この表を、次の命令へ渡しますか?", "渡して閉じる", "戻る", 0);
    else if (pipeout) ask(1, "変えたところを保存しますか? 答えは、どちらでも次の命令へ渡します", "保存して閉じる", "保存しないで閉じる", "戻る");
    else ask(1, "変えたところを保存しますか?", "保存して閉じる", "保存しないで閉じる", "戻る");
}
static void answer(int i) {
    int what = Q.what, last = i == Q.n - 1; Q.what = 0;
    if (what == 2) { if (last) { name[0] = 0; saveas(); } else savenow(); return; }
    if (last) return;
    if (i == 1 || Q.n == 2) done = 1; else after = 1, savenow();
}

// ----- 式の中で升目を指す ----- = や + のすぐ後なら、押した升目や矢印の先の名前が入る
static int canpoint(void) { if (mode != 1 && mode != 2 || *eb != '=' && strncmp(eb, "＝", 3)) return 0; if (pt && ep == pe) return 1; int i = ep; while (i && eb[i - 1] == ' ') i--; if (i >= 3 && !strncmp(eb + i - 3, "＝", 3)) return 1; return i && strchr("=+-*/^(,:", eb[i - 1]) != 0; }
static void point(int r, int c, int ext) {
    if (!pt) ps = pe = ep, pt = 1; r = clamp(r, 0, ROWS - 1); c = clamp(c, 0, COLS - 1); if (!ext) pr0 = r, pc0 = c; pr = r; pc = c;
    char b[40]; int k; if (pr0 == pr && pc0 == pc) k = refname(b, (Ref){ pr, pc }); else { k = refname(b, (Ref){ lo(pr0, pr), lo(pc0, pc) }); b[k++] = ':'; k += refname(b + k, (Ref){ hi(pr0, pr), hi(pc0, pc) }); }
    if (en - (pe - ps) + k > 4000) return;
    memmove(eb + ps + k, eb + pe, en - pe + 1); memcpy(eb + ps, b, k); en += k - (pe - ps); ep = pe = ps + k; look(r, c);
}
static void type(int c) { if (c < 32 || c == 127) return; if (!mode) edit(1, ""); char b[4]; int k = put8(b, c); pt = 0; if (en + k > 4000) { strcpy(say, "これより長くは打てません"); return; } memmove(eb + ep + k, eb + ep, en - ep + 1); memcpy(eb + ep, b, k); en += k; ep += k; }
static int prev(int i) { if (i) i--; while (i && (eb[i] & 0xc0) == 0x80) i--; return i; }
static int next(int i) { if (i < en) i++; while (i < en && (eb[i] & 0xc0) == 0x80) i++; return i; }
static void erase(int a, int b) { memmove(eb + a, eb + b, en - b + 1); en -= b - a; ep = a; pt = 0; }

// ----- 上のボタン -----
static const struct { const char *t; int x, w; } B[] = { { "保存", 8, 52 }, { "元に戻す", 72, 80 }, { "やり直す", 156, 80 }, { "合計", 248, 52 }, { "平均", 304, 52 }, { "行を足す", 368, 80 }, { "行を消す", 452, 80 }, { "列を足す", 544, 80 }, { "列を消す", 628, 80 } };
static void button(int i) {
    if (mode == 3) return; commit();
    switch (i) { case 0: after = 0; savenow(); break; case 1: back(0); break; case 2: back(1); break; case 3: total("SUM"); break; case 4: total("AVERAGE"); break; default: lines(i < 7 ? 1 : 2, i & 1); }
}
static int qx(int i) { return W / 2 - Q.n * 90 + i * 180; }
#define QY 270

static void key(int k, int ch_) {
    int letter = k >= 'A' && k <= 'Z' && !ch_ ? k : 0, pg = LINES - 1;      // Ctrl と一緒の英字は、文字が 0 で届く
    if (Q.what) { if (k == K_ESC) answer(Q.n - 1); else if (k == K_ENTER) answer(Q.on); else if (k == K_LEFT) Q.on = hi(0, Q.on - 1); else if (k == K_RIGHT) Q.on = lo(Q.n - 1, Q.on + 1); else if (k == K_TAB) Q.on = (Q.on + 1) % Q.n; return; }
    if (mode) {
        if (k == K_ESC) { if (mode == 3) after = 0; mode = 0; pt = 0; return; }
        if (mode == 3 && k == K_ENTER) { named(); return; }
        if (mode < 3 && (k == K_ENTER || k == K_TAB)) { commit(); int s = shiftk ? -1 : 1; go(cr + (k == K_ENTER ? s : 0), cc + (k == K_TAB ? s : 0), 0); return; }
        if (k >= 37 && k <= 40 && mode < 3 && (mode == 1 || pt) && canpoint()) { int r = pt ? pr : cr, c = pt ? pc : cc; point(r + (k == K_DOWN) - (k == K_UP), c + (k == K_RIGHT) - (k == K_LEFT), pt && shiftk); return; }
        if (mode == 1 && k >= 37 && k <= 40 || mode == 2 && (k == K_UP || k == K_DOWN)) { commit(); go(cr + (k == K_DOWN) - (k == K_UP), cc + (k == K_RIGHT) - (k == K_LEFT), 0); return; }
        if (k == K_LEFT) ep = prev(ep), pt = 0; else if (k == K_RIGHT) ep = next(ep), pt = 0; else if (k == 36) ep = 0, pt = 0; else if (k == 35) ep = en, pt = 0;
        else if (k == BK) { int a = prev(ep); erase(a, ep); } else if (k == 46) erase(ep, next(ep));
        else if (k == 113 && mode == 1) mode = 2, pt = 0;
        else if (letter == 'S' && mode < 3) { commit(); button(0); }
        else if (ch_ >= 32) type(ch_);
        return; }
    if (letter) { switch (letter) { case 'S': button(0); break; case 'Z': back(shiftk); break; case 'Y': back(1); break; case 'X': copy(1); break; case 'V': paste(); break; case 'A': ar = ac = 0; cr = hi(0, nr - 1); cc = hi(0, nc - 1); break; } return; }
    switch (k) {
        case K_UP: go(ctrlk ? 0 : cr - 1, cc, shiftk); return; case K_DOWN: go(ctrlk ? hi(0, nr - 1) : cr + 1, cc, shiftk); return;
        case K_LEFT: go(cr, ctrlk ? 0 : cc - 1, shiftk); return; case K_RIGHT: go(cr, ctrlk ? hi(0, nc - 1) : cc + 1, shiftk); return;
        case K_ENTER: go(cr + (shiftk ? -1 : 1), cc, 0); return; case K_TAB: go(cr, cc + (shiftk ? -1 : 1), 0); return;
        case 33: tr = hi(0, tr - pg); go(cr - pg, cc, shiftk); return; case 34: tr = lo(ROWS - LINES, tr + pg); go(cr + pg, cc, shiftk); return;
        case 36: go(ctrlk ? 0 : cr, 0, shiftk); return; case 35: go(ctrlk ? hi(0, nr - 1) : cr, hi(0, nc - 1), shiftk); return;
        case BK: case 46: clear_(); return; case 113: reopen(); return; case K_ESC: leave(); return; }
    if (ch_ >= 32) type(ch_);
}
static void down(int x, int y) {
    static double last; static int lr = -1, lc; int r, c; double now = gfx_time();
    if (Q.what) { for (int i = 0; i < Q.n; i++) if (x >= qx(i) + 6 && x < qx(i) + 174 && y >= QY + 50 && y < QY + 84) { answer(i); return; } return; }
    if (y < TB) { for (int i = 0; i < 9; i++) if (x >= B[i].x && x < B[i].x + B[i].w) button(i); return; }
    if (mode == 3) return;
    if (y < EY) { if (!mode) reopen(); return; }
    if (x >= GR && y >= GY && y < GB) { commit(); bar = 1; return; }
    if (y < GY && x >= GX && x < GR) { commit(); hit(x, GY, &r, &c); ar = 0; ac = cc = c; cr = hi(0, nr - 1); return; }   // 列の名前: 列ごと選ぶ
    if (x < GX && y >= GY && y < GB) { commit(); r = clamp(tr + (y - GY) / RH, 0, ROWS - 1); cr = ar = r; ac = 0; cc = hi(0, nc - 1); return; }
    if (!hit(x, y, &r, &c)) return;
    if (canpoint()) { point(r, c, pt && shiftk); drag = 2; return; }
    commit(); int two = r == lr && c == lc && now - last < 450; go(r, c, shiftk); drag = 1; last = now; lr = r; lc = c; if (two) reopen(), drag = 0;
}
static void move(int x, int y) {
    int r, c; if (bar) { int n = hi(nr + 5, LINES); tr = clamp((double)(y - GY) / (GB - GY) * n - LINES / 2., 0, hi(0, n - LINES)); return; }
    if (!drag) return; hit(x, y, &r, &c); if (drag == 1) { if (r != cr || c != cc) go(r, c, 1); } else if (r != pr || c != pc) point(r, c, 1);
}

// ----- 描く -----
static void txt(double x, double y, const char *s, int col) { gfx_color(col); gfx_text(x, y, s); }
static void fitted(int r, int c, int x, int w, int y) {                     // 数字は右、文字は左。入らない数字は、けたを減らすか ###
    char b[400]; Cell *p = at(r, c); if (!p || !p->s) return; const char *s = show(r, c, b); int k = p->k; double tw = textn(s, 400);
    if (k == NUM && tw > w - 10) { for (int d = 10; d >= 3; d--) { sprintf(b, "%.*g", d, p->v); if ((tw = gfx_textw(b)) <= w - 10) break; } if (tw > w - 10) strcpy(b, "###"), tw = gfx_textw(b); s = b; }
    gfx_clip(lo(x + 2, GR), y, hi(1, lo(w - 4, GR - x - 2)), RH); txt(k == NUM ? x + w - 6 - tw : k == ERR ? x + (w - tw) / 2 : x + 6, y + 4, plain(s, 400), k == ERR ? 0xc02020 : 0x202428); gfx_clip(0, 0, 0, 0);
}
static void grow(void) { char b[400]; for (int c = tc, x = GX; c < COLS && x < GR; x += wide[c++]) for (int r = tr; r < tr + LINES && r < nr; r++) if (*src(r, c)) { int w = textn(show(r, c, b), 400) + 14; if (w > 260) w = 260; if (w > wide[c]) wide[c] = w; } }
static void draw(void) {
    int r1, c1, r2, c2, many = sel(&r1, &c1, &r2, &c2); char b[400];
    gfx_clear(0xffffff); gfx_font(14, 0); grow();
    gfx_color(0xe9e6da); gfx_bar(0, 0, W, TB); for (int i = 0; i < 9; i++) { gfx_color(0xfbfaf4); gfx_round(B[i].x, 5, B[i].w, 26, 5); txt(B[i].x + (B[i].w - gfx_textw(B[i].t)) / 2, 9, B[i].t, 0x303030); }
    { const char *f = *name ? name : pipeout ? "(パイプ)" : "(名前なし)"; const char *q = strrchr(f, '/'); snprintf(b, sizeof b, "%.80s%s", q ? q + 1 : f, dirty() ? " *" : ""); gfx_clip(716, 0, W - 716, TB); txt(hi(720, W - 10 - (int)gfx_textw(b)), 9, b, dirty() ? 0xb04010 : 0x606060); gfx_clip(0, 0, 0, 0); }
    // 入力の行
    gfx_color(0xf4f2ea); gfx_bar(0, TB, W, EY - TB); int k = refname(b, (Ref){ cr, cc }); (void)k; if (mode == 3) strcpy(b, "名前"); txt(10, TB + 7, b, 0x303030);
    gfx_color(0xffffff); gfx_bar(68, TB + 3, W - 76, EY - TB - 6); gfx_color(mode ? 0xe0662a : 0xc8c4b4); gfx_box(68, TB + 3, W - 76, EY - TB - 6);
    gfx_clip(72, TB, W - 84, EY - TB); if (mode) { double cx = textn(eb, ep), off = cx > W - 110 ? cx - (W - 110) : 0; txt(75 - off, TB + 7, plain(eb, en), 0x202428); gfx_color(0xe0662a); gfx_bar(75 - off + cx, TB + 6, 2, 20); } else txt(75, TB + 7, plain(src(cr, cc), 400), 0x202428); gfx_clip(0, 0, 0, 0);
    // 名前の列と行、升目
    gfx_color(0xece9dd); gfx_bar(0, EY, W, GY - EY); gfx_bar(0, EY, GX, GB - EY);
    for (int c = tc, x = GX; c < COLS && x < GR; x += wide[c++]) { int w = lo(wide[c], GR - x); if (c >= c1 && c <= c2) { gfx_color(0xf3cdb4); gfx_bar(x, EY, w, GY - EY); } colname(b, c); gfx_clip(x, EY, w, GY - EY); txt(x + (wide[c] - gfx_textw(b)) / 2, EY + 4, b, 0x505050); gfx_clip(0, 0, 0, 0); }
    for (int i = 0; i < LINES && tr + i < ROWS; i++) { int r = tr + i, y = GY + i * RH; if (r >= r1 && r <= r2) { gfx_color(0xf3cdb4); gfx_bar(0, y, GX, RH); } sprintf(b, "%d", r + 1); txt(GX - 6 - gfx_textw(b), y + 4, b, 0x505050);
        for (int c = tc, x = GX; c < COLS && x < GR; x += wide[c++]) { int w = lo(wide[c], GR - x), in = many && r >= r1 && r <= r2 && c >= c1 && c <= c2, pin = pt && mode && r >= lo(pr0, pr) && r <= hi(pr0, pr) && c >= lo(pc0, pc) && c <= hi(pc0, pc); if (in || pin) { gfx_color(pin ? 0xd5e8fb : 0xfdeee4); gfx_bar(x, y, w, RH); } fitted(r, c, x, wide[c], y); } }
    gfx_color(0xdcd8ca); for (int i = 0; i <= LINES; i++) gfx_bar(0, GY + i * RH, GR, 1); for (int c = tc, x = GX; c < COLS && x <= GR; x += wide[c++]) gfx_bar(x, EY, 1, GB - EY);
    if (cr >= tr && cr < tr + LINES && cc >= tc && colx(cc) < GR) { int x = colx(cc), y = GY + (cr - tr) * RH, w = wide[cc]; if (mode == 1 || mode == 2) { double tw = textn(eb, en) + 14; if (tw > w) w = tw; w = lo(w, GR - x); gfx_color(0xffffff); gfx_bar(x, y, w, RH); gfx_clip(x, y, w, RH); double cx = textn(eb, ep), off = cx > w - 12 ? cx - (w - 12) : 0; txt(x + 6 - off, y + 4, plain(eb, en), 0x202428); gfx_color(0xe0662a); gfx_bar(x + 6 - off + cx, y + 3, 1.5, 18); gfx_clip(0, 0, 0, 0); } w = lo(w, GR - x); gfx_color(0xe0662a); gfx_pen(2); gfx_box(x, y, w, RH); gfx_pen(1); }
    // 右の帯、下の知らせ
    { int n = hi(nr + 5, hi(tr + LINES, LINES)); double a = GB - GY; gfx_color(0xf0eee6); gfx_bar(GR, GY, W - GR, a); gfx_color(0xc4bfae); gfx_round(GR + 3, GY + a * tr / n, 8, fmax(20, a * LINES / n), 4); }
    gfx_color(0xe9e6da); gfx_bar(0, GB, W, H - GB); Cell *p = at(cr, cc); int err = !mode && !*say && p && p->s && p->k == ERR;
    if (*say) snprintf(b, sizeof b, "%s", say); else if (mode == 1 || mode == 2) strcpy(b, *eb == '=' ? "式: 升目を押すか矢印で指せます。Enter で決める、Esc でやめる" : "Enter で下へ、Tab で右へ。Esc でやめる"); else if (err) snprintf(b, sizeof b, "%s: %s", ename[p->e], ewhy[p->e]); else strcpy(b, "数字や = で始まる式を打つ。F2 か 2 回押しで直す。Esc で閉じる");
    gfx_font(13, 0); txt(10, GB + 6, b, err ? 0xc02020 : 0x404040);
    if (many && !err && !*say && !mode) { Sum s = { 0 }; takes(&s, (Ref){ r1, c1 }, (Ref){ r2, c2 }); if (s.n) { snprintf(b, sizeof b, "合計 %.10g   平均 %.6g   数字 %d 個", s.sum, s.sum / s.n, s.n); double tw = gfx_textw(b); gfx_color(0xe9e6da); gfx_bar(W - tw - 30, GB, tw + 30, H - GB); txt(W - 12 - tw, GB + 6, b, 0x202428); } }
    if (Q.what) { gfx_color(0x000000); gfx_alpha(70); gfx_bar(0, 0, W, H); gfx_alpha(255); gfx_font(15, 0); double tw = fmax(gfx_textw(Q.text), Q.n * 180) + 50; gfx_color(0xfbfaf4); gfx_round((W - tw) / 2, QY - 22, tw, 126, 10); txt((W - gfx_textw(Q.text)) / 2, QY + 4, Q.text, 0x202428); gfx_font(14, 0);
        for (int i = 0; i < Q.n; i++) { gfx_color(i == Q.on ? 0xe0662a : 0xe4e0d2); gfx_round(qx(i) + 6, QY + 50, 168, 34, 6); txt(qx(i) + 90 - gfx_textw(Q.b[i]) / 2, QY + 58, Q.b[i], i == Q.on ? 0xffffff : 0x303030); } }
    gfx_flip();
}

int main(int an, char **av) {
    int values = an > 1 && !strcmp(av[1], "-p"), n = an - 1 - values; const char *file = n ? av[an - 1] : 0;
    if (n > 1 || file && *file == '-') { fputs("使い方: calc [表.csv]   calc -p [表.csv] (窓を出さずに、式を答えに変えて出す)\n", stderr); return 1; }
    if (file && strlen(file) > 250) { fputs("calc: ファイルの名前が長すぎます\n", stderr); return 1; }
    for (int i = 0; i < COLS; i++) wide[i] = 84;
    pipeout = !isatty(1);
    if (file || values || !isatty(0)) { FILE *f = file ? fopen(file, "rb") : stdin;
        if (!f && values) { fprintf(stderr, "calc: %s がありません。名前を確かめてください\n", file); return 1; }
        if (f && !read_csv(f)) { fprintf(stderr, "calc: %s: %s\n", file ? file : "パイプから来た表", why); return 1; }
        if (!f) snprintf(say, sizeof say, "%.200s は新しい表です。打ちこんで「保存」を押してください", file);
        if (f && file) fclose(f); }
    if (!values) {
        if (file) strcpy(name, file);
        char t[120]; const char *q = file ? strrchr(file, '/') : 0; snprintf(t, sizeof t, "calc%s%.90s", file ? " - " : "", file ? q ? q + 1 : file : "");
        F_Icpt(onsig); if (gfx_open(t, W, H) < 0) { fputs("calc: 窓を開けませんでした\n", stderr); return 1; } gfx_keepopen(1); recalc(); draw();
        while (!done) { GEvent e; int any = 0;
            while (!done && gfx_event(&e)) {
                if (e.type == EV_KEY && e.a == K_SHIFT) shiftk = 1; else if (e.type == EV_KEY && e.a == K_CTRL) ctrlk = 1; else if (e.type == EV_KEYUP && e.a == K_SHIFT) shiftk = 0; else if (e.type == EV_KEYUP && e.a == K_CTRL) ctrlk = 0;
                else if (e.type == EV_KEY) { any = 1; if (!Q.what && mode != 3) *say = 0; key(e.a, e.b); }
                else if (e.type == EV_CHAR) { any = 1; if (!Q.what) { if (mode != 3) *say = 0; type(e.b); } }
                else if (e.type == EV_DOWN) { if (!gfx_down(K_SHIFT)) shiftk = 0; if (!gfx_down(K_CTRL)) ctrlk = 0; any = 1; if (!Q.what && mode != 3) *say = 0; if (e.c == 1) down(e.a, e.b); if (bar) move(e.a, e.b); }
                else if (e.type == EV_MOVE) { if (drag || bar) any = 1, move(e.a, e.b); }
                else if (e.type == EV_UP) drag = bar = 0;
                else if (e.type == EV_WHEEL) { any = 1; tr = clamp(tr + (e.c > 0 ? 3 : -3), 0, ROWS - LINES); }
                else if (e.type == EV_CLOSE) { any = 1; if (!Q.what) { if (mode == 3) mode = 0, after = 0; leave(); } } }
            if (sig) { int s = sig; sig = 0; if (s != 2) return 1; any = 1; if (!mode && !Q.what) copy(0); }   // 窓の Ctrl+C は、合図 2 で届く
            if (any && !done) draw(); else if (!done) F_Sleep(15); }
        gfx_close(); }
    if (values || pipeout) { int bad_ = 0; for (int r = 0; r < nr; r++) for (int c = 0; c < nc; c++) if (cell(r, c).k == ERR) bad_++;
        if (!write_csv(stdout, 1)) { fputs("calc: 表を渡せませんでした\n", stderr); return 1; }
        if (bad_) fprintf(stderr, "calc: 答えの出ない升目が %d 個あります。calc で開いて、赤い升目を選ぶとわけが出ます\n", bad_); }
    return 0;
}
