/* neo9.goose の C の側。Goose のスライスは { 場所, 長さ } を詰めた構造体で届く */
#include <gfx.h>
#include <snd.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#pragma pack(push, 1)
typedef struct { const uint8_t *data; int64_t len; } S;
typedef struct { const double *data; int64_t len; } Sd;
typedef struct { const float *data; int64_t len; } Sf;
typedef struct { const uint32_t *data; int64_t len; } Su;
#pragma pack(pop)
static const char *str(S s) { static char *b; static int64_t cap; if (s.len + 1 > cap) b = realloc(b, cap = s.len + 256); memcpy(b, s.data, s.len); b[s.len] = 0; return b; }
uint8_t n9g_open(S t, int w, int h) { return gfx_open(str(t), w, h) >= 0; }
#define V(n, a, c) void n9g_##n a { gfx_##n c; }
#define I(n, a, c) int n9g_##n a { return gfx_##n c; }
V(close, (void), ()) V(show, (void), ()) V(fps, (double n), (n)) I(overlay, (void), ()) double n9g_unit(void) { return gfx_unit(); } I(width, (void), ()) I(height, (void), ())
V(clear, (int c), (c)) V(color, (int c), (c)) V(alpha, (int c), (c)) V(pen, (double w), (w)) V(smooth, (uint8_t on), (on))
V(clip, (int x, int y, int w, int h), (x, y, w, h)) V(pset, (double x, double y), (x, y)) I(pget, (int x, int y), (x, y))
V(line, (double a, double b, double c, double d), (a, b, c, d)) V(box, (double a, double b, double c, double d), (a, b, c, d)) V(bar, (double a, double b, double c, double d), (a, b, c, d))
V(round, (double a, double b, double c, double d, double e), (a, b, c, d, e)) V(grad, (double a, double b, double c, double d, int e, int f), (a, b, c, d, e, f))
V(circle, (double x, double y, double r), (x, y, r)) V(disc, (double x, double y, double r), (x, y, r)) V(ellipse, (double x, double y, double r, double q), (x, y, r, q))
V(arc, (double x, double y, double r, double a, double b), (x, y, r, a, b)) V(pie, (double x, double y, double r, double a, double b), (x, y, r, a, b))
V(tri, (double a, double b, double c, double d, double e, double f), (a, b, c, d, e, f))
void n9g_poly(Sd p) { gfx_poly(p.data, p.len / 2); }
void n9g_polyline(Sd p) { gfx_polyline(p.data, p.len / 2); }
V(fill, (int x, int y), (x, y)) V(font, (double s, int k), (s, k))
void n9g_text(double x, double y, S s) { gfx_text(x, y, str(s)); }
double n9g_textw(S s) { return gfx_textw(str(s)); }
I(rgb, (int r, int g, int b), (r, g, b)) I(hsv, (double h, double s, double v), (h, s, v))
void n9g_blit(Su p) { unsigned *d = gfx_pixels(); int64_t n = (int64_t)gfx_width() * gfx_height(); if (p.len < n) n = p.len; for (int64_t i = 0; i < n; i++) { unsigned c = p.data[i]; d[i] = 0xff000000u | (c & 0xff00) | (c >> 16 & 255) | (c & 255) << 16; } }
int n9g_load(S s) { int r = gfx_load(str(s)); return r < 0 ? 0 : r; }
I(image, (int w, int h), (w, h)) V(target, (int i), (i)) V(draw, (int i, double x, double y), (i, x, y)) V(sprite, (int i, double x, double y, double s, double a), (i, x, y, s, a))
I(key, (void), ()) uint8_t n9g_down(int k) { return gfx_down(k) != 0; } I(mousex, (void), ()) I(mousey, (void), ()) I(mouseb, (void), ())
void n9g_play(S s) { snd_play(str(s)); }
void n9g_tone(int c, double h, double m) { snd_tone(c, h, m); }
void n9g_wave(int c, int w) { snd_wave(c, w); }
void n9g_vol(int c, double v) { snd_vol(c, v); }
void n9g_pcm(Sf p, double r) { snd_pcm(p.data, p.len, r); }
double n9g_ms(void) { return gfx_time(); }
