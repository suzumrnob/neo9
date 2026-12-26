// ピアノの音源と、曲 (標準の MIDI ファイル) の演奏
//   音の元は SoundFont (SF2)。鳴らすのは TinySoundFont、曲を読むのは TinyMidiLoader (どちらも MIT)
//   付属の音源は、録音を FLAC にして小さくしてある (.sfh = 録音を除いた SF2、.flac = 録音)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define TSF_IMPLEMENTATION
#include "tsf.h"
#define TML_IMPLEMENTATION
#include "tml.h"

// ---- FLAC (1 チャンネル、16 ビット) を読む ----
typedef struct { const unsigned char *p, *e; unsigned long long a; int n; } Bits;
static inline void need(Bits *b, int n) { while (b->n < n) { b->a = b->a << 8 | (b->p < b->e ? *b->p++ : 0); b->n += 8; } }
static inline unsigned get(Bits *b, int n) { if (!n) return 0; need(b, n); b->n -= n; return (unsigned)(b->a >> b->n) & (n == 32 ? ~0u : (1u << n) - 1); }
static inline int gets_(Bits *b, int n) { int v = get(b, n); return n < 32 ? v << (32 - n) >> (32 - n) : v; }
static inline int unary(Bits *b) { int q = 0; while (!get(b, 1)) if (++q > 1 << 20) break; return q; }
// 戻り値は読めた点の数。壊れていたら、そこまで
static int flac(const unsigned char *d, int size, short *out, int max, void (*step)(double))
{
    if (size < 42 || memcmp(d, "fLaC", 4)) return 0;
    Bits b = {d + 4, d + size, 0, 0};
    for (int last = 0; !last;) { last = get(&b, 1); get(&b, 7); int n = get(&b, 24); b.p += n - b.n / 8; b.n = 0; }
    int at = 0; static int x[65536];
    while (at < max && b.p + 8 < b.e) {
        if (get(&b, 14) != 0x3ffe) break;
        get(&b, 2); int bc = get(&b, 4); get(&b, 4); int ch = get(&b, 4), ss = get(&b, 3); get(&b, 1);
        if (ch || (ss != 4 && ss)) break;
        for (int c = get(&b, 8); c & 0x40 && c & 0x80; c <<= 1) get(&b, 8);
        int n = bc == 6 ? get(&b, 8) + 1 : bc == 7 ? get(&b, 16) + 1 : bc >= 8 ? 256 << (bc - 8) : bc == 1 ? 192 : 576 << (bc - 2);
        get(&b, 8); get(&b, 1); int t = get(&b, 6), w = get(&b, 1); if (w) w += unary(&b);
        int bps = 16 - w, o = 0, c[32], sh = 0;
        if (t == 0) { int v = gets_(&b, bps); for (int i = 0; i < n; i++) x[i] = v; }
        else if (t == 1) for (int i = 0; i < n; i++) x[i] = gets_(&b, bps);
        else {
            int fix = t < 32; o = fix ? t - 8 : t - 31;
            for (int i = 0; i < o; i++) x[i] = gets_(&b, bps);
            if (fix) { static const int F[5][4] = {{0}, {1}, {2, -1}, {3, -3, 1}, {4, -6, 4, -1}}; if (o > 4) break; memcpy(c, F[o], sizeof F[o]); }
            else { int P = get(&b, 4) + 1; sh = get(&b, 5); for (int i = 0; i < o; i++) c[i] = gets_(&b, P); }
            int m = get(&b, 2) ? 5 : 4, po = get(&b, 4), i = o;
            for (int p = 0; p < 1 << po; p++) {
                int k = get(&b, m), end = (p + 1) * (n >> po);
                if (k == (1 << m) - 1) { int raw = get(&b, 5); for (; i < end; i++) x[i] = raw ? gets_(&b, raw) : 0; }
                else for (; i < end; i++) { unsigned u = unary(&b); u = u << k | get(&b, k); x[i] = u >> 1 ^ -(u & 1); }
            }
            for (int i = o; i < n; i++) { long long s = 0; for (int j = 0; j < o; j++) s += (long long)c[j] * x[i - 1 - j]; x[i] += (int)(s >> sh); }
        }
        b.n -= b.n % 8; get(&b, 16);
        for (int i = 0; i < n && at < max; i++) out[at++] = (short)(x[i] * (1 << w));
        if (step && !(at & 0xfffff)) step((double)at / max);
    }
    return at;
}
static unsigned char *slurp(const char *f, int *n)
{
    FILE *h = fopen(f, "rb"); if (!h) return 0;
    fseek(h, 0, SEEK_END); *n = (int)ftell(h); fseek(h, 0, SEEK_SET);
    unsigned char *d = malloc(*n + 1); if (d && fread(d, 1, *n, h) != (size_t)*n) { free(d); d = 0; }
    fclose(h); if (d) d[*n] = 0; return d;
}
// .sfh と .flac を、もとの SF2 の順に並べて TinySoundFont に渡す
typedef struct { unsigned char *h, *f; int hn, fn, head, smp, at; void (*step)(double); } Sfh;
static int sfhread(void *v, void *p, unsigned n)
{
    Sfh *s = v; if (s->at == s->head && n == (unsigned)s->smp) { s->at += n; return flac(s->f, s->fn, p, n / 2, s->step) == (int)n / 2 ? n : 0; }
    int o = s->at < s->head ? s->at : s->at - s->smp; if (o + (int)n > s->hn) n = s->hn - o;
    memcpy(p, s->h + 4 + o, n); s->at += n; return n;
}
static int sfhskip(void *v, unsigned n) { ((Sfh *)v)->at += n; return 1; }
static tsf *sound_load(const char *name, void (*step)(double))
{
    char q[400]; snprintf(q, sizeof q, "%s.sfh", name); Sfh s = {0};
    if (!(s.h = slurp(q, &s.hn))) return tsf_load_filename(name);
    snprintf(q, sizeof q, "%s.flac", name); s.f = slurp(q, &s.fn);
    memcpy(&s.head, s.h, 4); s.hn -= 4; memcpy(&s.smp, s.h + s.head, 4); s.step = step;
    struct tsf_stream st = {&s, sfhread, sfhskip}; tsf *t = s.f ? tsf_load(&st) : 0;
    free(s.h); free(s.f); return t;
}

