/* SDL3 の窓・できごと・ゲームパッド・音・絵のファイルのうち、公式の gfx と audio が使うものだけ */
#include "n9sdl3.h"
#include "names.h"                                /* キーの名前の表。SDL3 のソースから、組み立てるときに抜き出す (tools/goosegfx.sh) */
#include <stdarg.h>
#include <stdio.h>
#include <strings.h>
#include <time.h>
SYS("F$Decode") int F_Decode(const void *data, int n, int *wh); SYS("F$Decoded") int F_Decoded(void *out);
#define P __attribute__((target("atomics")))
P static void waiton(int *p, int v, long long ns) { __builtin_wasm_memory_atomic_wait32(p, v, ns); }

/* ----- 失敗のわけ、設定 ----- */
static char err[1600];
bool n9_err(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(err, sizeof err, f, a); va_end(a); return false; }
const char *SDL_GetError(void) { return err; }
void SDL_SetAssertionHandler(SDL_AssertionHandler h, void *u) {}
bool SDL_SetHint(const char *n, const char *v) { return true; }
bool SDL_ResetHint(const char *n) { return true; }
extern const char *n9_want;
SDL_PropertiesID SDL_CreateProperties(void) { n9_want = NULL; return 1; }
void SDL_DestroyProperties(SDL_PropertiesID p) {}
bool SDL_SetBooleanProperty(SDL_PropertiesID p, const char *n, bool v) { return true; }
extern const char *n9_want;
bool SDL_SetStringProperty(SDL_PropertiesID p, const char *n, const char *v) { if (!strcmp(n, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING)) n9_want = v; return true; }
void *SDL_GetPointerProperty(SDL_PropertiesID p, const char *n, void *d) { return d; }
Sint64 SDL_GetNumberProperty(SDL_PropertiesID p, const char *n, Sint64 d) { return d; }
Uint64 SDL_GetTicksNS(void) { static double t0; double t = F_Tick(); if (!t0) t0 = t - 1; return (Uint64)((t - t0) * 1e6); }
#undef SDL_malloc
#undef SDL_free
void *SDL_malloc(size_t n) { return malloc(n ? n : 1); }
void SDL_free(void *p) { free(p); }
char *SDL_strstr(const char *a, const char *b) { return strstr(a, b); }
int SDL_strcmp(const char *a, const char *b) { return strcmp(a, b); }
int SDL_strcasecmp(const char *a, const char *b) { return strcasecmp(a, b); }
const char *SDL_getenv(const char *n) { return getenv(n); }
int SDL_atoi(const char *s) { return atoi(s); }
Uint32 SDL_StepUTF8(const char **s, size_t *n) {
    const Uint8 *p = (const Uint8 *)*s; Uint32 c = *p; if (!c) return 0;
    int k = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : -1;
    p++; if (k < 0) { *s = (const char *)p; return 0xfffd; } if (k) c &= 0x3f >> k;
    while (k--) { if ((*p & 0xc0) != 0x80) { *s = (const char *)p; return 0xfffd; } c = c << 6 | (*p++ & 63); }
    *s = (const char *)p; return c;
}

