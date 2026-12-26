// piano: ピアノの音で MIDI の曲を演奏する。画面の鍵盤はマウスでも弾ける
// ジャズは、メロディーとコードだけの楽譜から、その場でピアノトリオの演奏を作る (jazz.h)
//   cc piano.c -pthread -o piano
#include <gfx.h>
#include <dirent.h>
#include <pthread.h>
#include "engine.h"
#include "jazz.h"
#define HOME "/h0/PKG/piano/"
#define W 1040
#define H 640
#define LX 250              // 曲の一覧の幅
#define KY 500              // 鍵盤の上
#define KH 92               // 鍵盤の高さ
#define RH 34               // 曲の一覧の 1 行の高さと、見える数
#define RN 12
#define LY 80               // 曲の一覧の上
#define CY 606              // 下のボタンの列

typedef struct { char file[300], title[120], by[60]; double speed, db, slow, sway; int pedal, jazz; } Item;
static Item L[200]; static int ln, cur = -1, top_, tab;                                // tab は 0 クラシック、1 ジャズ
static int V[200], vn, seed = 1, was[64], wn;                                          // V は今の一覧に出す曲、was は前の演奏の番号
static Player P; static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static volatile int quit; static int feel = 1, autoped = 1, chain = 1; static double lag;
static struct { int rate, ch, cap; float *buf; int rd, wr; } R;                        // 音の輪 (並びは ring.js と同じ)
SYS("F$Audio") int F_Audio(void *); SYS("F$Midi") int F_Midi(void *); SYS("F$MidiOut") int F_MidiOut(int, double);
static struct { int cap, *buf, rd, wr, st, n; char name[64]; int outs; } M;                      // つないだピアノから届く合図の輪 (並びは machine.js と同じ)
static double hand = .6; static int mbuf[1024], soft, came; static volatile int mon; static double msince; static unsigned char who[128];   // who は、つないだピアノで今押さえている鍵

static void add(const char *f, const char *t, const char *by, double sp, int ped, double db)
{
    if (ln == 200) return; Item *i = &L[ln++]; snprintf(i->file, sizeof i->file, "%s", f); snprintf(i->title, sizeof i->title, "%s", t); snprintf(i->by, sizeof i->by, "%s", by); i->speed = sp > 0 ? sp : 1; i->pedal = ped; i->db = db; i->sway = .5;
}
static int islead(const char *f) { const char *d = strrchr(f, '.'); return d && !strcasecmp(d, ".lead"); }
static void view(int t) { tab = t; vn = 0; for (int i = 0; i < ln; i++) if (L[i].jazz == t) V[vn++] = i; }
static int place(int i) { for (int k = 0; k < vn; k++) if (V[k] == i) return k; return -1; }
static void lead(const char *f, const char *from) { Lead *l = lead_load(f); const char *q = strrchr(f, '/'); add(f, l->title[0] ? l->title : q ? q + 1 : f, from ? from : l->by, 1, 0, 0); L[ln - 1].jazz = 1; free(l); }
static int newseed(void) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); return (t.tv_nsec / 1000 + t.tv_sec * 7919) % 9999 + 1; }
static Song *load(int i) { return L[i].jazz ? jazz_load(L[i].file, seed) : song_load(L[i].file, feel, autoped && L[i].pedal, L[i].speed, L[i].slow, L[i].sway); }
static int ismid(const char *f) { const char *d = strrchr(f, '.'); return d && (!strcasecmp(d, ".mid") || !strcasecmp(d, ".midi")); }
static int mine(void)                                                                  // /h0/USER の曲のうち、まだ一覧にないものを足す。足した最初の番号を返す
{
    int was = ln; DIR *h = opendir("/h0/USER"); struct dirent *e; if (!h) return -1;
    while ((e = readdir(h))) { char q[300]; int i = 0; if (!islead(e->d_name) && !ismid(e->d_name)) continue; snprintf(q, sizeof q, "/h0/USER/%s", e->d_name); while (i < ln && strcmp(L[i].file, q)) i++; if (i < ln || ln == 200) continue; if (islead(q)) lead(q, "USER"); else add(q, e->d_name, "USER", 1, 1, 0); }
    closedir(h); return ln > was ? was : -1;
}
static void find(void)
{
    int n; char *d = (char *)slurp(HOME "songs/songs.txt", &n);
    for (char *l = d ? strtok(d, "\r\n") : 0; l; l = strtok(0, "\r\n")) {
        char f[100], t[120], b[60], q[300]; double s = 1, g = 0, h = 0, y = 0; int p = 1;
        if (*l != '#' && sscanf(l, "%99[^|]|%119[^|]|%59[^|]|%lf|%d|%lf|%lf|%lf", f, t, b, &s, &p, &g, &h, &y) >= 3) { snprintf(q, sizeof q, HOME "songs/%s", f); add(q, t, b, s, p, g); L[ln - 1].slow = h; L[ln - 1].sway = y; }
    }
    free(d); d = (char *)slurp(HOME "jazz/list.txt", &n); for (char *l = d ? strtok(d, "\r\n") : 0; l; l = strtok(0, "\r\n")) V[vn++] = l - d; for (int i = 0; i < vn; i++) { char q[300]; snprintf(q, sizeof q, HOME "jazz/%s", d + V[i]); lead(q, 0); }
    free(d); mine();
}