// ---- 響き (ホール): 8 本の遅れを混ぜて返す ----
typedef struct { float *b[8], *d[4], lp[8], hp[2], cut; int n[8], i[8], dn[4], di[4]; float g[8]; } Hall;
static void hall_init(Hall *h, int rate)
{
    h->cut = 1 - expf(-6.2832f * 180 / rate); static const int L[8] = {1423, 1637, 1871, 2053, 2309, 2539, 2803, 3109}, D[4] = {151, 211, 337, 443};
    for (int k = 0; k < 8; k++) { h->n[k] = L[k] * (rate / 44100.0); h->b[k] = calloc(h->n[k], 4); h->g[k] = powf(10, -3.f * h->n[k] / (rate * 2.1f)); }
    for (int k = 0; k < 4; k++) { h->dn[k] = D[k] * (rate / 44100.0); h->d[k] = calloc(h->dn[k], 4); }
}
static void hall_run(Hall *h, float *s, int n, float wet)
{
    for (int i = 0; i < n; i++) {
        float x[2] = {s[i * 2], s[i * 2 + 1]}, v[8], sum = 0;
        for (int c = 0; c < 2; c++) { h->hp[c] += (x[c] - h->hp[c]) * h->cut; x[c] -= h->hp[c] * .8f; }              // 低い音は響かせすぎない (濁るので)
        for (int k = 0; k < 4; k++) { float *p = &h->d[k][h->di[k]], y = *p, *q = &x[k & 1], z = *q + y * .6f; *p = z; *q = y - z * .6f; if (++h->di[k] == h->dn[k]) h->di[k] = 0; }
        for (int k = 0; k < 8; k++) { float y = h->b[k][h->i[k]]; h->lp[k] += (y - h->lp[k]) * .62f; v[k] = h->lp[k] * h->g[k]; sum += v[k]; }
        sum *= .25f;
        for (int k = 0; k < 8; k++) { h->b[k][h->i[k]] = x[k & 1] * .35f + v[k] - sum + 1e-20f; if (++h->i[k] == h->n[k]) h->i[k] = 0; }
        s[i * 2] += wet * (v[0] - v[2] + v[4] - v[6]); s[i * 2 + 1] += wet * (v[1] - v[3] + v[5] - v[7]);
    }
}