/* ----- 窓 ----- 開けるのは 1 つ */
static SDL_Window *win; static bool texton, rel; static int mx, my;
static int glmod = -1, (*glo)(void *, int, int, int); static void (*gls)(int, int, int, void *), (*glc)(void);
SDL_Window *n9_window(void) { return win; }
bool n9_glopen(SDL_Window *w) {
    if (glmod < 0) { glmod = F_Link("gl"); if (glmod < 0) return n9_err("module gl not found"); glo = (void *)F_Entry(glmod, "gl_open"); gls = (void *)F_Entry(glmod, "gl_swap"); glc = (void *)F_Entry(glmod, "gl_close"); }
    if (glo(&w->w, w->w.w, w->w.h, 0) < 0) return n9_err("WebGL2 is not available"); w->gl = true; return true;
}
void n9_glclose(void) { if (win && win->gl) { glc(); win->gl = false; } }
void n9_glswap(int s, int w, int h) { if (win && win->gl) gls(s, w, h, NULL); }
bool SDL_InitSubSystem(SDL_InitFlags f) { return true; }
void SDL_QuitSubSystem(SDL_InitFlags f) {}
const char *SDL_GetCurrentVideoDriver(void) { return "neo9"; }
SDL_Window *SDL_CreateWindow(const char *t, int w, int h, SDL_WindowFlags f) {
    if (win) { n9_err("only one window can be open"); return NULL; }
    SDL_Window *s = calloc(1, sizeof *s); snprintf(s->title, sizeof s->title, "%s", t && *t ? t : "Goose"); s->w.ver = 2; s->w.w = w; s->w.h = h; s->w.mode = 1; s->w.keepopen = 1; s->w.title = s->title; s->w.mx = s->w.my = -1; s->w.ready = 1;
    if (F_Win(&s->w) < 0) { free(s); n9_err("cannot open a window"); return NULL; }
    s->flags = (f & (SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY)) | SDL_WINDOW_INPUT_FOCUS; if (f & SDL_WINDOW_RESIZABLE) F_WinCtl(&s->w, WC_RESIZABLE, 1); win = s; if (f & SDL_WINDOW_FULLSCREEN) SDL_SetWindowFullscreen(s, true); return s;
}
void SDL_DestroyWindow(SDL_Window *w) { if (!w) return; n9_glclose(); F_WinCtl(&w->w, WC_CLOSE, 0); win = NULL; rel = false; free(w); }
bool SDL_SetWindowTitle(SDL_Window *w, const char *t) { snprintf(w->title, sizeof w->title, "%s", t); return F_WinCtl(&w->w, WC_TITLE, 0) >= 0; }
bool SDL_GetWindowSize(SDL_Window *w, int *x, int *y) { if (x) *x = w->w.w; if (y) *y = w->w.h; return true; }
bool SDL_GetWindowSizeInPixels(SDL_Window *w, int *x, int *y) { return SDL_GetWindowSize(w, x, y); }
bool SDL_GetWindowPosition(SDL_Window *w, int *x, int *y) { if (x) *x = 0; if (y) *y = 0; return true; }
float SDL_GetWindowPixelDensity(SDL_Window *w) { return 1; }
float SDL_GetWindowDisplayScale(SDL_Window *w) { return 1; }
SDL_WindowFlags SDL_GetWindowFlags(SDL_Window *w) { return w->flags; }
SDL_WindowID SDL_GetWindowID(SDL_Window *w) { return 1; }
SDL_PropertiesID SDL_GetWindowProperties(SDL_Window *w) { return 1; }
bool SDL_SetWindowFullscreenMode(SDL_Window *w, const SDL_DisplayMode *m) { return true; }
bool SDL_SetWindowFullscreen(SDL_Window *w, bool on) { F_WinCtl(&w->w, WC_FULL, on); if (on) w->flags |= SDL_WINDOW_FULLSCREEN; else w->flags &= ~SDL_WINDOW_FULLSCREEN; return true; }
bool SDL_SetWindowRelativeMouseMode(SDL_Window *w, bool on) { if (rel != on) F_WinCtl(&w->w, WC_LOCK, on); rel = on; return true; }
SDL_Window *SDL_GetMouseFocus(void) { return win; }
SDL_MouseButtonFlags SDL_GetGlobalMouseState(float *x, float *y) { if (x) *x = win ? win->w.mx : 0; if (y) *y = win ? win->w.my : 0; return 0; }
bool SDL_StartTextInput(SDL_Window *w) { texton = true; F_WinCtl(&w->w, WC_TEXT, 1); return true; }
bool SDL_StopTextInput(SDL_Window *w) { texton = false; return true; }
/* マウスの形。番号は neo9 の窓 (WC_CURSOR) のもの */
struct SDL_Cursor { int n; }; static SDL_Cursor arrow = { 1 }, *cursor = &arrow; static bool curon = true;
static bool cur(void) { if (win) F_WinCtl(&win->w, WC_CURSOR, curon ? cursor->n : 0); return true; }
SDL_Cursor *SDL_CreateSystemCursor(SDL_SystemCursor id) { static const char R[] = { 5, 8, 6, 7, 5, 8, 6, 7 }; SDL_Cursor *c = malloc(sizeof *c); c->n = (id >= SDL_SYSTEM_CURSOR_NW_RESIZE ? R[(id - SDL_SYSTEM_CURSOR_NW_RESIZE) & 7] : id) + 1; return c; }
void SDL_DestroyCursor(SDL_Cursor *c) { if (!c) return; if (cursor == c) cursor = &arrow; if (c != &arrow) free(c); }
SDL_Cursor *SDL_GetDefaultCursor(void) { return &arrow; }
bool SDL_SetCursor(SDL_Cursor *c) { cursor = c ? c : &arrow; return cur(); }
bool SDL_ShowCursor(void) { curon = true; return cur(); }
bool SDL_HideCursor(void) { curon = false; return cur(); }
static char *clip; bool SDL_SetClipboardText(const char *s) { free(clip); clip = strdup(s); F_WinCtl((void *)s, WC_CLIP, strlen(s)); return true; }
char *SDL_GetClipboardText(void) { return strdup(clip ? clip : ""); }

