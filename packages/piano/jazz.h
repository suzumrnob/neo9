// ジャズ: メロディーとコードだけの楽譜 (.lead) から、ピアノトリオの演奏を作る
//   テーマ → アドリブ → テーマ。アドリブは番号 (seed) で決まり、同じ番号なら同じ演奏になる
//   アドリブの作り方: 句のリズムと、おおまかな山の形を先に決め、コードの音、音階、半音の寄り道に点数を付けて、
//   いちばん自然につながる道すじを選ぶ (動的計画法)
#include <stdint.h>
enum { MAJ, MIN, DOM, HALF, DIM, AUG, SUS, MIN6, ALT };
static const uint16_t CT[] = {0xa91, 0x489, 0x491, 0x449, 0x249, 0x511, 0x4a1, 0x289, 0x491};      // コードの音 (下の桁から、根音との差)
static const uint16_t SC[] = {0xab5, 0x6ad, 0x6b5, 0x56b, 0xb6d, 0x555, 0x6b5, 0xaad, 0x55b | 0x10};   // 音階
static const char *QN[] = {"6", "m7", "7", "m7b5", "dim", "7+", "7sus", "m6", "7b9"};
static const char *PN[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
typedef struct { int8_t r, q, b; } Cd;                                                 // 根音、種類、低音
typedef struct { double t, d; int k; } Mn;                                             // 旋律 (拍)
typedef struct { char title[120], by[60], err[160]; int tempo, ballad, tonic, bars, nm; double db; Cd c[96 * 4]; Mn m[800]; } Lead;
static int pcof(const char **s) { static const int8_t N[] = {9, 11, 0, 2, 4, 5, 7}; if (**s < 'A' || **s > 'G') return -1; int p = N[*(*s)++ - 'A']; while (**s == '#' || **s == 'b') p += *(*s)++ == '#' ? 1 : -1; return (p + 12) % 12; }
static int chord(const char *s, Cd *c)
{
    int r = pcof(&s); if (r < 0) return 0; const char *sl = strchr(s, '/'); c->r = c->b = r; if (sl) { sl++; int b = pcof(&sl); if (b >= 0) c->b = b; }
    int n = strcspn(s, "/"); char q[20]; snprintf(q, sizeof q, "%.*s", n, s);
    c->q = !strncmp(q, "maj", 3) || !*q || !strcmp(q, "6") || !strcmp(q, "69") ? MAJ : !strcmp(q, "m7b5") ? HALF : !strcmp(q, "m6") ? MIN6 : !strncmp(q, "dim", 3) ? DIM : *q == 'm' ? MIN : strstr(q, "sus") ? SUS : !strncmp(q, "aug", 3) || strstr(q, "#5") ? AUG : strstr(q, "b9") || strstr(q, "b5") ? ALT : DOM; return 1;
}
static Lead *lead_load(const char *f)
{
    Lead *l = calloc(1, sizeof *l); l->tempo = 160; int n; char *d = (char *)slurp(f, &n), *sv; if (!d) { snprintf(l->err, sizeof l->err, "曲のファイルが開けません。名前を確かめてください: %s", f); return l; }
    Cd cur = {0, MAJ, 0}; double open = -1; int line = 0;
    for (char *p = strtok_r(d, "\n", &sv); p; p = strtok_r(0, "\n", &sv)) {
        line++; p[strcspn(p, "\r")] = 0; char *bar = strchr(p, '|'); if (*p == '#' || !*p) continue;
        if (!bar) { char k[20], v[120]; if (sscanf(p, "%19s %119[^\n]", k, v) < 2) continue;
            if (!strcmp(k, "title")) snprintf(l->title, sizeof l->title, "%s", v); if (!strcmp(k, "by")) snprintf(l->by, sizeof l->by, "%.59s", v); if (!strcmp(k, "tempo")) l->tempo = atoi(v); if (!strcmp(k, "feel")) l->ballad = !strcmp(v, "ballad"); if (!strcmp(k, "db")) l->db = atof(v); if (!strcmp(k, "key")) { const char *q = v; l->tonic = pcof(&q); } continue; }
        if (l->bars == 96) break; *bar++ = 0; char *tk[4], *s2; int k = 0; for (char *q = strtok_r(p, " ", &s2); q && k < 4; q = strtok_r(0, " ", &s2)) tk[k++] = q;
        if (k == 3) { snprintf(l->err, sizeof l->err, "%d 行目のコードは、1 つ、2 つ、4 つのどれかで書いてください", line); break; }
        for (int b = 0; b < 4; b++) { if (k && b % (4 / k) == 0 && strcmp(tk[b * k / 4], ".") && !chord(tk[b * k / 4], &cur)) { snprintf(l->err, sizeof l->err, "%d 行目のコード %.20s が読めません。例: G  Am7  D7  Bm7b5", line, tk[b * k / 4]); free(d); return l; } l->c[l->bars * 4 + b] = cur; }
        double t = l->bars * 4; for (char *q = strtok_r(bar, " ", &s2); q; q = strtok_r(0, " ", &s2)) {
            int tie = *q == '~'; const char *z = q + tie; int rest = *z == 'r'; int pc = rest ? (z++, 0) : pcof(&z); int o = rest ? 0 : *z++ - '0'; double len = *z == ':' ? atof(z + 1) : 1;
            if (pc < 0 || o < 0 || o > 9 || len <= 0) { snprintf(l->err, sizeof l->err, "%d 行目の音 %.20s が読めません。例: D5:2 (レを 2 拍)、r:1 (休み)", line, q); free(d); return l; }
            if (!rest) { if (tie && l->nm && open == t) l->m[l->nm - 1].d += len; else if (l->nm < 800) l->m[l->nm++] = (Mn){t, len, o * 12 + 12 + pc}; } t += len; open = t; }
        l->bars++;
    }
    free(d); if (!l->err[0] && l->bars < 8) snprintf(l->err, sizeof l->err, "8 小節より短いので、演奏にできません: %s", f); return l;
}

// ---- 演奏を組み立てる ----
typedef struct { Song *s; Lead *l; uint32_t rnd; double ms, sw, rit; int cap, vo[4], nvo; Cd *c; int nb; } Band;   // c は演奏全体の 1 拍ごとのコード
static double rn(Band *b) { b->rnd ^= b->rnd << 13; b->rnd ^= b->rnd >> 17; b->rnd ^= b->rnd << 5; return (b->rnd >> 4) / 268435456.; }
static int pct(Band *b, int p) { return rn(b) * 100 < p; }
static double at(Band *b, double x) { double i = floor(x + 1e-6), f = x - i; if (fabs(f - .5) < .01) f = b->sw; else if (fabs(f - .25) < .01) f = b->sw / 2; else if (fabs(f - .75) < .01) f = (1 + b->sw) / 2; double t = (i + f) * b->ms; if (b->rit > 0 && x > b->rit) t += (x - b->rit) * (x - b->rit) * b->ms * .045; return t; }
static void put(Band *b, int ch, double x, double d, int key, double vel, double late, int mel)
{
    if (b->s->nn == b->cap || key < 21 || key > 108 || x < 0) return; double t = at(b, x) + late + (rn(b) - .5) * 9, e = at(b, x + d) + late; if (t < 0) t = 0;
    b->s->n[b->s->nn++] = (Note){t, fmax(e - t, 40), key, lim(vel + (rn(b) - .5) * 7, 8, 120), ch, mel};
}
static Cd cat(Band *b, double x) { int i = floor(x + 1e-6); return b->c[i < 0 ? 0 : i >= b->nb ? b->nb - 1 : i]; }
static int same(Cd a, Cd c) { return a.r == c.r && a.q == c.q && a.b == c.b; }
static int rel(int k, Cd c) { return ((k - c.r) % 12 + 12) % 12; }
static int in(uint16_t m, int k) { return m >> k & 1; }

// 左手の和音: 根音を抜いた 4 つの音を、前の和音から近い形で
static int voicing(Band *b, Cd c, int *v)
{
    static const int8_t V[][2][4] = {{{4, 7, 9, 14}, {9, 14, 16, 19}}, {{3, 7, 10, 14}, {10, 14, 15, 19}}, {{4, 9, 10, 14}, {10, 14, 16, 21}}, {{3, 6, 10, 12}, {10, 12, 15, 18}}, {{0, 3, 6, 9}, {6, 9, 12, 15}}, {{4, 8, 10, 14}, {10, 14, 16, 20}}, {{5, 9, 10, 14}, {10, 14, 17, 21}}, {{3, 7, 9, 14}, {9, 14, 15, 19}}, {{4, 8, 10, 13}, {10, 13, 16, 20}}};
    double best = 1e9; int bk[4]; for (int f = 0; f < 2; f++) for (int o = 36; o <= 60; o += 12) { double z = 0, mid = 0; int k[4]; for (int i = 0; i < 4; i++) { k[i] = o + c.r + V[c.q][f][i]; mid += k[i] / 4.; if (b->nvo) z += abs(k[i] - b->vo[i]); } if (k[0] < 48 || k[3] > 71) z += 40; z += fabs(mid - 58) * 1.2; if (z < best) { best = z; memcpy(bk, k, sizeof bk); } }
    memcpy(b->vo, bk, sizeof bk); b->nvo = 4; memcpy(v, bk, sizeof bk); return 4;
}
static void comp1(Band *b, double x, double d, double vel, int thin) { int v[4], n = voicing(b, cat(b, x + (fmod(x + 1e-6, 1) > .4 ? .55 : 0)), v); double roll = b->l->ballad ? 14 : 3; for (int i = thin ? 1 : 0; i < n; i++) put(b, 0, x, d, v[i], vel + i * 1.5, 6 + i * roll, 0); }
static void comp(Band *b, int from, int to, int busy)
{
    static const float P[][5] = {{0, 1.5, -1}, {1.5, 3.5, -1}, {.5, 2.5, -1}, {0, 2.5, -1}, {1.5, -1}, {1, 2.5, -1}, {0, 1.5, 3.5, -1}, {2.5, -1}, {.5, 3, -1}, {1.5, 2.5, -1}};
    if (b->l->ballad) { for (int x = from; x < to; x++) if (x == from || !same(cat(b, x), cat(b, x - 1)) || x % 4 == 0 || (x % 2 == 0 && pct(b, 35))) { int e = x + 1; while (e < to && e < x + 4 && e % 4 && same(cat(b, e), cat(b, x))) e++; comp1(b, x, e - x - .1, 41 + rn(b) * 6, 0); } return; }
    int last = -1, gap = 0; for (int x = from; x < to; x += 4) { int k; do k = rn(b) * 10; while (k == last); if (pct(b, 25) && last >= 0) k = last; last = k; if (!busy && !gap && pct(b, 14)) { gap = 1; continue; } gap = 0;
        for (int i = 0; P[k][i] >= 0; i++) { if (!busy && i && pct(b, 30)) continue; double q = P[k][i], nx = P[k][i + 1] >= 0 ? P[k][i + 1] - q : 4 - q, d = pct(b, 40) ? .45 : fmin(nx * .85, 1.8); comp1(b, x + q, d, (busy ? 52 : 47) + (fmod(q, 1) > .1 ? 4 : 0) + rn(b) * 6, pct(b, 25)); }
        for (int q = 1; q < 4; q++) if (x + q < to && !same(cat(b, x + q), cat(b, x + q - 1)) && q == 2 && pct(b, 55)) { int hit = 0; for (int i = 0; P[k][i] >= 0; i++) if (fabs(P[k][i] - 2) < .8) hit = 1; if (!hit) comp1(b, x + 2, .6, 48, 1); } }
}
// 句の音の高さを選ぶ: on[] 始まりの拍、want[] おおまかな山の形
static void line(Band *b, const double *on, const double *want, int n, int lo, int hi, int *out, double wild)
{
    static float co[96][100][2]; static short fr[96][100][2]; if (n > 96) n = 96;
    static const float IV[] = {1.7, 0, 0, .22, .35, .6, 1.3, .8, 1.3, 1.7, 2.6, 3.5, 1.7};
    for (int i = 0; i < n; i++) {
        double f = fmod(on[i] + 1e-6, 1), beat = fmod(on[i] + 1e-6, 4); int onb = f < .05, last = i == n - 1 || on[i + 1] - on[i] > 1.2; Cd c = cat(b, on[i] + (f > .4 && last ? .55 : 0)); double st = onb ? ((int)beat % 2 ? .6 : 1) : last ? .9 : .25; int fresh = onb && (int)on[i] > 0 && !same(cat(b, on[i] - 1), c);
        for (int k = lo; k <= hi; k++) for (int d = 0; d < 2; d++) {
            int r = rel(k, c), ct = in(CT[c.q], r), sc = in(SC[c.q], r), chr = !ct && !sc; double z = ct ? (r == 0 ? .15 * st : 0) : sc ? st * (r == 5 && c.q != MIN && c.q != SUS && c.q != HALF ? 2.2 : r == 2 || r == 9 ? .35 : 1) : .75 + st * 3;
            if (fresh && (r == 3 || r == 4 || r == 10 || r == 11)) z -= .5; if (last && !ct && r != 2 && r != 9) z += 2; if (chr && last) z += 8;
            z += (k - want[i]) * (k - want[i]) * .022 + rn(b) * wild; if (!i) { co[0][k - lo][d] = z; fr[0][k - lo][d] = -1; continue; }
            double best = 1e9; int bf = 0; Cd c0 = cat(b, on[i - 1]);
            for (int j = d ? lo : k; j <= (d ? k - 1 : hi); j++) for (int e = 0; e < 2; e++) { int iv = abs(k - j); if (iv > 12) continue; double y = co[i - 1][j - lo][e] + IV[iv]; int r0 = rel(j, c0); if (!in(CT[c0.q] | SC[c0.q], r0) && iv != 1) y += 6; if (chr && iv > 4) y += 1.2; if (e != d) y += .28; if (iv > 7 && on[i] - on[i - 1] < .4) y += 1.5; if (y < best) best = y, bf = (j - lo) * 2 + e; }
            co[i][k - lo][d] = best + z; fr[i][k - lo][d] = bf;
        }
    }
    double best = 1e9; int k = 0, d = 0; for (int q = 0; q <= hi - lo; q++) for (int e = 0; e < 2; e++) if (co[n - 1][q][e] < best) best = co[n - 1][q][e], k = q, d = e;
    for (int i = n - 1; i >= 0; i--) { out[i] = lo + k; int f = fr[i][k][d]; k = f >> 1; d = f & 1; }
}
// 句のリズム: 0 から len 拍まで
static int rhythm(Band *b, double len, double *on, int hot)
{
    int n = 0; double x = 0; int bal = b->l->ballad; while (x < len - .01 && n < 60) {
        double f = fmod(x + 1e-6, 1); if (f < .05) {
            int r = rn(b) * 100; if (r < (bal ? 22 : 11)) { for (int i = 0; i < 3; i++) on[n++] = x + i / 3.; x += 1; continue; }
            if (r < (bal ? 48 : hot && b->l->tempo < 150 ? 24 : 11)) { for (int i = 0; i < 4; i++) on[n++] = x + i * .25; x += 1; continue; }
            if (r < (bal ? 62 : 26)) { on[n++] = x; x += 1; continue; } if (r < (bal ? 66 : 31)) { x += .5; continue; } }
        on[n++] = x; x += .5; if (f > .4 && pct(b, 9)) x += 1;
    } return n;
}
static void phrase(Band *b, const double *on, const double *want, int n, double end, int vel, int lo, int hi)
{
    int k[96]; line(b, on, want, n, lo, hi, k, 1.1); int top = 0; for (int i = 0; i < n; i++) if (k[i] > k[top]) top = i;
    double lag = b->l->ballad ? 26 : 13; for (int i = 0; i < n; i++) {
        double nx = i + 1 < n ? on[i + 1] - on[i] : fmin(end - on[i], pct(b, 50) ? .45 : 1.3), f = fmod(on[i] + 1e-6, 1); if (nx < .2) nx = .25; Cd c = cat(b, on[i]); int r = rel(k[i], c);
        double v = vel + (k[i] - 72) * .45 + (f > .4 && f < .6 ? 4 : 0) + (i == top ? 9 : 0) + (i && k[i] < k[i - 1] && f > .4 && pct(b, 22) ? -13 : 0);
        if ((r == 4 && (c.q == MAJ || c.q == DOM) || r == 7) && f < .05 && nx >= .45 && pct(b, i == top ? 45 : 9)) { put(b, 0, on[i], .1, k[i] - 1, v - 12, lag - 42, 1); }            // 半音下から、すべり込む
        put(b, 0, on[i], nx > 1.1 ? nx * .85 : nx * .97, k[i], v, lag, 1);
        if (nx > .9 && pct(b, 30)) { for (int q = 3; q < 6; q++) if (in(CT[c.q], rel(k[i] - q, c))) { put(b, 0, on[i], nx * .85, k[i] - q, v - 14, lag, 0); break; } }
    }
}
static void solo(Band *b, int from, int to, int level)
{
    double x = from + (pct(b, 50) ? .5 : 1), on[96], want[96], keep[96], kl = 0; int kn = 0; double ks = 0, base = 70 + level * 2.5, amp = 6; int up = 1;
    while (x < to - 1.5) {
        double len = (b->l->ballad ? 3 : 4) + floor(rn(b) * (b->l->ballad ? 8 : 9 + level * 2)) * .5; int n; double left = to - x; if (len > left) len = left;
        if (kn && pct(b, 38) && kl <= left) { double a = fmod(x, 1) > .2 ? .5 : 0; if (a != ks) x += .5; len = kl; n = kn; memcpy(on, keep, sizeof on); base += rn(b) * 5 - 2.5; }            // 前の句のリズムを、もう一度使う
        else { double a = fmod(x, 1) > .2; n = 0; if (a) { on[n++] = 0; double o2[96]; int m = rhythm(b, len - .5, o2, level); for (int i = 0; i < m && n < 90; i++) on[n++] = o2[i] + .5; } else n = rhythm(b, len, on, level); base = 69 + level * 2.5 + rn(b) * 7; amp = 5 + rn(b) * 6; up = pct(b, 60); memcpy(keep, on, sizeof on); kn = n; kl = len; ks = a ? .5 : 0; }
        base = lim(base, 66, 80); for (int i = 0; i < n; i++) { double p = on[i] / len; want[i] = base + (up ? amp * sin(M_PI * pow(p, .8)) : amp * cos(M_PI * p * 1.2)); on[i] += x; } while (n && on[n - 1] >= to - .1) n--;
        if (n) phrase(b, on, want, n, x + len + 1, 70 + level * 4, 58, 93); double rest = pct(b, 30) ? 2 : pct(b, 50) ? 1.5 : 1; x = floor((x + len + rest) * 2 + .5) / 2;
    }
}
// 両手の和音で盛り上げる所
static void blocks(Band *b, int from, int to)
{
    static const float P[][6] = {{0, 1.5, 3, -1}, {.5, 1.5, 2.5, 3.5, -1}, {0, 1, 1.5, 3.5, -1}, {1.5, 2.5, 3.5, -1}, {0, .5, 1.5, 3, -1}, {1, 2.5, 3, -1}};
    double on[96], want[96]; int k[96]; for (int x = from; x < to; x += 8) { int n = 0, p = rn(b) * 6, q = pct(b, 60) ? p : rn(b) * 6; for (int i = 0; P[p][i] >= 0; i++) on[n++] = x + P[p][i]; for (int i = 0; P[q][i] >= 0; i++) if (x + 4 + P[q][i] < to) on[n++] = x + 4 + P[q][i];
        double a = 80 + rn(b) * 5; for (int i = 0; i < n; i++) want[i] = a + 3 * sin(i * M_PI / n); line(b, on, want, n, 72, 91, k, .7);
        for (int i = 0; i < n; i++) { double nx = i + 1 < n ? on[i + 1] - on[i] : x + 8 - on[i], d = nx < .6 ? .42 : fmin(nx * .75, 1.4); Cd c = cat(b, on[i] + (fmod(on[i], 1) > .4 ? .55 : 0)); put(b, 0, on[i], d, k[i], 84, 8, 1); put(b, 0, on[i], d, k[i] - 12, 76, 8, 0); for (int z = 4; z < 9; z++) if (in(CT[c.q], rel(k[i] - z, c))) { put(b, 0, on[i], d, k[i] - z, 72, 8, 0); break; } comp1(b, on[i], d, 60, 0); } }
}
// テーマ: 楽譜の旋律に、少しくずしたリズム、和音、合いの手を付ける。lb は曲の中の拍、x0 は演奏の中の拍
static void theme(Band *b, int x0, int l0, int l1, int again)
{
    Lead *l = b->l; double sum = 0; for (int i = 0; i < l->nm; i++) sum += l->m[i].k; int up = l->nm && sum / l->nm < 70 ? 12 : 0; double lag = l->ballad ? 24 : 9, end = l0;
    for (int i = 0; i <= l->nm; i++) {
        double t = i < l->nm ? l->m[i].t : l1; if (t < l0) continue; if (t >= l1) t = l1;
        if (t - end >= 2.4 && pct(b, l->ballad ? 75 : 55)) { double on[96], want[96], s = x0 + end - l0 + (l->ballad ? .5 : 1), len = t - end - 1.5; if (len > 4) len = 4; int n = rhythm(b, len, on, 0); double a = 76 + rn(b) * 6; for (int q = 0; q < n; q++) { on[q] += s; want[q] = a + 4 * sin(q); } if (n) phrase(b, on, want, n, s + len, 54, 68, 92); }   // 合いの手
        if (t == l1) break; Mn m = l->m[i]; double x = m.t, d = m.d, prev = i ? l->m[i - 1].t + l->m[i - 1].d : -9, f = fmod(x + 1e-6, 1); if (f < .05 && x - .5 >= l0 && d >= 1 && (i ? l->m[i - 1].d >= 1 : 1) && pct(b, l->ballad ? 10 : again ? 42 : 28)) { x -= .5; d += .5; if (b->s->nn && prev > x) { for (int q = b->s->nn - 1; q >= 0 && q > b->s->nn - 5; q--) if (b->s->n[q].ch == 0 && b->s->n[q].mel && b->s->n[q].t + b->s->n[q].d > at(b, x0 + x - l0)) b->s->n[q].d = fmax(60, at(b, x0 + x - l0) - b->s->n[q].t); } }
        double y = x0 + x - l0; if (y < 0) y = 0; int k = m.k + up; Cd c = cat(b, y + (fmod(y + 1e-6, 1) > .4 ? .55 : 0)); double v = (l->ballad ? 66 : 76) + (k - 72) * .35;
        put(b, 0, y, d > 1.5 ? d * .92 : l->ballad ? d : d * .82, k, v, lag, 1);
        if (again && d >= 1 && !l->ballad && k > 66) put(b, 0, y, d * .8, k - 12, v - 12, lag, 0);
        if (d >= (l->ballad ? 1 : .9) && (((int)(x + .5) % 2 == 0) || d >= 2)) { int got = 0; for (int q = 3; q < 10 && got < (l->ballad ? 2 : 1) + again; q++) if (in(CT[c.q], rel(k - q, c)) && k - q > 57) { put(b, 0, y, d * .85, k - q, v - 17, lag, 0); got++; q += 2; } }
        end = m.t + m.d;
    }
}
// ベース: 2 拍ずつ (two)、または 1 拍ずつ歩く
static int near(int pc, int k) { int d = ((pc - k) % 12 + 18) % 12 - 6; k += d; while (k < 28) k += 12; while (k > 52) k -= 12; return k; }
static void bass(Band *b, int from, int to, int two)
{
    int k = near(cat(b, from).b, 38); double bal = b->l->ballad ? 4 : 0;
    if (two) { for (int x = from; x < to; x += 2) { Cd c = cat(b, x), p = cat(b, x - 1); int first = x == from || !same(c, p) || x % 4 == 0; int fifth = c.q == HALF || c.q == DIM ? 6 : c.q == AUG ? 8 : 7; int nk = near(first ? c.b : (c.r + fifth) % 12, first ? 36 : k); if (nk == k && !first) nk = near((c.r + fifth) % 12, 40); k = nk; int nx = x + 2 < to ? near(cat(b, x + 2).b, 36) : k; put(b, 1, x, 1.7, k, 78 - bal, 0, 0); if (pct(b, 30)) put(b, 1, x + 1.5, .4, nx + (pct(b, 50) ? 1 : -1), 64 - bal, 0, 0); else if (pct(b, 14)) put(b, 1, x + 1, .8, k, 62 - bal, 0, 0); } return; }
    int dir = 1; for (int x = from; x < to;) {
        int e = x + 1; while (e < to && e - x < 4 && same(cat(b, e), cat(b, x))) e++; int n = e - x; Cd c = cat(b, x), g = e < to ? cat(b, e) : cat(b, e - 1); int more = same(c, g), again = x > from && same(cat(b, x - 1), c);
        int tgt[4], s = again && pct(b, 60) ? near((c.r + (pct(b, 50) ? 7 : c.q == MIN || c.q == HALF || c.q == DIM || c.q == MIN6 ? 3 : 4)) % 12, k) : near(c.b, k); if (s == k && x > from) s = again ? near((c.r + 7) % 12, k) : k > 40 ? k - 12 : k + 12; if (s < 28) s += 12; if (s > 46) dir = -1; if (s < 33) dir = 1; tgt[0] = s;
        int go = near(more ? (g.r + 7) % 12 : g.b, s + dir * 4); if (n > 1) { int ap = go + (pct(b, 50) ? -1 : 1); if (pct(b, 25)) ap = go + 7 <= 50 && pct(b, 50) ? go + 7 : go - 5 >= 28 ? go - 5 : ap; tgt[n - 1] = ap;            // 次の根音へ、半音か 5 度で近づく
            int p = s; for (int i = 1; i < n - 1; i++) { double best = 1e9; int bq = p; double ideal = s + (tgt[n - 1] - s) * (double)i / (n - 1) + dir * 2; for (int q = 28; q <= 52; q++) { int r = rel(q, c), iv = abs(q - p); if (!iv || iv > 7) continue; double z = in(CT[c.q], r) ? 0 : in(SC[c.q], r) ? .7 : 4; z += fabs(q - ideal) * .3 + (iv > 4 ? .8 : 0) + rn(b) * 1.1 + (q == tgt[n - 1] ? 1.5 : 0); if (z < best) best = z, bq = q; } tgt[i] = p = bq; } if (tgt[n - 1] == tgt[n - 2]) tgt[n - 1] = tgt[n - 1] < go ? go + 1 : go - 1; if (tgt[n - 1] == tgt[n - 2]) tgt[n - 1] = go > 40 ? go - 5 : go + 7; }
        for (int i = 0; i < n; i++) { int q = tgt[i] < 28 ? tgt[i] + 12 : tgt[i]; put(b, 1, x + i, .93, q, 78 + ((x + i) % 2 ? 5 : 0), -2, 0); if (pct(b, 7)) put(b, 1, x + i + .5, .3, q, 50, 0, 0); k = q; } x = e; if (pct(b, 30)) dir = -dir;
    }
}
// ドラム: style 0 ブラシ、1 ライドシンバル。solo_ はドラムだけの所
static void hit(Band *b, double x, int k, double v) { put(b, 9, x, .5, k, v, (k == 38 || k == 37) ? 5 : 0, 0); }
static void fill(Band *b, int x, int beats) { static const int T[] = {38, 48, 45, 41}; int tri = pct(b, 60), z = 0; for (int i = 0; i < beats; i++) for (int q = 0; q < (tri ? 3 : 2); q++) { if (pct(b, 14)) continue; hit(b, x + i + (tri ? q / 3. : q * .5), T[z], 46 + i * 9 + (q ? -8 : 6)); if (pct(b, 45) && z < 3) z++; } }
static void drums(Band *b, int from, int to, int style, int crash)
{
    int bal = b->l->ballad; for (int x = from; x < to; x += 4) {
        int fl = !bal && (x + 4 - from) % 32 == 0 && pct(b, 85) ? 2 : !bal && (x + 4 - from) % 16 == 0 && pct(b, 45) ? 1 : 0;
        for (int q = 0; q < 4; q++) { if (x + q >= to) break; if (q % 2) hit(b, x + q, 44, bal ? 40 : 54); if (!bal) hit(b, x + q, 35, 27 + (q ? 0 : 5)); if (style == 0) { if (bal) { hit(b, x + q, 40, 50 + (q % 2 ? 7 : 0)); if (q % 2 && pct(b, 35)) hit(b, x + q + .5, 34, 36); } else if (q < 4 - fl) { hit(b, x + q, q % 2 ? 39 : 34, q % 2 ? 58 : 46); if (q % 2) hit(b, x + q + .5, 34, 38); if (!(q % 2)) hit(b, x + q, 40, 30); } } else { if (q < 4 - fl || fl == 1) { hit(b, x + q, 51, q % 2 ? 62 : 54); if (q % 2 ? pct(b, 88) : pct(b, 12)) hit(b, x + q + .5, 51, 44); } } }
        if (style && !fl) { if (pct(b, 38)) hit(b, x + 3, 37, 44); for (int i = 0; i < 2; i++) if (pct(b, 42)) hit(b, x + floor(rn(b) * 4) + (pct(b, 70) ? .5 : 0), 38, 24 + rn(b) * 20); if (pct(b, 16)) hit(b, x + 1.5 + 2 * pct(b, 50), 35, 56); }
        if (fl) fill(b, x + 4 - fl, fl);
    }
    if (crash) { hit(b, from, 49, bal ? 34 : 62); if (!bal) hit(b, from, 35, 62); }
}
static void drumsolo(Band *b, int from, int to)
{
    static const int T[] = {38, 38, 38, 48, 45, 41}; double cell[12]; int cn = 0; for (int x = from; x < to; x += 4) { int bar = (x - from) / 4; if (bar % 2 == 0) { cn = 0; int tri = pct(b, 45); for (int q = 0; q < 4; q++) for (int z = 0; z < (tri ? 3 : 2); z++) if (pct(b, z ? 62 : 78)) cell[cn++] = q + (tri ? z / 3. : z * .5); }
        for (int q = 1; q < 4; q += 2) hit(b, x + q, 44, 60); for (int i = 0; i < cn; i++) { int ac = pct(b, 36), k = bar == 3 ? T[(int)(i * 6 / (cn + 1))] : ac ? T[(int)(rn(b) * 6)] : 38; hit(b, x + cell[i], k, ac ? 82 : 50); if (ac && pct(b, 45)) hit(b, x + cell[i], 35, 70); } }
}
static int bymark(const void *a, const void *b) { double x = ((Mark *)a)->t, y = ((Mark *)b)->t; return x < y ? -1 : x > y; }
static void mark(Band *b, double x, int sec, const char *t) { Song *s = b->s; if (s->nmk < 1500) { Mark *m = &s->mk[s->nmk++]; m->t = at(b, x); m->sec = sec; snprintf(m->s, sizeof m->s, "%s", t); } }

// f の楽譜を、seed 番の演奏にする
static Song *jazz_load(const char *f, int seed)
{
    Song *s = calloc(1, sizeof *s); s->gain = 1; Lead *l = lead_load(f); if (l->err[0]) { snprintf(s->err, sizeof s->err, "%s", l->err); free(l); return s; }
    Band B = {s, l}, *b = &B; b->rnd = seed * 2654435761u ^ 0x9e3779b9u; if (!b->rnd) b->rnd = 1; for (int i = 0; i < 20; i++) rn(b);
    b->ms = 60000. / l->tempo; b->sw = l->ballad ? .63 : l->tempo > 210 ? .59 : l->tempo > 170 ? .62 : .65; b->cap = 24000; s->n = malloc(b->cap * sizeof(Note)); s->mk = malloc(1500 * sizeof(Mark)); s->trio = 1; s->chans = 3;
    int C = l->bars * 4, trade = !l->ballad && l->tempo >= 170 && l->bars == 32, nsolo = l->ballad ? 1 : 2; Cd *so = malloc(C * sizeof(Cd)), *hd = malloc(C * sizeof(Cd)); memcpy(so, l->c, C * sizeof(Cd));
    // くり返しへ戻る 2 小節に動きがなければ、I VI7 II V にする。長い V7 は II V に分ける
    int still = 1; for (int i = C - 8; i < C; i++) if (rel(so[i].r, (Cd){l->tonic}) || so[i].q != MAJ) still = 0; int T = l->tonic;
    if (still) { for (int i = 0; i < 2; i++) so[C - 6 + i] = (Cd){(T + 9) % 12, ALT, (T + 9) % 12}, so[C - 4 + i] = (Cd){(T + 2) % 12, MIN, (T + 2) % 12}, so[C - 2 + i] = (Cd){(T + 7) % 12, DOM, (T + 7) % 12}; } memcpy(hd, so, C * sizeof(Cd));
    for (int i = 0; i < C;) { int e = i + 1; while (e < C && same(so[e], so[i])) e++; Cd c = so[i], g = so[e % C], p = so[(i + C - 1) % C]; int n = e - i; if (c.q == DOM && n >= 4 && rel(g.r, c) == 5 && !(p.r == (c.r + 7) % 12)) { int h = n >= 8 ? 4 : 2; int a = n > 8 ? e - 8 : i; for (int q = 0; q < h; q++) so[a + q] = (Cd){(c.r + 7) % 12, g.q == MIN || g.q == MIN6 ? HALF : MIN, (c.r + 7) % 12}; } i = e; }
    int half = l->bars == 32 ? 64 : 0, hb = l->ballad ? C - half : C, intro = 16, tag = 16, sl = l->ballad && half ? half : C, total = intro + C + nsolo * sl + trade * C + hb + tag + 8; b->nb = total; b->c = malloc(total * sizeof(Cd)); int x = 0, x1;
    for (int i = 0; i < intro; i++) b->c[x++] = so[C - 16 + i]; for (int i = 0; i < C; i++) b->c[x++] = hd[i]; for (int q = 0; q < nsolo; q++) for (int i = 0; i < sl; i++) b->c[x++] = so[i]; if (trade) for (int i = 0; i < C; i++) b->c[x++] = so[i]; for (int i = C - hb; i < C; i++) b->c[x++] = hd[i];
    Cd I = {T, MAJ, T}, TG[4] = {{(T + 4) % 12, MIN, (T + 4) % 12}, {(T + 9) % 12, ALT, (T + 9) % 12}, {(T + 2) % 12, MIN, (T + 2) % 12}, {(T + 7) % 12, DOM, (T + 7) % 12}}; if (still) for (int i = x - 6; i < x; i++) b->c[i] = I; for (int i = 0; i < tag; i++) b->c[x++] = TG[(i / 2) % 4]; for (int i = 0; i < 8; i++) b->c[x++] = I;
    b->rit = total - 14; double pg[96], pw[96];
    // 前奏
    x = 0; mark(b, 0, 1, "前奏"); { int n = rhythm(b, 7, pg, 0); for (int i = 0; i < n; i++) pg[i] += 1, pw[i] = 76 + 5 * sin(i * .5); phrase(b, pg, pw, n, 12, 62, 64, 90); n = rhythm(b, 4, pg, 0); for (int i = 0; i < n; i++) pg[i] += 10, pw[i] = 74 - i * .6; phrase(b, pg, pw, n, 16, 60, 62, 88); } comp(b, 0, 16, 0); bass(b, 0, 16, 1); drums(b, 0, 16, 0, 0); x = intro;
    // テーマ
    mark(b, x, 1, "テーマ"); theme(b, x, 0, C, 0); comp(b, x, x + C, 0); drums(b, x, x + C, 0, 1); if (l->ballad || l->bars != 32) bass(b, x, x + C, 1); else { bass(b, x, x + 64, 1); bass(b, x + 64, x + 96, 0); bass(b, x + 96, x + C, 1); } x += C;
    // アドリブ
    for (int q = 0; q < nsolo; q++) { char t[40]; snprintf(t, sizeof t, nsolo > 1 ? "アドリブ %d" : "アドリブ", q + 1); mark(b, x, 1, t); x1 = x + sl; int bl = !l->ballad && q == nsolo - 1 && l->bars >= 24 ? x1 - 32 : x1; solo(b, x, bl, q); comp(b, x, bl, q); if (bl < x1) { mark(b, bl, 1, "アドリブ (和音で)"); blocks(b, bl, x1); } bass(b, x, x1, l->ballad); drums(b, x, x1, !l->ballad, 1); x = x1; }
    if (trade) { mark(b, x, 1, "ピアノとドラムのかけ合い"); for (int i = 0; i < C; i += 32) { solo(b, x + i, x + i + 16, 1); comp(b, x + i, x + i + 16, 1); bass(b, x + i, x + i + 16, 0); drums(b, x + i, x + i + 16, 1, i > 0); drumsolo(b, x + i + 16, x + i + 32); } x += C; }
    mark(b, x, 1, "テーマ"); theme(b, x, C - hb, C, 1); comp(b, x, x + hb, 1); drums(b, x, x + hb, l->ballad ? 0 : 1, 1); if (l->ballad) bass(b, x, x + hb, 1); else { bass(b, x, x + hb / 2, 1); bass(b, x + hb / 2, x + hb, 0); } x += hb;
    // 終わり
    mark(b, x, 1, "終わり"); { int n = rhythm(b, 6, pg, 0); for (int i = 0; i < n; i++) pg[i] += x + 1, pw[i] = 78 + 4 * sin(i * .6); phrase(b, pg, pw, n, x + 8, 64, 66, 91); n = rhythm(b, 5, pg, 0); for (int i = 0; i < n; i++) pg[i] += x + 9, pw[i] = 75 + i * .9; phrase(b, pg, pw, n, x + 16, 62, 66, 91); } comp(b, x, x + 16, 0); bass(b, x, x + 16, 1); drums(b, x, x + 15, 0, 0); x += 16;
    { int R = 48 + T, a = T > 6 ? -12 : 0; static const int F[] = {4, 9, 14, 19, 23, 28}; for (int i = 0; i < 6; i++) put(b, 0, x, 7, R + a + F[i], 58 + i * 2, 18 + i * (l->ballad ? 55 : 28), i == 5); put(b, 1, x, 7, near(T, 32), 80, 0, 0); hit(b, x, 49, 46); hit(b, x, 51, 44); hit(b, x, 35, 44); }
    for (int i = 0; i < b->nb - 7; i++) if (!i || !same(b->c[i], b->c[i - 1])) { char t[24]; Cd c = b->c[i]; snprintf(t, sizeof t, "%s%s%s%s", PN[c.r], QN[c.q], c.b != c.r ? "/" : "", c.b != c.r ? PN[c.b] : ""); mark(b, i, 0, t); }
    qsort(s->mk, s->nmk, sizeof(Mark), bymark); qsort(s->n, s->nn, sizeof(Note), bynote); s->e = malloc((s->nn * 2 + total * 2 + 8) * sizeof(Ev));
    if (l->ballad) for (int i = 0; i < total - 7; i++) if (i % 4 == 0 || !same(b->c[i], b->c[i - 1])) { if (i) s->e[s->en++] = (Ev){at(b, i) - 4, 0xb0, 0, 64, 0}; s->e[s->en++] = (Ev){at(b, i) + 75, 0xb0, 0, 64, 127}; }
    for (int i = 0; i < s->nn; i++) { Note *n = &s->n[i]; for (int j = i + 1; j < s->nn && s->n[j].t < n->t + n->d; j++) if (s->n[j].key == n->key && s->n[j].ch == n->ch) { n->d = fmax(20, s->n[j].t - n->t - 1); break; } s->e[s->en++] = (Ev){n->t, 0x90, n->ch, n->key, n->vel}; s->e[s->en++] = (Ev){n->t + n->d, 0x80, n->ch, n->key, 0}; if (n->t + n->d > s->len) s->len = n->t + n->d; }
    s->e[s->en++] = (Ev){s->len, 0xb0, 0, 64, 0}; for (int i = 0; i < s->en; i++) s->e[i].q = i; qsort(s->e, s->en, sizeof(Ev), byev); s->gain = pow(10, (l->db - 7) / 20); free(b->c); free(so); free(hd); free(l); return s;
}