// ---- 曲 ----
typedef struct { double t, d; unsigned char key, vel, ch, mel; } Note;               // t 始まり、d 長さ (ミリ秒)
typedef struct { double t; unsigned char type, ch, a, b; int q; } Ev;                     // type は MIDI の番号 (0x90 など)
typedef struct { double t; int sec; char s[60]; } Mark;                                // 画面に出す、コードの名前と、今どこか (sec)
typedef struct { Note *n; Mark *mk; int nmk, trio, nn; Ev *e; int en; double len; int flat, ped, chans; float gain; char err[160]; } Song;
static int bynote(const void *a, const void *b) { const Note *x = a, *y = b; return x->t < y->t ? -1 : x->t > y->t ? 1 : x->key - y->key; }
static int rank(const Ev *e) { return e->type == 0x80 ? 0 : e->type == 0x90 ? 2 : 1; }
static int byev(const void *a, const void *b) { const Ev *x = a, *y = b; return x->t < y->t ? -1 : x->t > y->t ? 1 : rank(x) != rank(y) ? rank(x) - rank(y) : x->q - y->q; }
static double lim(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

// 曲の途中で「音量つまみ」(7 と 11) を動かして付けた強弱を、弾く強さに直す。一瞬で変わらないように、前後 1.5 秒とならす
static int knob(Song *s)
{
    int k = 0, last[2][16]; memset(last, -1, sizeof last); Ev *e = s->e;
    for (int i = 0; i < s->en; i++) if (e[i].type == 0xb0 && (e[i].a == 7 || e[i].a == 11)) { int *l = &last[e[i].a == 11][e[i].ch]; if (*l >= 0 && *l != e[i].b) k++; *l = e[i].b; }
    if (k < 4) return 0;
    double end = 0; for (int i = 0; i < s->nn; i++) end = fmax(end, s->n[i].t); int T = (int)(end / 50) + 2, W = 30; double mean = 0;
    float *db = malloc(T * 16 * sizeof(float)); double *sum = malloc((T + 1) * sizeof(double));
    for (int c = 0; c < 16; c++) {
        int v[2] = {100, 127}, i = 0; float *y = db + c * T;
        for (int t = 0; t < T; t++) { for (; i < s->en && e[i].t <= t * 50.; i++) if (e[i].type == 0xb0 && e[i].ch == c && (e[i].a == 7 || e[i].a == 11)) v[e[i].a == 11] = e[i].b; y[t] = lim(40 * log10((v[0] + 1) / 101. * (v[1] + 1) / 128.), -24, 6); }
        for (int r = 0; r < 2; r++) { sum[0] = 0; for (int t = 0; t < T; t++) sum[t + 1] = sum[t] + y[t]; for (int t = 0; t < T; t++) { int a = t > W ? t - W : 0, b = t + W < T ? t + W : T; y[t] = (sum[b] - sum[a]) / (b - a); } }
    }
#define KNOB(x) db[(x)->ch * T + (int)((x)->t / 50)]
    for (int i = 0; i < s->nn; i++) mean += KNOB(&s->n[i]) / s->nn;
    for (int i = 0; i < s->nn; i++) s->n[i].vel = lim(s->n[i].vel * pow(10, lim((KNOB(&s->n[i]) - mean) * .8, -9, 8) / 34), 20, 116);
    int j = 0; for (int i = 0; i < s->en; i++) if (!(e[i].type == 0xb0 && (e[i].a == 7 || e[i].a == 11))) e[j++] = e[i];
    s->en = j; free(db); free(sum); return 1;
}
// 伸ばしている旋律と同じ鍵を、伴奏が弱く打ち直す所は、旋律を残す (打ち直すと、旋律が急に消えて聞こえる)
static void keep(Song *s)
{
    int cur[128], j = 0; memset(cur, -1, sizeof cur); Note *n = s->n;
    for (int i = 0; i < s->nn; i++) {
        int o = cur[n[i].key]; if (o >= 0 && n[o].t + n[o].d > n[i].t + 60 && n[o].vel > n[i].vel + 16) { n[o].d = fmax(n[o].d, n[i].t + n[i].d - n[o].t); continue; }
        n[j] = n[i]; cur[n[j].key] = j; j++;
    }
    s->nn = j;
}

// 楽譜から作った MIDI に、足りないものだけを補う。dyn 強さが全部同じ曲の強弱、pedal ペダルのない曲のペダル
//   旋律を立てる、音の高さと厚みに合わせた強弱、低い音が変わるところで踏みかえるペダル、終わりをゆっくり
static void express(Song *s, int dyn, int pedal)
{
    Note *n = s->n; int N = s->nn; if (!N) return;
    double end = 0; for (int i = 0; i < N; i++) if (n[i].t > end) end = n[i].t;
    double *flow = malloc(N * sizeof(double)), mean = 0; int j0 = 0, j1 = 0;
    for (int i = 0; i < N; i++) {                                                      // 前後 2 秒の、音の高さと数
        while (n[j0].t < n[i].t - 2000) j0++; while (j1 < N && n[j1].t < n[i].t + 2000) j1++;
        double h = 0; for (int j = j0; j < j1; j++) h += n[j].key; flow[i] = (j1 - j0) * .55 + h / (j1 - j0) * .5; mean += flow[i] / N;
    }
    double *sum = malloc((N + 1) * sizeof(double));                                    // 急に変わらないように、前後とならす
    for (int r = 0; r < 2; r++) { sum[0] = 0; for (int i = 0; i < N; i++) sum[i + 1] = sum[i] + flow[i]; for (int i = 0, a = 0, b = 0; i < N; i++) { while (n[a].t < n[i].t - 2500) a++; while (b < N && n[b].t < n[i].t + 2500) b++; flow[i] = (sum[b] - sum[a]) / (b - a); } }
    free(sum); Ev *p = malloc((N * 2 + 4) * sizeof(Ev)); int pn = 0, low0 = 200, held[128] = {0}; double last = -1e9;
    for (int i = 0; i < N;) {
        int j = i; while (j < N && n[j].t - n[i].t < 12) j++;                          // 同時に始まる音
        int top = 0, low = 200; double t = n[i].t;
        for (int k = i; k < j; k++) { if (n[k].key > top) top = n[k].key; if (n[k].key < low) low = n[k].key; }
        int over = 0; for (int k = i - 1; k >= 0 && k > i - 40; k--) if (n[k].key > top && n[k].t + n[k].d > t + 30) over = 1;   // 上で伸びている音があれば、伴奏
        int next = j < N ? n[j].key : 200, hi = 0;
        for (int k = i; k >= 0 && n[k].t > t - 450; k--) if (n[k].key > hi) hi = n[k].key;
        for (int k = i; k < N && n[k].t < t + 450; k++) if (n[k].key > hi) hi = n[k].key;
        for (int k = i; k < j; k++) {
            int mel = !over && n[k].key == top && top >= 55 && top >= hi - 8;
            double v = 60 + (mel ? 12 : n[k].key == low && low < 55 ? 1 : -8) + lim((flow[k] - mean) * 1.1, -14, 14) + ((k * 7 + n[k].key * 5) % 5 - 2);
            if (mel) v += lim((n[k].key - 72) * .3, -4, 5);
            n[k].mel = mel; if (dyn) n[k].vel = lim(v, 22, 112);
            if (!mel && dyn) n[k].t += 6 + (k * 11 + n[k].key) % 7;                           // 旋律がほんの少し先
        }
        int mud = 0; double wait = 260;                                                          // 残っている音と半音でぶつかるか、低い所で全音でぶつかる
        for (int k = i; k < j; k++) { int a = n[k].key; if (a > 76 && n[k].d < 250) continue; for (int b = 21; b < 90; b++) if (held[b] && b != a) { int g = abs(a - b); if (g % 12 == 1 || g % 12 == 11 || (g == 2 && a < 67)) { mud = 1; if (g == 1 && (a < b ? a : b) < 64) wait = 180; } } }
        if (pedal && (last < 0 || t - last > 2600 || (t - last > 420 && low < low0 && low <= next) || (t - last > wait && mud))) {
            memset(held, 0, sizeof held); for (int k = i - 1; k >= 0 && k > i - 200; k--) if (n[k].t + n[k].d > t + 60) held[n[k].key] = 1;   // まだ鍵で伸ばしている音は、踏みなおしたペダルでも残る
            if (last >= 0) p[pn++] = (Ev){t - 2, 0xb0, 0, 64, 0};
            p[pn++] = (Ev){t + 70, 0xb0, 0, 64, 127}; last = t;
        }
        for (int k = i; k < j; k++) held[n[k].key] = 1;
        low0 = low; i = j;
    }
    if (dyn) {
    double r0 = end - 3500;                                                            // 終わりをゆっくり
#define SLOW(x) ((x) > r0 && r0 > 0 ? (x) + ((x) - r0) * ((x) - r0) / 9000 : (x))
    for (int i = 0; i < N; i++) { double e = SLOW(n[i].t + n[i].d); n[i].t = SLOW(n[i].t); n[i].d = e - n[i].t; }
    for (int i = 0; i < pn; i++) p[i].t = SLOW(p[i].t);
    for (int i = 0; i < s->en; i++) s->e[i].t = SLOW(s->e[i].t);
    end = SLOW(end); }
    qsort(n, N, sizeof(Note), bynote);
    if (pn) { p[pn++] = (Ev){end + 5000, 0xb0, 0, 64, 0}; for (int i = 0; i < pn; i++) s->e[s->en++] = p[i]; }
    free(p); free(flow);
}
// クラシックのノリ: 楽譜どおりの一定の速さに、テンポの揺れを付ける。amt は揺れの大きさ (0 から 1)
//   旋律が長く休む所を句の終わりと見て、句の中ほどで少し進み、山の音で軽くため、終わりでゆるむ。全体の長さは変えない
static void hump(double *g, int T, double a, double c, double b, double v) { for (int t = a > 0 ? a / 25 : 0; t < T && t * 25. < b; t++) { double x = t * 25. < c ? (t * 25. - a) / (c - a) : (b - t * 25.) / (b - c); if (x > 0) g[t] += v * (.5 - .5 * cos(M_PI * x)); } }
// その上に、長い周期の 1/f のゆらぎを重ねる: 周期が曲の長さから 8 秒までの波を、強さ (振幅の 2 乗) が周波数に反比例するように足す
//   どの波も曲の終わりでちょうどひと回りするので、全体の長さは変わらない。波の位相は曲ごとに決まり、いつも同じ演奏になる
static double drift = .025;                                                            // ゆらぎの大きさ (実効値。.025 は 2.5 %)
static void pink(double *f, int T, unsigned r)
{
    int K = T * 25 / 8000; double p = 0; for (int k = 1; k <= K; k++) { r = r * 1103515245u + 12345; double ph = (r >> 16 & 1023) * M_PI / 512, a = 1 / sqrt(k); p += a * a / 2; for (int t = 0; t < T; t++) f[t] += a * sin(2 * M_PI * k * t / T + ph); }
    for (int t = 0; t < T; t++) f[t] = K ? lim(f[t] / sqrt(p) * drift, -.07, .07) : 0;
}
static void sway(Song *s, double amt)
{
    int N = s->nn, m = 0; if (N < 8 || amt <= 0) return; double end = 0; for (int i = 0; i < N; i++) end = fmax(end, s->n[i].t); if (end < 8000) return;
    int T = (int)(end / 25) + 2; double *g = calloc(T, sizeof(double)), *sum = malloc((T + 1) * sizeof(double)), *mt = malloc((N + 2) * sizeof(double)), *sc = calloc(N + 2, sizeof(double)); int *mk = malloc(N * sizeof(int));
    for (int i = 0; i < N; i++) if (s->n[i].mel && (!m || s->n[i].t > mt[m - 1] + 40)) { mk[m] = s->n[i].key; mt[m++] = s->n[i].t; } mt[m] = end;
    for (int i = 0; i + 1 < m; i++) {                                                    // 句の終わりらしさ: まわりの音より、どれだけ長いか
        double a[17]; int k = 0; for (int j = i - 8; j <= i + 8; j++) if (j >= 0 && j + 1 < m) { double v = mt[j + 1] - mt[j]; int z = k++; while (z && a[z - 1] > v) a[z] = a[z - 1], z--; a[z] = v; }
        double v = mt[i + 1] - mt[i], r = v / fmax(a[k / 2], 60); if (r > 1.8 && v > 450) sc[i] = fmin(r, 4) * fmin(v, 2200);
    }
    double *cut = malloc((N + 2) * sizeof(double)); int nc = 0; cut[nc++] = 0;
    for (;;) { int b = -1; for (int i = 0; i + 1 < m; i++) if (sc[i] > 0 && (b < 0 || sc[i] > sc[b])) b = i; if (b < 0) break; sc[b] = 0; int ok = 1; for (int i = 0; i < nc; i++) if (fabs(cut[i] - mt[b]) < 4500) ok = 0; if (ok) { int z = nc++; while (z && cut[z - 1] > mt[b]) cut[z] = cut[z - 1], z--; cut[z] = mt[b]; double hold = mt[b + 1] - mt[b]; hump(g, T, mt[b] - 1500, mt[b] + hold * .3, mt[b] + fmax(hold, 700) + 500, .13); } }
    cut[nc] = end;
    for (int i = 0; i < nc; i++) {                                                       // 句の中: 進んで、山の音でためる
        double a = cut[i], b = cut[i + 1], L = b - a; int part = (int)ceil(L / 14000); if (L < 1500) continue; for (int q = 0; q < part; q++) hump(g, T, a + L * q / part, a + L * (q + .45) / part, a + L * (q + 1) / part, -.075);
        int hi = -1; for (int j = 0; j + 1 < m; j++) if (mt[j] > a + L * .15 && mt[j] < b - L * .12 && mt[j + 1] - mt[j] > 220 && (hi < 0 || mk[j] > mk[hi])) hi = j; if (hi >= 0) hump(g, T, mt[hi] - 500, mt[hi] + 80, mt[hi] + 750, .07);
    }
    for (int r = 0; r < 3; r++) { sum[0] = 0; for (int t = 0; t < T; t++) sum[t + 1] = sum[t] + g[t]; for (int t = 0; t < T; t++) { int a = t > 7 ? t - 7 : 0, b = t + 8 < T ? t + 8 : T; g[t] = (sum[b] - sum[a]) / (b - a); } }
    double mean = 0; for (int t = 0; t < T; t++) mean += g[t] / T; sum[0] = 0; double *f = calloc(T, sizeof(double)); pink(f, T, N * 2654435761u + (int)end); for (int t = 0; t < T; t++) sum[t + 1] = sum[t] + 25 * (1 + amt * (lim(g[t] - mean, -.12, .2) + f[t])); free(f);
#define SWAY(x) ((x) <= 0 ? (x) : (x) >= T * 25. ? sum[T] + (x) - T * 25. : sum[(int)((x) / 25)] + (sum[(int)((x) / 25) + 1] - sum[(int)((x) / 25)]) * ((x) / 25 - (int)((x) / 25)))
    for (int i = 0; i < N; i++) { Note *n = &s->n[i]; double e = SWAY(n->t + n->d); n->t = SWAY(n->t); n->d = e - n->t; } for (int i = 0; i < s->en; i++) s->e[i].t = SWAY(s->e[i].t);
    free(g); free(sum); free(mt); free(sc); free(mk); free(cut);
}
// f の曲を読む。feel が 1 なら、平らな曲に表情を付ける。speed は曲のもとの速さへの倍率
//   slow が 1 より大きければ、曲の途中で急に遅くなる所を、もとの速さの 1 / slow までにする。sw はテンポの揺れの大きさ
static Song *song_load(const char *f, int feel, int pedal, double speed, double slow, double sw)
{
    Song *s = calloc(1, sizeof *s); s->gain = 1; int size; unsigned char *d = slurp(f, &size);
    if (!d) { snprintf(s->err, sizeof s->err, "曲のファイルが開けません。名前を確かめてください: %s", f); return s; }
    tml_message *m = tml_load_memory(d, size); free(d);
    if (!m) { snprintf(s->err, sizeof s->err, "MIDI ファイル (.mid) として読めません: %s", f); return s; }
    int c = 0; for (tml_message *q = m; q; q = q->next) c++;
    s->n = malloc((c + 1) * sizeof(Note)); s->e = malloc((c * 5 + 16) * sizeof(Ev)); static int on[16][128]; memset(on, -1, sizeof on);
    int seen[128] = {0}, kinds = 0, ped = 0, mask = 0; double base = 500000, us = 500000, now = 0, was = 0, most = 0, end = 0;
    if (slow > 1) for (tml_message *q = m; q; q = q->next) { if (q->type == TML_SET_TEMPO || !q->next) { if (q->time - was > most) most = q->time - was, base = us; was = q->time; if (q->type == TML_SET_TEMPO) us = tml_get_tempo_value(q); } end = q->time; }
    us = base; was = 0;
    for (tml_message *q = m; q; q = q->next) {
        now += (q->time - was) * (feel && slow > 1 && us > base * slow && q->time < end - 20000 ? base * slow / us : 1); was = q->time; if (q->type == TML_SET_TEMPO) us = tml_get_tempo_value(q);
        double t = now / speed; int ch = q->channel & 15, k = q->key & 127;
        if ((q->type == TML_NOTE_ON && !q->velocity) || q->type == TML_NOTE_OFF || q->type == TML_NOTE_ON) {
            int o = on[ch][k]; if (o >= 0) { s->n[o].d = t - s->n[o].t; on[ch][k] = -1; }
            if (q->type == TML_NOTE_ON && q->velocity) { int v = q->velocity & 127; if (!seen[v]++) kinds++; mask |= 1 << ch; on[ch][k] = s->nn; s->n[s->nn++] = (Note){t, 200, k, v, ch, 0}; }
        } else if (q->type == TML_CONTROL_CHANGE || q->type == TML_PROGRAM_CHANGE || q->type == TML_PITCH_BEND) {
            if (q->type == TML_CONTROL_CHANGE && q->control == 64 && q->control_value > 63) ped++;
            int bend = q->type == TML_PITCH_BEND; s->e[s->en++] = (Ev){t, q->type, ch, bend ? q->pitch_bend & 127 : q->key & 127, bend ? q->pitch_bend >> 7 : q->control_value & 127};
        }
    }
    tml_free(m);
    if (!s->nn) { snprintf(s->err, sizeof s->err, "この MIDI ファイルには音がありません: %s", f); return s; }
    qsort(s->n, s->nn, sizeof(Note), bynote);
    double t0 = s->n[0].t; for (int i = 0; i < s->nn; i++) s->n[i].t -= t0; for (int i = 0; i < s->en; i++) s->e[i].t = s->e[i].t > t0 ? s->e[i].t - t0 : 0;
    for (; mask; mask &= mask - 1) s->chans++;
    s->flat = kinds <= 3; s->ped = ped >= 8;                                             // 数回だけのペダルは、ないのと同じ
    int ap = pedal && !s->ped && (s->flat || pedal > 1); if (feel && (s->flat || ap)) { express(s, s->flat, ap); if (s->flat) knob(s); }
    if (feel && !s->ped) keep(s); if (feel && s->flat) sway(s, sw);
    for (int i = 0; i < s->nn; i++) { Note *n = &s->n[i]; if (n->t < 0) n->t = 0; if (n->d < 30) n->d = 30; s->e[s->en++] = (Ev){n->t, 0x90, n->ch, n->key, n->vel}; s->e[s->en++] = (Ev){n->t + n->d, 0x80, n->ch, n->key, 0}; if (n->t + n->d > s->len) s->len = n->t + n->d; }
    for (int i = 0; i < s->en; i++) s->e[i].q = i;
    qsort(s->e, s->en, sizeof(Ev), byev); return s;
}
static void song_free(Song *s) { if (s) { free(s->n); free(s->e); free(s->mk); free(s); } }

// ---- 音を作る ----
// 録音の点と点の間を、前後 16 点から求める (直線でつなぐと、高い音に濁った成分が混じる)
#define TAP 16
#define PH 1024
static float sinc[PH + 1][TAP];
static double bes(double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= x / (2 * k) * (x / (2 * k)); s += t; } return s; }
static void sinc_init(void) { for (int p = 0; p <= PH; p++) { double sum = 0; for (int i = 0; i < TAP; i++) { double x = i - (TAP / 2 - 1) - (double)p / PH, r = x / (TAP / 2), w = r * r < 1 ? bes(8 * sqrt(1 - r * r)) / bes(8) : 0; sum += sinc[p][i] = (fabs(x) < 1e-9 ? 1 : sin(M_PI * x) / (M_PI * x)) * w; } for (int i = 0; i < TAP; i++) sinc[p][i] /= sum; } }
static void voice(tsf *f, struct tsf_voice *v, float *o, int n)
{
    struct tsf_region *r = v->region; int loop = v->loopStart < v->loopEnd;
    if (r->modLfoToFilterFc || r->modEnvToFilterFc || r->modLfoToPitch || r->modEnvToPitch || r->vibLfoToPitch || r->modLfoToVolume) { tsf_voice_render(f, v, o, n); return; }     // 揺れる音は、もとの作り方で
    double ps = v->sourceSamplePosition, step = tsf_timecents2Secsd(v->pitchInputTimecents) * v->pitchOutputFactor, end = r->end, le = v->loopEnd + 1.0; float ng = tsf_decibelsToGain(v->noteGainDB), *in = f->fontSamples;
    while (n > 0) {
        int k = n < TSF_RENDER_EFFECTSAMPLEBLOCK ? n : TSF_RENDER_EFFECTSAMPLEBLOCK; n -= k;
        float g = v->ampenv.level; tsf_voice_envelope_process(&v->ampenv, k, f->outSampleRate); float dg = (v->ampenv.level - g) / k;
        for (int i = 0; i < k && ps < end; i++, g += dg) {
            int at = (int)ps - (TAP / 2 - 1); const float *c = sinc[(int)((ps - (int)ps) * PH + .5)]; float s = 0;
            if (at >= 0 && (!loop || at + TAP <= (int)v->loopEnd)) for (int j = 0; j < TAP; j++) s += in[at + j] * c[j];
            else for (int j = 0; j < TAP; j++) { int q = at + j; if (loop && q > (int)v->loopEnd) q -= v->loopEnd - v->loopStart + 1; if (q >= 0) s += in[q] * c[j]; }
            if (v->lowpass.active) s = tsf_voice_lowpass_process(&v->lowpass, s);
            s *= ng * g; *o++ += s * v->panFactorLeft; *o++ += s * v->panFactorRight;
            ps += step; if (loop && ps >= le) ps -= v->loopEnd - v->loopStart + 1.0;
        }
        if (ps >= end || v->ampenv.segment == TSF_SEGMENT_DONE) { tsf_voice_kill(v); return; }
    }
    v->sourceSamplePosition = ps;
}