/* ----- キーの番号 ----- 日本語キーボードなどの違いは、実際に打たれた文字から覚える */
static SDL_Keycode map[SDL_SCANCODE_COUNT];
SDL_Keycode SDL_GetKeyFromScancode(SDL_Scancode s, SDL_Keymod m, bool e) {
    static const struct { Uint8 s; char c[12]; } T[] = { { SDL_SCANCODE_1, "1234567890" }, { SDL_SCANCODE_RETURN, "\r\x1b\b\t -=[]\\" }, { SDL_SCANCODE_SEMICOLON, ";'`,./" } };
    if (s <= 0 || s >= SDL_SCANCODE_COUNT) return 0; if (map[s]) return map[s];
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) return 'a' + s - SDL_SCANCODE_A; if (s == SDL_SCANCODE_DELETE) return SDLK_DELETE;
    for (int i = 0; i < 3; i++) if (s >= T[i].s && s < T[i].s + (int)strlen(T[i].c)) return (Uint8)T[i].c[s - T[i].s];
    return SDL_SCANCODE_TO_KEYCODE(s);
}
const char *SDL_GetScancodeName(SDL_Scancode s) { return s > 0 && s < SDL_SCANCODE_COUNT && SDL_scancode_names[s] ? SDL_scancode_names[s] : ""; }
SDL_Scancode SDL_GetScancodeFromName(const char *n) { if (n && *n) for (int i = 0; i < SDL_SCANCODE_COUNT; i++) if (SDL_scancode_names[i] && !strcasecmp(n, SDL_scancode_names[i])) return i; return 0; }