// つないだピアノ: 届いた合図をすぐ鳴らす。同じ鍵が 2 つのチャンネルで届いたら (音を重ねているとき)、片方だけを使う
static double glow[128]; static int gc[128];
static int plugged(void) { return mon && __atomic_load_n(&M.st, __ATOMIC_SEQ_CST) == 1 && M.n > 0; }
static void letgo(void) { for (int k = 0; k < 128; k++) if (who[k]) { who[k] = 0; pl_off(&P, 15, k); } soft = 0; tsf_channel_midi_control(P.f, 15, 64, 0); }
static void strike(int k, int v)                                                       // hand は「弾く音」のつまみ。初めの 60 で 2.5 倍 (約 8 dB)
{
    unsigned id = P.f->voicePlayIndex; if (hand <= 0) return; pl_on(&P, 15, k, v); for (int i = 0; i < P.f->voiceNum; i++) { struct tsf_voice *q = &P.f->voices[i]; if (q->playingPreset >= 0 && q->playIndex == id) q->noteGainDB += 20 * log10(hand / .6 * 2.5); }
}
static void live(void)
{
    int h = plugged(); if (h != P.hand) { letgo(); P.hand = h; M.rd = __atomic_load_n(&M.wr, __ATOMIC_SEQ_CST); } if (!h) return;
    int w = __atomic_load_n(&M.wr, __ATOMIC_SEQ_CST);
    while (M.rd != w) {
        came = 1; int m = mbuf[M.rd & 1023], t = m & 0xf0, c = (m & 15) + 1, k = m >> 8 & 127, v = m >> 16 & 127; __atomic_store_n(&M.rd, M.rd + 1, __ATOMIC_SEQ_CST);
        if (t == 0x90 && v) { if (!who[k] || who[k] == c) { who[k] = c; strike(k, soft && v > 1 ? v * 3 / 4 : v); glow[k] = 1; gc[k] = 0x7fd4ff; } }
        else if (t == 0x90 || t == 0x80) { if (who[k] == c) { who[k] = 0; pl_off(&P, 15, k); } }
        else if (t == 0xb0 && k == 64) tsf_channel_midi_control(P.f, 15, 64, v); else if (t == 0xb0 && k == 67) soft = v > 63; else if (t == 0xb0 && (k == 120 || k == 123)) letgo();
    }
}
// つないだピアノに弾かせる: 曲のピアノの音を、画面とパソコンの音に合う時刻を付けて送る。曲のどのチャンネルの音も、選んだ番号に直す
// lag (音の遅れ) は、パソコンの音が耳に届くまでの遅れ。Bluetooth のスピーカーでは大きいので、ピアノもそれだけ待たせる
// ピアノのペダルは 1 本なので、曲のペダルがチャンネルごとに分かれていたら、いちばん深く踏んでいるものに合わせる
static int chan; static double zero, sent = -9e9, sure = -9e9;                                    // chan は送る番号 - 1。sure は、つなぎを切るボタンを 1 度押した時刻
static unsigned char own[128], ped[16]; static int down;                              // zero は、音の輪の最初の 1 点が鳴る時刻
static double wall(clockid_t id) { struct timespec t; clock_gettime(id, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int cansend(void) { return mon && M.st == 1 && M.outs > 0; }
static void clockin(void) { double b = wall(CLOCK_REALTIME) - __atomic_load_n(&R.rd, __ATOMIC_SEQ_CST) * 1000. / R.rate; if (fabs(b - zero) > 60) zero = b; else zero += (b - zero) * .01; }
static void hand_over(Player *p, const Ev *e)
{
    double at = zero + (R.wr + p->off) * 1000. / R.rate + 25 + lag; if (!e) { for (int k = 0; k < 128; k++) if (own[k]) { own[k] = 0; F_MidiOut(0x90 | chan | k << 8, at); } memset(ped, 0, sizeof ped); down = 0; F_MidiOut(0xb0 | chan | 64 << 8, at); return; }
    int k = e->a & 127; if (e->type == 0xb0) { if (k != 64) return; ped[e->ch & 15] = e->b; int m = 0; for (int i = 0; i < 16; i++) if (ped[i] > m) m = ped[i]; if (m != down) F_MidiOut(0xb0 | chan | 64 << 8 | (down = m) << 16, at); return; }
    if (e->type == 0x90 && e->b) { if (k < 21 || k > 108) return; if (own[k]) F_MidiOut(0x90 | chan | k << 8, at); own[k] = e->ch + 1; F_MidiOut(0x90 | chan | k << 8 | e->b << 16, at); }
    else if ((e->type == 0x80 || e->type == 0x90) && own[k] == e->ch + 1) { own[k] = 0; F_MidiOut(0x90 | chan | k << 8, at); }
}
static void play_on(int on) { if (on && !cansend()) return; pthread_mutex_lock(&lock); pl_quiet(&P); P.out = on ? hand_over : 0; if (on) pl_quiet(&P); pthread_mutex_unlock(&lock); sent = wall(CLOCK_MONOTONIC); }
static void chan_to(int c) { pthread_mutex_lock(&lock); if (P.out) pl_quiet(&P); chan = c & 15; if (P.out) pl_quiet(&P); pthread_mutex_unlock(&lock); sent = wall(CLOCK_MONOTONIC); }
static void midi(int on)
{
    if (P.out) play_on(0);
    pthread_mutex_lock(&lock); mon = 0; came = 0; letgo(); pthread_mutex_unlock(&lock); M.cap = on ? 1024 : -1; M.buf = mbuf; M.rd = M.wr = M.st = M.n = M.outs = 0; if (F_Midi(&M) < 0) M.st = 3; mon = on; struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); msince = t.tv_sec + t.tv_nsec / 1e9;
}

// 音のスレッド: 輪に、少し先まで音を入れておく。ピアノをつないでいる間は、遅れないように先を短くし、足りなくなったら少しずつ伸ばす
static void *audio(void *u)
{
    static float b[512]; int near_ = R.rate / 62;
    while (!quit) {
        clockin();
        int q = R.wr - __atomic_load_n(&R.rd, __ATOMIC_SEQ_CST);
        int lo = plugged(), n = lo ? 128 : 256; if (lo && q < 128 && R.rd && near_ < R.rate / 16) near_ += 64;
        if (q >= (lo ? near_ : R.rate / 16)) { F_Sleep(lo ? 2 : 4); continue; }
        pthread_mutex_lock(&lock); live(); pl_render(&P, b, n); pthread_mutex_unlock(&lock);
        for (int i = 0; i < n; i++) { int o = (R.wr + i) & (R.cap - 1); R.buf[o * 2] = b[i * 2]; R.buf[o * 2 + 1] = b[i * 2 + 1]; }
        __atomic_store_n(&R.wr, R.wr + n, __ATOMIC_SEQ_CST);
    }
    return 0;
}
static double heard(void)                                                              // 今、耳に届いている所
{
    if (!P.play) return P.pos; int q = R.wr - __atomic_load_n(&R.rd, __ATOMIC_SEQ_CST);
    double t = P.pos - (q * 1000. / R.rate + lag) * P.speed; return t < 0 ? 0 : t;
}
static char msg[200];
static double rest = 2;                                                                // 曲の前に置く間 (秒)。自分で選んだときは、前の曲が耳に残っているので長め
static void pick(int i, int play)
{
    if (i < 0 || i >= ln) return; Song *s = load(i), *old;
    cur = i; msg[0] = 0; if (tab != L[i].jazz) view(L[i].jazz); int at = place(i); if (at < top_) top_ = at; if (at >= top_ + RN) top_ = at - RN + 1; if (s->err[0]) { snprintf(msg, sizeof msg, "%s", s->err); song_free(s); return; }
    if (!L[i].jazz) s->gain = pow(10, L[i].db / 20);
    pthread_mutex_lock(&lock); old = P.s; P.s = s; for (int c = 0; c < 16; c++) if (c != 9) tsf_channel_set_presetindex(P.f, c, 0); pl_seek(&P, 0); if (old && play) P.pos = -1000 * rest * P.speed; P.play = play; pthread_mutex_unlock(&lock); song_free(old);
}
static void next(int d) { int k = place(cur) + d; if (k >= 0 && k < vn) { if (tab) seed = newseed(); pick(V[k], 1); } }
static void other(int back) { if (cur < 0 || !L[cur].jazz || (back && !wn)) return; if (back) seed = was[--wn]; else { if (wn == 64) memmove(was, was + 1, sizeof *was * --wn); was[wn++] = seed; seed = newseed(); } pick(cur, 1); }
static void turn(int t) { if (t == tab) return; view(t); top_ = 0; if (t) seed = newseed(); if (vn) pick(V[0], 1); }   // 一覧を替えたら、その 1 番の曲を始める
static void seek(double t) { pthread_mutex_lock(&lock); if (P.s) pl_seek(&P, t > P.s->len ? P.s->len : t); pthread_mutex_unlock(&lock); }
static void playpause(void) { if (!P.s) { if (vn) pick(cur < 0 ? V[0] : cur, 1); return; } pthread_mutex_lock(&lock); if (!P.play && P.pos >= P.s->len) pl_seek(&P, 0); P.play = !P.play; if (!P.play) pl_quiet(&P); pthread_mutex_unlock(&lock); }
static void tune(const char *sf) { P.tune = strstr(sf, HOME "ydp") ? -.14f : 0; }                 // 付属の音源の録音は、A=440 より 14 セント高い
static void again(void) { if (!P.s || cur < 0) return; double r = P.pos / P.s->len; int pl = P.play; pick(cur, pl); if (P.s) seek(r * P.s->len); }

// ---- 画面 ----
static int black(int k) { return 0x54a >> k % 12 & 1; }
static double kx[129]; static const double KW = W / 52.0;
static void layout(void) { double x = 0; for (int k = 21; k <= 108; k++) if (black(k)) kx[k] = x - KW * .3; else kx[k] = x, x += KW; }
static double kw(int k) { return black(k) ? KW * .6 : KW; }
static int hue(const Note *n) { return P.s && P.s->trio ? (n->ch == 1 ? 275 : n->mel ? 24 : 205) : P.s && P.s->chans > 1 ? n->ch * 67 + 24 : n->mel ? 24 : 205; }
static int keyat(int x, int y) { if (y < KY || y >= KY + KH) return -1; if (y < KY + KH * .62) for (int k = 21; k <= 108; k++) if (black(k) && x >= kx[k] && x < kx[k] + kw(k)) return k; for (int k = 21; k <= 108; k++) if (!black(k) && x >= kx[k] && x < kx[k] + KW) return k; return -1; }
static struct { double x, y, vx, vy, life; int c; } S[400]; static int si;             // 光の粒
static void notice(void)                                                               // ピアノをつなぐときの知らせ
{
    static int last = -1; static double at; struct timespec c; clock_gettime(CLOCK_MONOTONIC, &c); double t = c.tv_sec + c.tv_nsec / 1e9; int st = M.st * 100 + M.n + came * 10000; if (!mon) { last = -1; return; } if (st != last) { last = st; at = t; } char a[200]; if (plugged() && t - sure / 1000 < 3) snprintf(a, sizeof a, "もう一度押すと、ピアノとのつなぎを切ります"); else if (plugged() && !P.out && t - sent / 1000 < 4) snprintf(a, sizeof a, "パソコンの音に戻しました。もう一度押すと、つないだピアノが弾きます"); else if (P.out && t - sent / 1000 < 8) snprintf(a, sizeof a, "%d 番でピアノへ送っています。鳴らないときは、番号を変えるか、MIDI IN の差し込みを確かめてください", chan + 1); else { if (M.st == 0 && t - msince < .4) return;
    if (plugged()) { if (came && t - at > 4) return; snprintf(a, sizeof a, came ? "%.40s から音が届きました" : "%.40s が見つかりました。弾いてみてください。鳴らないときは、IN と OUT を差し替えてください", M.name); }
    else snprintf(a, sizeof a, "%s", M.st == 0 ? "ブラウザーが MIDI を使ってよいか聞いています。「許可」を押してください" : M.st == 2 ? "MIDI が許可されていません。アドレスの左の印を押し、MIDI を許可してから、つなぎ直してください" : M.st == 3 ? "このブラウザーでは MIDI を使えません。Chrome か Edge で開いてください" : M.st == 4 ? "ピアノを、ほかのソフトが使っています。そのソフトを終えてから、つなぎ直してください" : "ピアノが見つかりません。電源とケーブルを確かめてください。つながると、自動で始まります"); }
    gfx_font(14, F_NORMAL); double w = gfx_textw(a) + 32, x = LX + (W - LX - w) / 2; gfx_color(plugged() ? 0x1e6b45 : 0x7a3a1c); gfx_round(x, KY - 46, w, 32, 8); gfx_color(0xffffff); gfx_text(x + 16, KY - 39, a);
}
static void clock_(char *s, double ms) { int t = ms / 1000; sprintf(s, "%d:%02d", t / 60, t % 60); }
static void button(double x, double w, const char *t, int on) { gfx_color(on ? 0xc8421a : 0x263252); gfx_round(x, CY, w, 26, 6); gfx_color(0xffffff); gfx_font(13, F_NORMAL); gfx_text(x + (w - gfx_textw(t)) / 2, CY + 5, t); }
#define HX (W - 128)                                                                    // 「弾く音」のつまみ。ピアノをつないでいる間だけ出す
#define HY (KY - 90)
static void sliderat(double x, double y, const char *t, double v, const char *val) { gfx_font(12, F_NORMAL); gfx_color(0x9fb0d4); gfx_text(x, y - 1, t); gfx_text(x + 104 - gfx_textw(val), y - 1, val); gfx_color(0x33406a); gfx_round(x, y + 18, 104, 5, 2.5); gfx_color(0xff7a45); gfx_round(x, y + 18, 104 * v + 1, 5, 2.5); gfx_disc(x + 104 * v, y + 20.5, 6.5); }
static void slider(double x, const char *t, double v, const char *val) { sliderat(x, CY, t, v, val); }
static void score(double t)                                                            // ジャズ: 今どこかと、コードの名前
{
    const char *sec = "", *now = "", *nx = ""; double tn = 0; for (int i = 0; i < P.s->nmk; i++) { Mark *m = &P.s->mk[i]; if (m->t <= t + 30) { if (m->sec) sec = m->s; else now = m->s; } else if (!m->sec) { nx = m->s; tn = m->t; break; } }
    char a[120]; snprintf(a, sizeof a, "演奏 %d 番   %s", seed, sec); gfx_font(14, F_NORMAL); gfx_color(0xffb36b); gfx_text(LX + 16, 36, a);
    gfx_font(30, F_BOLD); gfx_color(0xffffff); double w = gfx_textw(now); gfx_text(W - 130 - w, 12, now); if (*nx && tn - t < 4000) { gfx_font(17, F_NORMAL); gfx_color(0x9fb0d4); gfx_text(W - 112, 24, nx); }
}
static void draw(double t)
{
    gfx_clear(0x0d1326); gfx_grad(LX, 0, W - LX, KY, 0x0d1326, 0x1b2648);
    double span = 2600, px = KY / span; char a[200], b[200];
    for (int k = 24; k <= 108; k += 12) { gfx_color(0x24305a); gfx_line(kx[k], 0, kx[k], KY); }
    if (P.s) {                                                                          // 降りてくる音
        Note *n = P.s->n; int i = 0, hi = P.s->nn; while (i < hi) { int m = (i + hi) / 2; if (n[m].t < t - 12000) i = m + 1; else hi = m; }
        for (; i < P.s->nn && n[i].t < t + span; i++) {
            double y1 = KY - (n[i].t - t) * px, y0 = y1 - n[i].d * px; int k = n[i].key; if (P.s->trio && (n[i].ch == 9 || (n[i].ch == 1 && P.nobass))) continue; if (y0 > KY || k < 21 || k > 108) continue;
            int on = n[i].t <= t && n[i].t + n[i].d > t, c = gfx_hsv(hue(&n[i]) % 360, on ? .45 : .7, .55 + n[i].vel / 127. * .45);
            if (y1 > KY) y1 = KY; if (y0 < 0) y0 = 0; if (y1 - y0 < 4) y0 = y1 - 4;
            gfx_color(c); gfx_round(kx[k] + 1, y0, kw(k) - 2, y1 - y0, 3);
            if (on) { if (glow[k] < .55) for (int q = 0; q < 5; q++) { int z = si++ % 400; S[z].x = kx[k] + kw(k) / 2; S[z].y = KY - 2; S[z].vx = (rand() % 200 - 100) / 60.; S[z].vy = -(rand() % 100) / 25. - .6; S[z].life = 1; S[z].c = c; } glow[k] = 1; gc[k] = c; }
        }
    }
    for (int i = 0; i < 400; i++) if (S[i].life > 0) { gfx_alpha(S[i].life * 230); gfx_color(S[i].c); gfx_disc(S[i].x, S[i].y, 1.2 + S[i].life * 1.8); S[i].x += S[i].vx; S[i].y += S[i].vy; S[i].vy += .06; S[i].life -= .025; }
    gfx_alpha(255);
    gfx_color(0x101830); gfx_bar(0, 0, LX, KY);                                         // 曲の一覧
    gfx_color(0xffffff); gfx_font(19, F_BOLD); gfx_text(16, 12, "neo9 piano");
    { int ok = plugged(); const char *q = ok ? M.name : mon ? "待っています" : "ピアノをつなぐ"; gfx_color(ok ? 0x1e6b45 : mon ? 0x7a3a1c : 0x263252); gfx_round(130, 10, 106, 24, 6); gfx_clip(134, 10, 98, 24); gfx_color(0xffffff); gfx_font(12, F_NORMAL); double z = gfx_textw(q); gfx_text(z > 98 ? 134 : 130 + (106 - z) / 2, 15, q); gfx_clip(0, 0, 0, 0); }
    for (int i = 0; i < 2; i++) { gfx_color(tab == i ? 0xc8421a : 0x263252); gfx_round(12 + i * 114, 42, 110, 26, 6); gfx_color(0xffffff); gfx_font(13, tab == i ? F_BOLD : F_NORMAL); const char *q = i ? "ジャズ" : "クラシック"; gfx_text(12 + i * 114 + (110 - gfx_textw(q)) / 2, 47, q); }
    for (int z = top_; z < vn && z < top_ + RN; z++) { int i = V[z], y = LY + (z - top_) * RH; if (i == cur) { gfx_color(0x2b3a68); gfx_round(8, y, LX - 16, RH - 2, 6); }
        gfx_clip(8, y, LX - 18, RH - 2); gfx_color(i == cur ? 0xffffff : 0xd4ddf2); gfx_font(13, i == cur ? F_BOLD : F_NORMAL); gfx_text(18, y + 1, L[i].title); gfx_color(0x8fa0c8); gfx_font(10, F_NORMAL); gfx_text(18, y + 18, L[i].by); gfx_clip(0, 0, 0, 0); }
    if (vn > RN) { gfx_color(0x59699c); gfx_round(LX - 7, LY + (double)RH * RN * top_ / vn, 5, (double)RH * RN * RN / vn, 2.5); }
    if (msg[0]) { gfx_color(0xffb36b); gfx_font(14, F_NORMAL); gfx_text(LX + 16, 14, msg); }
    else if (P.s && cur >= 0) { if (P.s->trio) { gfx_color(0x0f1730); gfx_bar(LX, 0, W - LX, 58); } gfx_font(15, F_BOLD); gfx_color(0xffffff); snprintf(a, sizeof a, "%s  %s", L[cur].title, L[cur].by); gfx_text(LX + 16, 12, a); if (P.s->trio) score(t); }
    if (plugged()) { gfx_color(0x101830); gfx_round(HX - 12, HY - 8, 128, 42, 8); snprintf(a, sizeof a, "%.0f", hand * 100); sliderat(HX, HY, "弾く音", hand, a); }
    if (P.out && !cansend()) play_on(0); if (cansend()) { gfx_color(P.out ? 0xc8421a : 0x263252); gfx_round(HX - 12, HY - 46, 128, 30, 8); gfx_color(0xffffff); gfx_font(13, F_NORMAL); const char *q = P.out ? "ピアノが演奏中" : "ピアノに弾かせる"; gfx_text(HX - 12 + (128 - gfx_textw(q)) / 2, HY - 39, q);
        gfx_color(0x101830); gfx_round(HX - 12, HY - 82, 128, 30, 8); gfx_color(0x263252); gfx_round(HX - 8, HY - 78, 26, 22, 6); gfx_round(HX + 86, HY - 78, 26, 22, 6); gfx_color(0xffffff); snprintf(a, sizeof a, "番号 %d", chan + 1); gfx_text(HX - 12 + (128 - gfx_textw(a)) / 2, HY - 75, a); gfx_text(HX + 5 - gfx_textw("-") / 2, HY - 75, "-"); gfx_text(HX + 99 - gfx_textw("+") / 2, HY - 75, "+"); }
    notice(); for (int k = 0; k < 128; k++) if (who[k]) glow[k] = 1, gc[k] = 0x7fd4ff;
    gfx_color(0xc8421a); gfx_bar(0, KY - 3, W, 3);                                      // 鍵盤
    for (int p = 0; p < 2; p++) for (int k = 21; k <= 108; k++) if (black(k) == p) {
        double g = glow[k], h = p ? KH * .62 : KH, x = kx[k], w = kw(k); gfx_color(p ? 0x15151c : 0xf6f3ec); gfx_round(x + .5, KY, w - 1, h - 1, 2);
        if (g > .02) { gfx_alpha(g * 235); gfx_color(gc[k]); gfx_round(x + .5, KY, w - 1, h - 1, 2); gfx_alpha(255); } glow[k] *= .86; }
    gfx_color(0x101830); gfx_bar(0, KY + KH, W, H - KY - KH);
    double len = P.s ? P.s->len : 1, f = lim(t / len, 0, 1); gfx_color(0x33406a); gfx_bar(0, KY + KH, W, 5); gfx_color(0xff7a45); gfx_bar(0, KY + KH, W * f, 5);
    button(12, 60, P.play ? "停止" : "再生", P.play); button(78, 34, "<<", 0); button(116, 34, ">>", 0);
    clock_(a, t); clock_(b, P.s ? len : 0); strcat(a, " / "); strcat(a, b); gfx_font(13, F_MONO); gfx_color(0xd4ddf2); gfx_text(160, CY + 5, a);
    snprintf(a, sizeof a, "%.0f%%", P.speed * 100); slider(272, "速さ", (P.speed - .5) / 1, a); snprintf(a, sizeof a, "%.0f", P.vol * 100); slider(392, "音量", P.vol, a);
    snprintf(a, sizeof a, "%.0f", P.wet * 100); slider(512, "響き", P.wet, a); snprintf(a, sizeof a, "%.0f ms", lag); slider(632, "音の遅れ", lag / 800, a);
    if (tab) { button(756, 52, "ベース", !P.nobass); button(812, 52, "ドラム", !P.nodrum); button(868, 74, "別の演奏", 0); button(946, 44, "戻す", 0); }
    else { button(756, 60, "表情", feel); button(822, 90, "自動ペダル", autoped); button(918, 72, "続けて", chain); }
    gfx_color(P.lg < .7 ? 0xff5040 : 0x59c36a); gfx_round(1000, CY + 24 - 22 * lim(P.peak, 0, 1), 8, 22 * lim(P.peak, 0, 1) + 1, 2);
}
static int held = -1, drag = -1;
static void hold(int k, int y) { if (k == held) return; pthread_mutex_lock(&lock); if (held >= 0) pl_off(&P, 15, held); if (k >= 0) { pl_on(&P, 15, k, 45 + lim((y - KY) * 65. / KH, 0, 65)); glow[k] = 1; gc[k] = 0x7fd4ff; } pthread_mutex_unlock(&lock); held = k; }
static void slide(int x) { static const int X[] = {272, 392, 512, 632, HX}; double v = lim((x - X[drag]) / 104., 0, 1); if (drag == 0) P.speed = .5 + round(v * 100) / 100; else if (drag == 1) P.vol = v; else if (drag == 2) P.wet = v; else if (drag == 4) hand = round(v * 100) / 100; else lag = round(v * 80) * 10; }
// 音量、響き、画面の遅れは、次に開いたときのために覚えておく
#define CONF "/h0/SYS/piano"
static void conf_save(void) { FILE *f = fopen(CONF, "w"); if (!f) { snprintf(msg, sizeof msg, "音量などを覚えられません。ディスクの空きを確かめてください"); return; } fprintf(f, "lag %.0f\nvol %.0f\nwet %.0f\nmidi %d\nhand %.0f\nsend %d\n", lag, P.vol * 100, P.wet * 100, mon, hand * 100, chan + 1); fclose(f); }
static void conf_load(void) { FILE *f = fopen(CONF, "r"); if (!f) return; char k[20]; double v; while (fscanf(f, "%19s %lf", k, &v) == 2) { if (!strcmp(k, "lag")) lag = lim(v, 0, 800); if (!strcmp(k, "midi") && v) midi(1); if (!strcmp(k, "send")) chan = lim(v, 1, 16) - 1; if (!strcmp(k, "hand")) hand = lim(v / 100, 0, 1); if (!strcmp(k, "vol")) P.vol = lim(v / 100, 0, 1); if (!strcmp(k, "wet")) P.wet = lim(v / 100, 0, 1); } fclose(f); }
static void click(int x, int y)
{
    int k = keyat(x, y); if (k >= 0) { hold(k, y); return; }
    if (y >= KY + KH && y < KY + KH + 12) { if (P.s) { drag = 9; seek(P.s->len * x / W); } return; }
    if (y >= CY - 4) { static const int X[] = {272, 392, 512, 632}; for (int i = 0; i < 4; i++) if (x >= X[i] - 6 && x < X[i] + 112) { drag = i; slide(x); return; }
        if (x < 74) playpause(); else if (x < 114) seek(heard() - 5000); else if (x < 152) seek(heard() + 5000); else if (tab && x >= 756) { if (x < 810) P.nobass = !P.nobass; else if (x < 866) P.nodrum = !P.nodrum; else if (x < 944) other(0); else if (x < 992) other(1); } else if (x >= 756 && x < 818) { feel = !feel; again(); } else if (x >= 822 && x < 914) { autoped = !autoped; again(); } else if (x >= 918 && x < 992) chain = !chain; return; }
    if (cansend() && x >= HX - 12 && y >= HY - 82 && y < HY - 52) { chan_to(chan + (x < HX + 52 ? 15 : 1)); conf_save(); return; }
    if (cansend() && x >= HX - 12 && y >= HY - 46 && y < HY - 16) { play_on(!P.out); return; }
    if (plugged() && x >= HX - 12 && y >= HY - 8 && y < HY + 34) { drag = 4; slide(x); return; }
    if (x >= 126 && x < 240 && y < 38) { double t = wall(CLOCK_MONOTONIC); if (plugged() && t - sure > 3000) { sure = t; return; } sure = -9e9; midi(!mon); conf_save(); return; }
    if (x < LX && y >= 40 && y < 72) turn(x >= 124);
    if (x < LX && y >= LY && y < KY) { int i = top_ + (y - LY) / RH; if (i < vn && i < top_ + RN) { if (tab) seed = newseed(); pick(V[i], 1); } }
}
static void loading(double f) { gfx_clear(0x0d1326); gfx_color(0xffffff); gfx_font(22, F_BOLD); gfx_text(W / 2 - 150, H / 2 - 50, "ピアノの調律をしています…"); gfx_color(0x33406a); gfx_round(W / 2 - 150, H / 2, 300, 8, 4); gfx_color(0xff7a45); gfx_round(W / 2 - 150, H / 2, 300 * f + 1, 8, 4); gfx_flip(); }
static int wav(const char *out, const char *song, double sec)                          // 窓を開かずに、音のファイルを作る
{
    int c = -1; for (int i = 0; i < ln; i++) if (!strcmp(L[i].file, song)) c = i;
    Song *s = islead(song) ? jazz_load(song, seed) : song_load(song, feel, autoped && (c < 0 || L[c].pedal), c < 0 ? 1 : L[c].speed, c < 0 ? 0 : L[c].slow, c < 0 ? .5 : L[c].sway); if (s->err[0]) { fprintf(stderr, "piano: %s\n", s->err); return 1; }
    if (c >= 0 && !s->trio) s->gain = pow(10, L[c].db / 20);
    P.s = s; pl_seek(&P, 0); P.play = 1; double all = s->len / 1000 + 4; if (sec > 0 && sec < all) all = sec; int n = all * 44100, h[11] = {0x46464952, 36 + n * 4, 0x45564157, 0x20746d66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, n * 4};
    FILE *f = fopen(out, "wb"); if (!f) { fprintf(stderr, "piano: %s が作れません。ディスクの空きと名前を確かめてください\n", out); return 1; } fwrite(h, 1, 44, f);
    static float b[2048]; static short o[2048]; for (int i = 0; i < n; i += 1024) { int k = n - i < 1024 ? n - i : 1024; pl_render(&P, b, k); for (int j = 0; j < k * 2; j++) o[j] = lrintf(b[j] * 32767); fwrite(o, 4, k, f); } fclose(f); printf("%s  %.1f 秒\n", out, all); return 0;
}
static int trio(void) { tsf *g = sound_load(HOME "trio", 0); if (g) band_init(&P, g); else fputs("piano: ベースとドラムの音源が読めません。pkg piano で入れ直してください\n", stderr); return g != 0; }
int main(int c, char **v)
{
    const char *sf = HOME "ydp", *song = 0, *out = 0; double sec = 0; int jz = 0; seed = newseed(); find();
    for (int i = 1; i < c; i++) {
        if (!strcmp(v[i], "-l")) { for (int k = 0; k < ln; k++) printf("%-40s %s  %s\n", strrchr(L[k].file, '/') + 1, L[k].title, L[k].by); return 0; }
        else if (!strcmp(v[i], "-s") && i + 1 < c) sf = v[++i]; else if (!strcmp(v[i], "-w") && i + 1 < c) out = v[++i]; else if (!strcmp(v[i], "-t") && i + 1 < c) sec = atof(v[++i]); else if (!strcmp(v[i], "-f")) feel = 0; else if (!strcmp(v[i], "-j")) jz = 1; else if (!strcmp(v[i], "-n") && i + 1 < c) { seed = atoi(v[++i]); if (seed < 1) { fputs("piano: -n の後ろには、1 からの番号を書いてください。例: piano -n 1234 ladybegood\n", stderr); return 1; } }
        else if (v[i][0] == '-') { puts("piano [曲.mid]            演奏する (名前がなければ、一覧から選ぶ)\npiano -l                  付いている曲の一覧\npiano -w 音.wav 曲.mid    音のファイルにする (-t 秒 で長さ)\n  -s 音源.sf2             ほかの SoundFont で鳴らす\n  -f                      表情を付けない (書いてあるとおり)\npiano -j                  ジャズの一覧から始める。演奏は、弾くたびに変わる\npiano -n 番号 曲.lead     その番号の演奏を、もう一度弾く"); return v[i][1] == '?' || v[i][1] == 'h' ? 0 : 1; }
        else song = v[i];
    }
    char full[300]; if (song) { snprintf(full, sizeof full, "%s", song); FILE *f = fopen(full, "rb"); if (!f) { snprintf(full, sizeof full, HOME "songs/%s%s", song, ismid(song) ? "" : ".mid"); f = fopen(full, "rb"); } if (!f) { snprintf(full, sizeof full, HOME "jazz/%s%s", song, islead(song) ? "" : ".lead"); f = fopen(full, "rb"); } if (!f) { fprintf(stderr, "piano: 曲 %s がありません。付いている曲は piano -l で見られます\n", song); return 1; } fclose(f); song = full; }
    if (out && !song) { fputs("piano: -w には、曲の名前も要ります。例: piano -w a.wav clair.mid\n", stderr); return 1; }
    if (!out) { gfx_open("piano", W, H); loading(0); }
    tsf *f = sound_load(sf, out ? 0 : loading); if (!f) { if (!out) gfx_close(); fprintf(stderr, "piano: 音源 %s が読めません。pkg piano で入れ直すか、-s で .sf2 のファイルを指定してください\n", sf); return 1; }
    tune(sf); if (out) { pl_init(&P, f, 44100); if (song && islead(song) && !trio()) return 1; return wav(out, song, sec); }
    R.ch = 2; R.cap = 16384; R.buf = calloc(R.cap * 2, 4); R.rate = 48000; int r = F_Audio(&R); if (r > 0) R.rate = r; pl_init(&P, f, R.rate); conf_load(); layout(); view(jz); if (!trio()) { gfx_close(); return 1; }
    pthread_t th; if (pthread_create(&th, 0, audio, 0)) { gfx_close(); fputs("piano: 音のスレッドが作れません。ほかのプログラムを終えてから、もう一度動かしてください\n", stderr); return 1; }
    int first = vn ? V[0] : -1; if (song) { first = -1; for (int i = 0; i < ln; i++) if (!strcmp(L[i].file, song)) first = i; if (first < 0) { const char *q = strrchr(song, '/'); if (islead(song)) lead(song, 0); else add(song, q ? q + 1 : song, "", 1, 1, 0); first = ln - 1; view(L[first].jazz); } }
    pick(first, 1); GEvent e;
    for (;;) {
        while (gfx_event(&e)) {
            if (e.type == EV_DOWN && e.c == 1) click(e.a, e.b); else if (e.type == EV_UP) { hold(-1, 0); if (drag > 0 && drag < 5) conf_save(); drag = -1; }
            else if (e.type == EV_MOVE) { if (held >= 0) hold(keyat(e.a, e.b), e.b); else if (drag == 9 && P.s) seek(P.s->len * lim((double)e.a / W, 0, 1)); else if (drag >= 0) slide(e.a); }
            else if (e.type == EV_WHEEL) top_ = lim(top_ + (e.c > 0 ? 1 : -1), 0, vn > RN ? vn - RN : 0);
            else if (e.type == EV_KEY) { if (e.a == K_ESC) { quit = 1; pthread_join(th, 0); gfx_close(); return 0; } if (e.a == K_SPACE) playpause(); if (e.a == K_LEFT) seek(heard() - 5000); if (e.a == K_RIGHT) seek(heard() + 5000); if (e.a == K_UP) next(-1); if (e.a == K_DOWN) next(1); if (e.a == 'n') other(0); if (e.a == 'b') other(1); }
        }
        if (P.play && P.s && P.pos > P.s->len + 3500) { int k = cur >= 0 && L[cur].jazz == tab ? place(cur) : -1; if (chain && k >= 0 && k + 1 < vn) { rest = 1; next(1); rest = 2; } else { pthread_mutex_lock(&lock); P.play = 0; pl_seek(&P, 0); pthread_mutex_unlock(&lock); } }
        static int tick; if (++tick % 90 == 0) { int k = mine(); if (k >= 0) { view(L[k].jazz); pick(k, 1); } }                // 弾いている間に入れた曲は、すぐ始める
        draw(heard()); gfx_show();
    }
}