// ---- 演奏 ----
#define BASS_DB -1                                                                      // ピアノに合わせた、ベースとドラムの大きさ
#define DRUM_DB 7
typedef struct Player { tsf *f, *g; int nobass, nodrum; Hall hall; int rate; Song *s; int at; double pos, speed; int play; float vol, wet, peak; float hold[256], lg, need; float tune; int hand, off; void (*out)(struct Player *, const Ev *); } Player;                // g はベースとドラムの音源、tune は音の高さの直し (半音が 1)、hand はピアノをつないでいるか (チャンネル 15 は人の手が使うので、曲のペダルや停止で変えない)
// out があれば、曲のピアノの音は自分で鳴らさず、つないだピアノへ渡す (0 を渡すと、全部止める)。off は、今作っている音の並びの何点目か
static void pl_init(Player *p, tsf *f, int rate)
{
    p->f = f; p->rate = rate; p->speed = 1; p->vol = .8f; p->wet = .2f; p->lg = p->need = 1; sinc_init(); hall_init(&p->hall, rate);
    tsf_set_output(f, TSF_STEREO_INTERLEAVED, rate, 0); tsf_set_max_voices(f, 160);
    for (int c = 0; c < 16; c++) { tsf_channel_set_presetindex(f, c, 0); tsf_channel_set_tuning(f, c, p->tune); if (c == 9) tsf_channel_set_bank_preset(f, 9, 128, 0); }
}
static void band_init(Player *p, tsf *g) { tsf_set_output(g, TSF_STEREO_INTERLEAVED, p->rate, 0); tsf_set_max_voices(g, 96); tsf_channel_set_bank_preset(g, 0, 0, 0); tsf_channel_set_bank_preset(g, 9, 128, 0); p->g = g; }
static int band(Player *p, int ch) { return p->g && p->s && p->s->trio && (ch == 1 || ch == 9); }
static float cymbal(int k) { return k == 49 || k == 57 ? -5 : k == 51 || k == 53 || k == 59 ? -4.5 : k == 42 || k == 44 || k == 46 ? -2 : 0; }   // クラッシュ、ライド、ハイハットは控えめに
static void band_on(Player *p, int ch, int key, int vel)
{
    if (ch == 1 ? p->nobass : p->nodrum) return; tsf *f = p->g; float v = vel / 127.f; unsigned id = f->voicePlayIndex;
    if (ch == 1) tsf_channel_note_off_all(f, 0); if (key == 44) for (int i = 0; i < f->voiceNum; i++) if (f->voices[i].playingPreset >= 0 && f->voices[i].playingKey == 46) tsf_voice_endquick(f, &f->voices[i]);
    tsf_channel_note_on(f, ch == 1 ? 0 : 9, key, v); for (int i = 0; i < f->voiceNum; i++) if (f->voices[i].playingPreset >= 0 && f->voices[i].playIndex == id) f->voices[i].noteGainDB += 14 * log10f(v) + (ch == 1 ? BASS_DB : DRUM_DB + cymbal(key));
}
static void pl_on(Player *p, int ch, int key, int vel)
{
    if (band(p, ch)) { band_on(p, ch, key, vel); return; }
    tsf *f = p->f; if (ch == 9 && tsf_get_presetindex(f, 128, 0) < 0) return;          // 太鼓の音がない音源では、鳴らさない
    float v = vel / 127.f; unsigned id = f->voicePlayIndex; tsf_channel_note_on(f, ch, key, v);
    for (int i = 0; i < f->voiceNum; i++) { struct tsf_voice *q = &f->voices[i]; if (q->playingPreset < 0) continue;
        if (q->playIndex != id) { if (f->presetNum == 1 && q->playingKey == key && q->ampenv.segment != TSF_SEGMENT_DONE) { q->ampenv.parameters.release = .18f; tsf_voice_envelope_nextsegment(&q->ampenv, TSF_SEGMENT_SUSTAIN, f->outSampleRate); } continue; }   // 同じ弦をもう一度打つと、前の音は消える
        q->noteGainDB += 14 * log10f(v);                                               // SF2 の決まりに近い強弱
        if (vel < 84 && f->presetNum == 1) { float fc = 1500 * powf(2, vel / 84.f * 3.4f) + key * 12; if (!q->lowpass.active && fc < p->rate * .45f) { q->lowpass.QInv = 1.35; q->lowpass.active = 1; tsf_voice_lowpass_setup(&q->lowpass, fc / p->rate); } } }   // 弱い音は、やわらかい音色
}
static void pl_off(Player *p, int ch, int key) { if (band(p, ch)) { if (ch == 1) tsf_channel_note_off(p->g, 0, key); return; } if (key < 90 || p->f->presetNum > 1) tsf_channel_note_off(p->f, ch, key); }   // 高い音の弦には、音を止めるフェルトがない
static void pl_ev(Player *p, const Ev *e, int quiet)
{
    if (p->out && !band(p, e->ch) && e->ch != 9) { if (!quiet || e->type != 0x90) p->out(p, e); return; }
    if (e->type == 0x90) { if (!quiet) pl_on(p, e->ch, e->a, e->b); }
    else if (e->type == 0x80) pl_off(p, e->ch, e->a);
    else if (e->type == 0xc0) { if (e->ch == 9) tsf_channel_set_bank_preset(p->f, 9, 128, e->a) || tsf_channel_set_bank_preset(p->f, 9, 128, 0); else if (tsf_get_presetindex(p->f, 0, e->a) >= 0) tsf_channel_set_bank_preset(p->f, e->ch, 0, e->a); }
    else if (e->type == 0xe0) tsf_channel_set_pitchwheel(p->f, e->ch, e->b << 7 | e->a);
    else if (e->type == 0xb0 && e->a == 64 && p->f->presetNum == 1)                     // ピアノのペダルは 1 つ
        for (int c = 0; c < 16 - p->hand; c++) tsf_channel_midi_control(p->f, c, 64, e->b);
    else if (e->type == 0xb0 && e->a != 0 && e->a != 32) tsf_channel_midi_control(p->f, e->ch, e->a, e->b);
}
static void pl_quiet(Player *p) { if (p->out) p->out(p, 0); if (p->g) for (int i = 0; i < p->g->voiceNum; i++) if (p->g->voices[i].playingPreset >= 0) tsf_voice_endquick(p->g, &p->g->voices[i]); for (int c = 0; c < 16 - p->hand; c++) { tsf_channel_midi_control(p->f, c, 64, 0); tsf_channel_note_off_all(p->f, c); } }
static void pl_seek(Player *p, double t)
{
    pl_quiet(p); p->pos = t < 0 ? 0 : t; p->at = 0; if (!p->s) return;
    int last[16] = {0}; while (p->at < p->s->en && p->s->e[p->at].t < p->pos) { Ev *e = &p->s->e[p->at++]; if (e->type == 0xb0 && e->a == 64) last[e->ch] = e->b; else if (e->type != 0x90 && e->type != 0x80) pl_ev(p, e, 1); }
    for (int c = 0; c < 16; c++) if (last[c]) { Ev e = {0, 0xb0, c, 64, last[c]}; pl_ev(p, &e, 1); }
}
// 大きすぎる所は、少し先を見て、なめらかに音量を下げる (波の形をつぶさないので、歪まない)
static void limit(Player *p, float *o, int n, float gain)
{
    float top = 0;
    for (int at = 0; at < n; at += 128) {
        int k = n - at < 128 ? n - at : 128; float cur[256] = {0}, pk = 0, g0 = p->lg, *q = o + at * 2;
        for (int i = 0; i < k * 2; i++) { cur[i] = q[i] * gain; float a = fabsf(cur[i]); if (a > pk) pk = a; }
        float need = pk > .92f ? .92f / pk : 1, g1 = g0 + (1 - g0) * .0025f; if (g1 > need) g1 = need; if (g1 > p->need) g1 = p->need;
        for (int i = 0; i < k; i++) { float g = g0 + (g1 - g0) * (i + 1) / k; for (int c = 0; c < 2; c++) { float x = p->hold[i * 2 + c] * g; q[i * 2 + c] = x; if (fabsf(x) > top) top = fabsf(x); } }
        memcpy(p->hold, cur, sizeof cur); p->lg = g1; p->need = need;
    }
    p->peak = top > p->peak ? top : p->peak * .97f;
}
// n 点 (左右) を作る
static void pl_render(Player *p, float *o, int n)
{
    for (int i = 0; i < n;) {
        int k = n - i; p->off = i;
        if (p->play && p->s) {
            while (p->at < p->s->en && p->s->e[p->at].t <= p->pos) pl_ev(p, &p->s->e[p->at++], 0);
            if (p->at < p->s->en) { double w = ceil((p->s->e[p->at].t - p->pos) / 1000 / p->speed * p->rate); if (w < k) k = w < 1 ? 1 : (int)w; }
            p->pos += k * 1000. / p->rate * p->speed;
        }
        memset(o + i * 2, 0, k * 8); for (int v = 0; v < p->f->voiceNum; v++) if (p->f->voices[v].playingPreset != -1) voice(p->f, &p->f->voices[v], o + i * 2, k);
        if (p->g) for (int v = 0; v < p->g->voiceNum; v++) if (p->g->voices[v].playingPreset != -1) voice(p->g, &p->g->voices[v], o + i * 2, k);
        i += k;
    }
    p->off = 0; hall_run(&p->hall, o, n, p->wet); limit(p, o, n, p->vol * 1.8f * (p->s ? p->s->gain : 1));
}