/* ----- できごと ----- */
#define QN 1024
static SDL_Event q[QN]; static unsigned qh, qt;
bool SDL_PushEvent(SDL_Event *e) { if (qh - qt >= QN) return false; q[qh++ % QN] = *e; return true; }
Uint32 SDL_RegisterEvents(int n) { static Uint32 k = SDL_EVENT_USER; Uint32 r = k; k += n; return r; }
void SDL_FlushEvent(Uint32 t) { n9_pump(); unsigned w = qt; for (unsigned r = qt; r != qh; r++) if (q[r % QN].type != t) q[w++ % QN] = q[r % QN]; qh = w; }
static SDL_Event *ev(Uint32 t) { static SDL_Event no; SDL_Event *e = qh - qt < QN ? &q[qh++ % QN] : &no; memset(e, 0, sizeof *e); e->type = t; e->common.timestamp = SDL_GetTicksNS(); if (t >= SDL_EVENT_WINDOW_FIRST && t < SDL_EVENT_USER) e->window.windowID = 1; return e; }
static void text(int c) {
    static char b[64][8]; static int at; if (!texton || c < 32 || c == 127) return;
    char *s = b[at++ & 63], *p = s; if (c < 0x80) *p++ = c; else if (c < 0x800) { *p++ = 0xc0 | c >> 6; *p++ = 0x80 | (c & 63); } else { if (c < 0x10000) *p++ = 0xe0 | c >> 12; else { *p++ = 0xf0 | c >> 18; *p++ = 0x80 | (c >> 12 & 63); } *p++ = 0x80 | (c >> 6 & 63); *p++ = 0x80 | (c & 63); } *p = 0; ev(SDL_EVENT_TEXT_INPUT)->text.text = s;
}
static void move(int x, int y, int dx, int dy) { SDL_Event *e = ev(SDL_EVENT_MOUSE_MOTION); e->motion.x = x; e->motion.y = y; e->motion.xrel = dx; e->motion.yrel = dy; }
static void button(bool d, int b) {
    static int clicks, lb, lx, ly; static double lt; double t = F_Tick();
    if (d) { clicks = b == lb && t - lt < 500 && abs(mx - lx) < 5 && abs(my - ly) < 5 ? clicks + 1 : 1; lb = b; lt = t; lx = mx; ly = my; }
    SDL_Event *e = ev(d ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP); e->button.button = b; e->button.down = d; e->button.clicks = clicks < 255 ? clicks : 255; e->button.x = mx; e->button.y = my;
}
static void size(int w, int h) { if (w < 1 || h < 1 || (w == win->w.w && h == win->w.h)) return; win->w.w = w; win->w.h = h; F_WinCtl(&win->w, WC_SIZE, 0); for (int i = 0; i < 2; i++) { SDL_Event *e = ev(i ? SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED : SDL_EVENT_WINDOW_RESIZED); e->window.data1 = w; e->window.data2 = h; } }
bool SDL_MaximizeWindow(SDL_Window *w) { int s = F_WinCtl(0, WC_SCREEN, 0); if (s > 0) size((s & 65535) - 40, (s >> 16) - 120); return true; }
static void pads(void);
void n9_pump(void) {
    F_ID(); n9_audio(); pads(); if (!win) return;
    while (win && __atomic_load_n(&win->w.head, __ATOMIC_SEQ_CST) != win->w.tail) {
        N9Event e = win->w.ev[win->w.tail & 255]; __atomic_store_n(&win->w.tail, win->w.tail + 1, __ATOMIC_SEQ_CST); int s = e.c >> 8 & 511;
        switch (e.type) {
            case 1: { int c = e.b >= 'A' && e.b <= 'Z' ? e.b + 32 : e.b; const bool *k = 0; (void)k;
                static bool sh; if (s == SDL_SCANCODE_LSHIFT || s == SDL_SCANCODE_RSHIFT) sh = true; sh = sh && (win->w.keys[0] >> 16 & 1);       /* 16 は Shift */
                if (c > 32 && c < 127 && s && !sh && s < SDL_SCANCODE_KP_DIVIDE) map[s] = c;
                if (s) { SDL_Event *v = ev(SDL_EVENT_KEY_DOWN); v->key.scancode = s; v->key.key = SDL_GetKeyFromScancode(s, 0, false); v->key.down = true; v->key.repeat = e.c & 1; } text(e.b); break; }
            case 2: if (s) { SDL_Event *v = ev(SDL_EVENT_KEY_UP); v->key.scancode = s; v->key.key = SDL_GetKeyFromScancode(s, 0, false); } break;
            case 3: text(e.b); break;
            case 4: case 5: case 6: if (!rel && (e.a != mx || e.b != my)) { move(e.a, e.b, e.a - mx, e.b - my); mx = e.a; my = e.b; } if (e.type > 4) { if (e.c & 1) button(e.type == 5, SDL_BUTTON_LEFT); if (e.c & 2) button(e.type == 5, SDL_BUTTON_RIGHT); if (e.c & 4) button(e.type == 5, SDL_BUTTON_MIDDLE); } break;
            case 7: { SDL_Event *v = ev(SDL_EVENT_MOUSE_WHEEL); v->wheel.y = -e.c; v->wheel.mouse_x = mx; v->wheel.mouse_y = my; break; }
            case 8: ev(SDL_EVENT_WINDOW_CLOSE_REQUESTED); break;
            case 9: size(e.a, e.b); break;
            case 10: if (rel) move(mx, my, e.a, e.b); break;
            case 11: if (e.a) win->flags |= SDL_WINDOW_INPUT_FOCUS; else win->flags &= ~SDL_WINDOW_INPUT_FOCUS; ev(e.a ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST); break;
            case 12: win->flags &= ~SDL_WINDOW_FULLSCREEN; ev(SDL_EVENT_WINDOW_LEAVE_FULLSCREEN); break;
        }
    }
}
bool SDL_PollEvent(SDL_Event *e) { if (qh == qt) n9_pump(); if (qh == qt) return false; if (e) *e = q[qt++ % QN]; return true; }
bool SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms) { double end = F_Tick() + ms; for (;;) { n9_pump(); if (qh != qt) return e ? SDL_PollEvent(e) : true; double l = end - F_Tick(); if (ms >= 0 && l <= 0) return false; if (win) waiton(&win->w.head, win->w.tail, l > 15 || ms < 0 ? 15000000 : (long long)(l * 1e6)); else F_Sleep(10); } }

/* ----- ゲームパッド ----- */
struct SDL_Gamepad { int i; }; static struct { int on, btn, ax[6]; } pd[4]; static SDL_Gamepad gp[4] = { { 0 }, { 1 }, { 2 }, { 3 } }; static int was[4], held[4];
static void pads(void) {
    static bool reg; if (!win) { reg = false; return; } if (!reg) { reg = true; F_WinCtl(pd, WC_PAD, 0); }
    static const Uint8 M[17] = { SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 255, 255, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_GUIDE };
    for (int i = 0; i < 4; i++) {
        int o = pd[i].on != 0, b = pd[i].btn; if (o != was[i]) { was[i] = o; held[i] = 0; ev(o ? SDL_EVENT_GAMEPAD_ADDED : SDL_EVENT_GAMEPAD_REMOVED)->gdevice.which = i + 1; } if (!o) continue;
        for (int k = 0; k < 17; k++) if ((b ^ held[i]) >> k & 1 && M[k] != 255) { SDL_Event *e = ev(b >> k & 1 ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP); e->gbutton.which = i + 1; e->gbutton.button = M[k]; e->gbutton.down = b >> k & 1; } held[i] = b;
    }
}
void SDL_UpdateJoysticks(void) { pads(); }
SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID id) { return id >= 1 && id <= 4 ? gp + id - 1 : NULL; }
void SDL_CloseGamepad(SDL_Gamepad *g) {}
Sint16 SDL_GetGamepadAxis(SDL_Gamepad *g, SDL_GamepadAxis a) { return pd[g->i].ax[a]; }
SDL_GamepadType SDL_GetGamepadType(SDL_Gamepad *g) { return SDL_GAMEPAD_TYPE_STANDARD; }
bool SDL_RumbleGamepad(SDL_Gamepad *g, Uint16 l, Uint16 h, Uint32 ms) { return false; }

/* ----- 音 ----- 輪に波形を入れておくと、音のスレッドが読んで鳴らす。足りなくなる前に、できごとを見るとき・絵を出すとき・待つときに足す */
#define CAP 32768
struct SDL_AudioStream { int rate, ch, cap; float *buf; int rd, wr; int busy, src; bool on; SDL_AudioStreamCallback cb; void *u; float *fifo; int n, room; double at; SDL_AudioStream *next; };
static SDL_AudioStream *list;
static int queued(SDL_AudioStream *h) { return (int)((unsigned)h->wr - (unsigned)__atomic_load_n(&h->rd, __ATOMIC_SEQ_CST)); }
void n9_audio(void) {
    for (SDL_AudioStream *h = list; h; h = h->next) {
        if (h->busy) continue; h->busy = 1;
        while (queued(h) < h->rate / 16) {
            enum { N = 512 }; double st = (double)h->src / h->rate; int need = (int)(h->at + N * st) + 2; unsigned w = h->wr;
            if (h->on && h->n < need && h->cb) h->cb(h->u, h, (need - h->n) * 8, need * 8);
            for (int i = 0; i < N; i++, w++) { double x = h->at + i * st; int k = (int)x; float f = x - k, l = 0, r = 0; if (h->on && k + 1 < h->n) { float *s = h->fifo + k * 2; l = s[0] + (s[2] - s[0]) * f; r = s[1] + (s[3] - s[1]) * f; } h->buf[(w & (CAP - 1)) * 2] = l; h->buf[(w & (CAP - 1)) * 2 + 1] = r; }
            if (h->on) { h->at += N * st; int k = (int)h->at; if (k > h->n) k = h->n; memmove(h->fifo, h->fifo + k * 2, (h->n - k) * 8); h->n -= k; h->at -= (int)h->at; }
            __atomic_store_n(&h->wr, (int)w, __ATOMIC_SEQ_CST);
        }
        h->busy = 0;
    }
}
SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID d, const SDL_AudioSpec *s, SDL_AudioStreamCallback cb, void *u) {
    if (s->format != SDL_AUDIO_F32 || s->channels != 2) { n9_err("only stereo float audio"); return NULL; }
    SDL_AudioStream *h = calloc(1, sizeof *h); h->ch = 2; h->cap = CAP; h->buf = calloc(CAP * 2, 4); h->src = s->freq; h->cb = cb; h->u = u; int r = F_Audio(h); if (r <= 0) { free(h->buf); free(h); n9_err("no audio"); return NULL; } h->rate = r; h->next = list; list = h; return h;
}
void SDL_DestroyAudioStream(SDL_AudioStream *h) { for (SDL_AudioStream **p = &list; *p; p = &(*p)->next) if (*p == h) { *p = h->next; break; } h->ch = -1; F_Audio(h); free(h->fifo); free(h->buf); free(h); }
bool SDL_ResumeAudioStreamDevice(SDL_AudioStream *h) { h->on = true; n9_audio(); return true; }
SDL_AudioDeviceID SDL_GetAudioStreamDevice(SDL_AudioStream *h) { return 1; }
bool SDL_GetAudioDeviceFormat(SDL_AudioDeviceID d, SDL_AudioSpec *s, int *n) { if (!list) return false; *s = (SDL_AudioSpec){ SDL_AUDIO_F32, 2, list->rate }; if (n) *n = list->rate / 16; return true; }
int SDL_GetAudioStreamQueued(SDL_AudioStream *h) { return h->n * 8; }
bool SDL_LockAudioStream(SDL_AudioStream *h) { h->busy += 2; return true; }
bool SDL_UnlockAudioStream(SDL_AudioStream *h) { h->busy -= 2; return true; }
bool SDL_PutAudioStreamData(SDL_AudioStream *h, const void *p, int n) { int k = n / 8; if (h->n + k > h->room) h->fifo = realloc(h->fifo, (h->room = h->n + k + 2048) * 8); memcpy(h->fifo + h->n * 2, p, k * 8); h->n += k; return true; }
/* プログラムが眠っている間も、音を足し続ける */
int __real_nanosleep(const struct timespec *t, struct timespec *r);
int __wrap_nanosleep(const struct timespec *t, struct timespec *r) { if (!list) return __real_nanosleep(t, r); double end = F_Tick() + t->tv_sec * 1e3 + t->tv_nsec / 1e6, l; while ((l = end - F_Tick()) > 0) { n9_audio(); F_Sleep(l > 10 ? 10 : l); } n9_audio(); return 0; }

/* ----- 絵のファイル ----- 読むのはブラウザー、書くのは自作の PNG */
SDL_Surface *SDL_CreateSurfaceFrom(int w, int h, SDL_PixelFormat f, void *p, int pitch) { SDL_Surface *s = calloc(1, sizeof *s); s->w = w; s->h = h; s->format = f; s->pixels = p; s->pitch = pitch; s->refcount = 1; return s; }
void SDL_DestroySurface(SDL_Surface *s) { if (!s) return; if (s->refcount == 2) free(s->pixels); free(s); }
static SDL_Surface *load(const char *f) {
    FILE *i = fopen(f, "rb"); if (!i) { n9_err("cannot open the file"); return NULL; } fseek(i, 0, SEEK_END); long n = ftell(i); rewind(i); Uint8 *b = malloc(n + 1); n = fread(b, 1, n, i); fclose(i);
    int wh[2] = { 0, 0 }, r = F_Decode(b, n, wh); free(b); if (r < 0) { n9_err("cannot decode the picture"); return NULL; } void *p = malloc((size_t)wh[0] * wh[1] * 4); F_Decoded(p); SDL_Surface *s = SDL_CreateSurfaceFrom(wh[0], wh[1], SDL_PIXELFORMAT_RGBA32, p, wh[0] * 4); s->refcount = 2; return s;
}
SDL_Surface *SDL_LoadPNG(const char *f) { return load(f); }
SDL_Surface *SDL_LoadBMP(const char *f) { return load(f); }
SDL_Surface *SDL_ConvertSurface(SDL_Surface *s, SDL_PixelFormat f) { size_t n = (size_t)s->pitch * s->h; void *p = malloc(n); memcpy(p, s->pixels, n); SDL_Surface *d = SDL_CreateSurfaceFrom(s->w, s->h, s->format, p, s->pitch); d->refcount = 2; return d; }
/* 小さな PNG の書き手: 決まった符号と、3 バイト以上の繰り返しの置きかえだけ */
typedef struct { Uint8 *b; size_t n, cap; Uint32 v; int k; } Bits;
static void byte(Bits *o, int c) { if (o->n == o->cap) o->b = realloc(o->b, o->cap = o->cap * 2 + 65536); o->b[o->n++] = c; }
static void bits(Bits *o, Uint32 v, int n) { o->v |= v << o->k; o->k += n; while (o->k >= 8) { byte(o, o->v & 255); o->v >>= 8; o->k -= 8; } }
static void code(Bits *o, Uint32 v, int n) { Uint32 r = 0; for (int i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i); bits(o, r, n); }
static void sym(Bits *o, int s) { if (s < 144) code(o, 48 + s, 8); else if (s < 256) code(o, 400 + s - 144, 9); else if (s < 280) code(o, s - 256, 7); else code(o, 192 + s - 280, 8); }
static void match(Bits *o, int len, int dist) { int c = 257, b = 3, x = 0; for (; c < 284; c++) { x = c < 265 ? 0 : (c - 261) / 4; if (len < b + (1 << x)) break; b += 1 << x; } if (len == 258) c = 285, x = 0, b = 258; sym(o, c); bits(o, len - b, x); b = 1; for (c = 0; c < 30; c++) { x = c < 4 ? 0 : c / 2 - 1; if (dist < b + (1 << x)) break; b += 1 << x; } code(o, c, 5); bits(o, dist - b, x); }
static Uint32 crc(const Uint8 *p, size_t n) { static Uint32 T[256]; if (!T[1]) for (int i = 0; i < 256; i++) { Uint32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xedb88320 : c >> 1; T[i] = c; } Uint32 c = ~0u; while (n--) c = c >> 8 ^ T[(c ^ *p++) & 255]; return ~c; }
static void chunk(FILE *f, const char *t, const Uint8 *d, Uint32 n) { Uint8 *b = malloc(n + 12), l[4] = { n >> 24, n >> 16, n >> 8, n }; memcpy(b, l, 4); memcpy(b + 4, t, 4); if (n) memcpy(b + 8, d, n); Uint32 c = crc(b + 4, n + 4); Uint8 e[4] = { c >> 24, c >> 16, c >> 8, c }; memcpy(b + 8 + n, e, 4); fwrite(b, 1, n + 12, f); free(b); }
bool SDL_SavePNG(SDL_Surface *s, const char *path) {
    FILE *f = fopen(path, "wb"); if (!f) return n9_err("cannot write %s", path);
    size_t row = (size_t)s->w * 4 + 1, n = row * s->h; Uint8 *r = malloc(n + 4); bool bgr = s->format == SDL_PIXELFORMAT_BGRA32;
    for (int y = 0; y < s->h; y++) { Uint8 *o = r + row * y; const Uint8 *a = (Uint8 *)s->pixels + (size_t)s->pitch * y, *b = y ? a - s->pitch : NULL; *o++ = 2; for (int x = 0; x < s->w * 4; x++) { int k = bgr && x % 4 != 3 ? (x & ~3) + 2 - x % 4 : x; *o++ = a[k] - (b ? b[k] : 0); } }
    Bits o = { 0 }; byte(&o, 0x78); byte(&o, 1); bits(&o, 3, 3); int *h = malloc(sizeof(int) << 15); for (int i = 0; i < 1 << 15; i++) h[i] = -40000;
    for (size_t i = 0; i < n;) { int len = 0, d = 0; if (i + 4 <= n) { Uint32 v; memcpy(&v, r + i, 4); int k = v * 2654435761u >> 17, c = h[k]; h[k] = i; d = (int)i - c; if (d <= 32768) while (len < 258 && i + len < n && r[c + len] == r[i + len]) len++; } if (len >= 4) { match(&o, len, d); i += len; } else sym(&o, r[i++]); }
    sym(&o, 256); if (o.k) bits(&o, 0, 8 - o.k); Uint32 A = 1, B = 0; for (size_t i = 0; i < n; i++) { A = (A + r[i]) % 65521; B = (B + A) % 65521; } byte(&o, B >> 8); byte(&o, B); byte(&o, A >> 8); byte(&o, A);
    Uint8 hd[13] = { s->w >> 24, s->w >> 16, s->w >> 8, s->w, s->h >> 24, s->h >> 16, s->h >> 8, s->h, 8, 6 }; fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); chunk(f, "IHDR", hd, 13); chunk(f, "IDAT", o.b, o.n); chunk(f, "IEND", NULL, 0); bool ok = !ferror(f); ok = !fclose(f) && ok; free(h); free(o.b); free(r); return ok || n9_err("cannot write %s", path);
}
