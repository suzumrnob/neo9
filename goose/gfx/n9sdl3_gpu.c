/* SDL_GPU を OpenGL ES 3.0 (WebGL2) の上に作る。シェーダーは goose が埋め込んだ GLSL ES 3.00 (goose/patch.mjs) を使う。
   SDL_GPU は「絵の 0 行目が上」。シェーダーの終わりで上下を返しているので、メモリーの並びは SDL_GPU と同じになり、窓に出すときだけ上下を返す */
#include "gl_names.h"
#include "n9sdl3.h"
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <stdio.h>

/* ----- 絵の形式 ----- */
enum { NORM, FLT, UINT_, DEPTH_, COMP };
typedef struct { GLenum in, f, t; Uint8 size, kind, ch, bw, bh; } Fmt;
static const Fmt *fmt(SDL_GPUTextureFormat f) {
#define C(s, a, b, c, n, k, ch) case SDL_GPU_TEXTUREFORMAT_##s: { static const Fmt x = { a, b, c, n, k, ch, 1, 1 }; return &x; }
#define Z(s, a, n, w, h) case SDL_GPU_TEXTUREFORMAT_##s: { static const Fmt x = { a, 0, 0, n, COMP, 4, w, h }; return &x; }
    switch (f) {
        C(R8_UNORM, GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1, NORM, 1) C(R8G8_UNORM, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, 2, NORM, 2)
        C(R8G8B8A8_UNORM, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, NORM, 4) C(R8G8B8A8_UNORM_SRGB, GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, NORM, 4)
        C(R10G10B10A2_UNORM, GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, 4, NORM, 4)
        C(R16_FLOAT, GL_R16F, GL_RED, GL_HALF_FLOAT, 2, FLT, 1) C(R16G16_FLOAT, GL_RG16F, GL_RG, GL_HALF_FLOAT, 4, FLT, 2) C(R16G16B16A16_FLOAT, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, 8, FLT, 4)
        C(R32_FLOAT, GL_R32F, GL_RED, GL_FLOAT, 4, FLT, 1) C(R32G32_FLOAT, GL_RG32F, GL_RG, GL_FLOAT, 8, FLT, 2) C(R32G32B32A32_FLOAT, GL_RGBA32F, GL_RGBA, GL_FLOAT, 16, FLT, 4)
        C(R11G11B10_UFLOAT, GL_R11F_G11F_B10F, GL_RGB, GL_UNSIGNED_INT_10F_11F_11F_REV, 4, FLT, 3)
        C(R32_UINT, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, 4, UINT_, 1) C(R8G8B8A8_UINT, GL_RGBA8UI, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, 4, UINT_, 4)
        C(D16_UNORM, GL_DEPTH_COMPONENT16, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, 2, DEPTH_, 1) C(D24_UNORM, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 4, DEPTH_, 1)
        C(D32_FLOAT, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, 4, DEPTH_, 1) C(D24_UNORM_S8_UINT, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 4, DEPTH_, 2)
        Z(BC1_RGBA_UNORM, 0x83f1, 8, 4, 4) Z(BC3_RGBA_UNORM, 0x83f3, 16, 4, 4) Z(BC7_RGBA_UNORM, 0x8e8c, 16, 4, 4)
        Z(ASTC_4x4_UNORM, 0x93b0, 16, 4, 4) Z(ASTC_5x5_UNORM, 0x93b2, 16, 5, 5) Z(ASTC_6x6_UNORM, 0x93b4, 16, 6, 6) Z(ASTC_8x8_UNORM, 0x93b7, 16, 8, 8)
        default: return NULL;
    }
}
Uint32 SDL_CalculateGPUTextureFormatSize(SDL_GPUTextureFormat f, Uint32 w, Uint32 h, Uint32 d) {
    const Fmt *x = fmt(f);
    return x ? (w + x->bw - 1) / x->bw * ((h + x->bh - 1) / x->bh) * d * x->size : 0;
}

/* ----- 物 ----- */
struct SDL_GPUBuffer { GLuint b; Uint32 size, room; bool index, zero, stale; GLuint mir; };
struct SDL_GPUTransferBuffer { Uint32 size; Uint8 p[]; };
struct SDL_GPUTexture { GLuint t; GLenum target; const Fmt *f; SDL_GPUTextureFormat format; SDL_GPUTextureType type; int w, h, d, mips, samples; bool rb, swap; };
struct SDL_GPUSampler { GLuint s, flat; bool linear, cmp; };
struct SDL_GPUShader { GLuint s; int stage, ns, nb, nu; char *names; };
typedef struct Prog { struct Prog *next; SDL_GPUShader *v, *f; GLuint p; signed char tu[2][16], bu[2][4]; } Prog;
struct SDL_GPUGraphicsPipeline { Prog *p; GLenum prim; bool cull, cw, bias, dt, dw, blend, st; GLenum face, dcmp, bf[4], be[2]; float bc, bs, clamp; Uint8 mask; SDL_GPUVertexAttribute a[16]; int na; SDL_GPUVertexBufferDescription vb[4]; int nvb; SDL_GPUStencilOpState sf, sb; Uint8 cm, wm; };
struct SDL_GPUDevice { int x; };
struct SDL_GPUFence { int x; };
struct SDL_GPUCommandBuffer { bool swap; };
struct SDL_GPURenderPass { int x; };
struct SDL_GPUCopyPass { int x; };
struct SDL_GPUComputePass { int x; };
static SDL_GPUDevice dev; static SDL_GPUFence fence; static SDL_GPURenderPass rpass; static SDL_GPUCopyPass cpass;
static SDL_GPUTexture back = { .swap = true, .samples = 1 };
static Prog *progs; static const char *ext; static int vsync = 1;

/* ----- 今の状態 ----- */
#define UNITS 24
static struct { SDL_GPUTexture *t; SDL_GPUSampler *s; } want[2][16]; static SDL_GPUBuffer *wantb[2][4];
static GLuint ut[UNITS], us[UNITS]; static int unit;
static struct { Uint8 *d; int n, cap; bool dirty; } uni[2][4];
static SDL_GPUGraphicsPipeline *pipe_, *applied; static GLuint prog;
static struct { SDL_GPUBuffer *b; Uint32 off; } vb[4]; static SDL_GPUBuffer *ib; static Uint32 iboff; static bool ib32, vdirty; static int voff, ioff; static unsigned enabled;
static SDL_GPUColorTargetInfo ct[4]; static int nct;
#define UBO (1 << 20)
static GLuint ubo[3]; static int ubi, ubat;
static void on(GLenum c, bool v) { if (v) glEnable(c); else glDisable(c); }
static void reset(void) {
    memset(want, 0, sizeof want); memset(wantb, 0, sizeof wantb); memset(ut, 0, sizeof ut); memset(us, 0, sizeof us); memset(vb, 0, sizeof vb); memset(ubo, 0, sizeof ubo);
    for (int i = 0; i < 8; i++) uni[i >> 2][i & 3].n = 0;
    unit = -1; pipe_ = applied = NULL; prog = 0; ib = NULL; vdirty = true; enabled = 0; ubi = ubat = 0; ext = NULL;
}
/* 窓がまだなければ (窓なしで描くプログラム)、小さな窓を 1 つ開いて描く場所にする */
static bool ready(void) {
    static SDL_Window *own; SDL_Window *w = n9_window();
    if (!w) { if (!own) own = SDL_CreateWindow("goose (offscreen)", 160, 40, 0); w = own; }
    if (!w) return false;
    if (w->gl) return true;
    if (!n9_glopen(w)) return false;
    reset(); ext = (const char *)glGetString(GL_EXTENSIONS); if (!ext) ext = "";
    glGenBuffers(3, ubo); for (int i = 0; i < 3; i++) { glBindBuffer(GL_UNIFORM_BUFFER, ubo[i]); glBufferData(GL_UNIFORM_BUFFER, UBO, NULL, GL_DYNAMIC_DRAW); }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glPixelStorei(GL_PACK_ALIGNMENT, 1); glEnable(GL_SCISSOR_TEST);
    return true;
}
static void act(int u) { if (unit != u) glActiveTexture(GL_TEXTURE0 + (unit = u)); }
static void tmp(SDL_GPUTexture *t) { act(UNITS); glBindTexture(t->target, t->t); }

/* ----- 装置 ----- */
SDL_GPUDevice *SDL_CreateGPUDeviceWithProperties(SDL_PropertiesID p) { return &dev; }
SDL_GPUShaderFormat SDL_GetGPUShaderFormats(SDL_GPUDevice *d) { return SDL_GPU_SHADERFORMAT_MSL; }   /* この欄に GLSL ES が入っている */
const char *SDL_GetGPUDeviceDriver(SDL_GPUDevice *d) { return "webgl2"; }
bool SDL_ClaimWindowForGPUDevice(SDL_GPUDevice *d, SDL_Window *w) { return ready(); }
void SDL_ReleaseWindowFromGPUDevice(SDL_GPUDevice *d, SDL_Window *w) {}
bool SDL_WindowSupportsGPUPresentMode(SDL_GPUDevice *d, SDL_Window *w, SDL_GPUPresentMode m) { return m != SDL_GPU_PRESENTMODE_MAILBOX; }
bool SDL_SetGPUSwapchainParameters(SDL_GPUDevice *d, SDL_Window *w, SDL_GPUSwapchainComposition c, SDL_GPUPresentMode m) { vsync = m == SDL_GPU_PRESENTMODE_VSYNC; return true; }
bool SDL_GPUTextureSupportsFormat(SDL_GPUDevice *d, SDL_GPUTextureFormat f, SDL_GPUTextureType type, SDL_GPUTextureUsageFlags u) {
    const Fmt *x = fmt(f);
    if (!x || !ready() || type == SDL_GPU_TEXTURETYPE_CUBE_ARRAY || (u & ~7u)) return false;      /* 計算用の絵は WebGL2 にない */
    if (x->kind == COMP) return u == SDL_GPU_TEXTUREUSAGE_SAMPLER && strstr(ext, x->in < 0x8400 ? "texture_compression_s3tc" : x->in < 0x9000 ? "texture_compression_bptc" : "texture_compression_astc");
    if (x->kind == FLT && (u & SDL_GPU_TEXTUREUSAGE_COLOR_TARGET)) return strstr(ext, "EXT_color_buffer_float") != NULL;
    if (x->kind == DEPTH_) return type != SDL_GPU_TEXTURETYPE_3D;
    return true;
}
static void fbo_drop(SDL_GPUTexture *t);
void SDL_DestroyGPUDevice(SDL_GPUDevice *d) {
    fbo_drop(NULL);
    for (Prog *p = progs, *n; p; p = n) { n = p->next; free(p); }
    progs = NULL; n9_glclose();
}

/* ----- バッファー ----- */
static GLenum btarget(SDL_GPUBuffer *b) { return b->index ? GL_ELEMENT_ARRAY_BUFFER : GL_COPY_WRITE_BUFFER; }
SDL_GPUBuffer *SDL_CreateGPUBuffer(SDL_GPUDevice *d, const SDL_GPUBufferCreateInfo *ci) {
    if (!ready()) return NULL;
    SDL_GPUBuffer *b = calloc(1, sizeof *b); b->size = ci->size; b->room = (ci->size + 15) & ~15u; b->index = (ci->usage & SDL_GPU_BUFFERUSAGE_INDEX) != 0; b->zero = b->stale = true;
    glGenBuffers(1, &b->b); glBindBuffer(btarget(b), b->b); glBufferData(btarget(b), b->room, NULL, GL_DYNAMIC_DRAW); if (b->index) vdirty = true;
    return b;
}
void SDL_ReleaseGPUBuffer(SDL_GPUDevice *d, SDL_GPUBuffer *b) {
    if (!b) return;
    glDeleteBuffers(1, &b->b); if (b->mir) { for (int i = 0; i < UNITS; i++) if (ut[i] == b->mir) ut[i] = 0; glDeleteTextures(1, &b->mir); }
    for (int i = 0; i < 4; i++) { if (vb[i].b == b) vb[i].b = NULL; for (int s = 0; s < 2; s++) if (wantb[s][i] == b) wantb[s][i] = NULL; }
    if (ib == b) ib = NULL; vdirty = true; free(b);
}
static bool zeros(const Uint8 *p, Uint32 n) { while (n >= 8 && !*(const Uint64 *)p) { p += 8; n -= 8; } while (n && !*p) { p++; n--; } return !n; }
static void bput(SDL_GPUBuffer *b, Uint32 off, const void *p, Uint32 n, bool fresh) {
    if (b->zero && zeros(p, n)) return;                       /* 作ったときに 0 で埋まっている */
    b->zero = false; b->stale = true; GLenum t = btarget(b); glBindBuffer(t, b->b); if (b->index) vdirty = true;
    if (fresh && !off && n == b->size) glBufferData(t, b->room, NULL, GL_DYNAMIC_DRAW);
    glBufferSubData(t, off, n, p);
}
static void *bget(SDL_GPUBuffer *b, Uint32 off, Uint32 n) { GLenum t = b->index ? GL_ELEMENT_ARRAY_BUFFER : GL_COPY_READ_BUFFER; glBindBuffer(t, b->b); if (b->index) vdirty = true; void *p = glMapBufferRange(t, off, n, GL_MAP_READ_BIT), *r = malloc(n + 1); if (p) memcpy(r, p, n); else memset(r, 0, n); glUnmapBuffer(t); return r; }
SDL_GPUTransferBuffer *SDL_CreateGPUTransferBuffer(SDL_GPUDevice *d, const SDL_GPUTransferBufferCreateInfo *ci) { SDL_GPUTransferBuffer *t = malloc(sizeof *t + ci->size + 16); if (!t) { n9_err("out of memory"); return NULL; } t->size = ci->size; return t; }
void SDL_ReleaseGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t) { free(t); }
void *SDL_MapGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t, bool cycle) { return t->p; }
void SDL_UnmapGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t) {}
void SDL_UploadToGPUBuffer(SDL_GPUCopyPass *c, const SDL_GPUTransferBufferLocation *s, const SDL_GPUBufferRegion *r, bool cycle) { bput(r->buffer, r->offset, s->transfer_buffer->p + s->offset, r->size, cycle); }
void SDL_DownloadFromGPUBuffer(SDL_GPUCopyPass *c, const SDL_GPUBufferRegion *r, const SDL_GPUTransferBufferLocation *t) { void *p = bget(r->buffer, r->offset, r->size); memcpy(t->transfer_buffer->p + t->offset, p, r->size); free(p); }
void SDL_CopyGPUBufferToBuffer(SDL_GPUCopyPass *c, const SDL_GPUBufferLocation *s, const SDL_GPUBufferLocation *t, Uint32 n, bool cycle) {
    if (s->buffer->zero) { if (!t->buffer->zero) { void *z = calloc(1, n); bput(t->buffer, t->offset, z, n, false); free(z); } return; }
    if (s->buffer->index != t->buffer->index || s->buffer->index) { void *p = bget(s->buffer, s->offset, n); bput(t->buffer, t->offset, p, n, false); free(p); return; }   /* WebGL は、種類の違うバッファーの間では写せない */
    glBindBuffer(GL_COPY_READ_BUFFER, s->buffer->b); glBindBuffer(GL_COPY_WRITE_BUFFER, t->buffer->b); glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, s->offset, t->offset, n);
    t->buffer->zero = false; t->buffer->stale = true;
}

/* ----- 絵 ----- */
static bool layered(SDL_GPUTexture *t) { return t->type == SDL_GPU_TEXTURETYPE_2D_ARRAY || t->type == SDL_GPU_TEXTURETYPE_3D; }
SDL_GPUTexture *SDL_CreateGPUTexture(SDL_GPUDevice *d, const SDL_GPUTextureCreateInfo *ci) {
    if (!ready()) return NULL;
    const Fmt *f = fmt(ci->format); if (!f) { n9_err("texture format not supported"); return NULL; }
    SDL_GPUTexture *t = calloc(1, sizeof *t); *t = (SDL_GPUTexture){ .f = f, .format = ci->format, .type = ci->type, .w = ci->width, .h = ci->height, .d = ci->layer_count_or_depth, .mips = ci->num_levels, .samples = 1 << ci->sample_count };
    if (t->samples > 1) { t->rb = true; glGenRenderbuffers(1, &t->t); glBindRenderbuffer(GL_RENDERBUFFER, t->t); int n = t->samples > 4 ? 4 : t->samples; glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, f->in, t->w, t->h); return t; }
    static const GLenum T[] = { GL_TEXTURE_2D, GL_TEXTURE_2D_ARRAY, GL_TEXTURE_3D, GL_TEXTURE_CUBE_MAP }; t->target = T[ci->type];
    glGenTextures(1, &t->t); tmp(t);
    if (layered(t)) glTexStorage3D(t->target, t->mips, f->in, t->w, t->h, t->d); else glTexStorage2D(t->target, t->mips, f->in, t->w, t->h);
    return t;
}
void SDL_ReleaseGPUTexture(SDL_GPUDevice *d, SDL_GPUTexture *t) {
    if (!t) return;
    fbo_drop(t);
    for (int s = 0; s < 2; s++) for (int i = 0; i < 16; i++) if (want[s][i].t == t) want[s][i].t = NULL;
    if (t->rb) glDeleteRenderbuffers(1, &t->t); else { for (int i = 0; i < UNITS; i++) if (ut[i] == t->t) ut[i] = 0; glDeleteTextures(1, &t->t); }
    free(t);
}
static GLenum face(SDL_GPUTexture *t, int l) { return t->type == SDL_GPU_TEXTURETYPE_CUBE ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + l : t->target; }
void SDL_UploadToGPUTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureTransferInfo *s, const SDL_GPUTextureRegion *r, bool cycle) {
    SDL_GPUTexture *t = r->texture; const Fmt *f = t->f; const Uint8 *p = s->transfer_buffer->p + s->offset; int z = t->type == SDL_GPU_TEXTURETYPE_3D ? r->z : r->layer; tmp(t);
    if (f->kind == COMP) { int n = SDL_CalculateGPUTextureFormatSize(t->format, r->w, r->h, r->d); if (layered(t)) glCompressedTexSubImage3D(t->target, r->mip_level, r->x, r->y, z, r->w, r->h, r->d, f->in, n, p); else glCompressedTexSubImage2D(face(t, r->layer), r->mip_level, r->x, r->y, r->w, r->h, f->in, n, p); return; }
    Uint32 row = s->pixels_per_row && s->pixels_per_row != r->w ? s->pixels_per_row : 0, ih = s->rows_per_layer && s->rows_per_layer != r->h ? s->rows_per_layer : 0;
    if (row) glPixelStorei(GL_UNPACK_ROW_LENGTH, row); if (ih) glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, ih);
    if (layered(t)) glTexSubImage3D(t->target, r->mip_level, r->x, r->y, z, r->w, r->h, r->d, f->f, f->t, p); else glTexSubImage2D(face(t, r->layer), r->mip_level, r->x, r->y, r->w, r->h, f->f, f->t, p);
    if (row) glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); if (ih) glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
}
void SDL_GenerateMipmapsForGPUTexture(SDL_GPUCommandBuffer *c, SDL_GPUTexture *t) { tmp(t); glGenerateMipmap(t->target); }

/* ----- 描く先 (フレームバッファー) は、組み合わせごとに覚えておく ----- */
typedef struct { SDL_GPUTexture *c[4], *z; int lv[4], la[4]; } Key;
static struct { Key k; GLuint f; int age; } fb[48]; static int age;
static void fbo_drop(SDL_GPUTexture *t) { for (int i = 0; i < 48; i++) if (fb[i].f && (!t || fb[i].k.c[0] == t || fb[i].k.c[1] == t || fb[i].k.c[2] == t || fb[i].k.c[3] == t || fb[i].k.z == t)) { glDeleteFramebuffers(1, &fb[i].f); fb[i].f = 0; } }
static void attach(GLenum tg, GLenum at, SDL_GPUTexture *t, int lv, int la) { if (t->rb) glFramebufferRenderbuffer(tg, at, GL_RENDERBUFFER, t->t); else if (layered(t)) glFramebufferTextureLayer(tg, at, t->t, lv, la); else glFramebufferTexture2D(tg, at, face(t, la), t->t, lv); }
static void fbo(GLenum tg, const Key *k) {
    int o = 0;
    for (int i = 0; i < 48; i++) { if (fb[i].f && !memcmp(&fb[i].k, k, sizeof *k)) { fb[i].age = ++age; glBindFramebuffer(tg, fb[i].f); return; } if (!fb[i].f ? fb[o].f != 0 : fb[o].f && fb[i].age < fb[o].age) o = i; }
    if (fb[o].f) glDeleteFramebuffers(1, &fb[o].f);
    fb[o].k = *k; fb[o].age = ++age; glGenFramebuffers(1, &fb[o].f); glBindFramebuffer(tg, fb[o].f);
    GLenum db[4]; int n = 0; for (; n < 4 && k->c[n]; n++) { attach(tg, GL_COLOR_ATTACHMENT0 + n, k->c[n], k->lv[n], k->la[n]); db[n] = GL_COLOR_ATTACHMENT0 + n; }
    if (k->z) attach(tg, k->z->f->ch == 2 ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT, k->z, 0, 0);
    if (!n) db[n++] = GL_NONE;
    if (tg == GL_READ_FRAMEBUFFER) glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb[o].f);
    glDrawBuffers(n, db); if (tg != GL_READ_FRAMEBUFFER) glBindFramebuffer(GL_READ_FRAMEBUFFER, fb[o].f); glReadBuffer(db[0]);
}
static Key one(SDL_GPUTexture *t, int lv, int la) { Key k; memset(&k, 0, sizeof k); if (t->f->kind == DEPTH_) k.z = t; else { k.c[0] = t; k.lv[0] = lv; k.la[0] = la; } return k; }
static void rw(SDL_GPUTexture *s, int sl, int sa, SDL_GPUTexture *d, int dl, int da) {   /* 読む側と書く側 */
    Key a = one(s, sl, sa); fbo(GL_READ_FRAMEBUFFER, &a);
    if (d->swap) glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); else { Key b = one(d, dl, da); fbo(GL_DRAW_FRAMEBUFFER, &b); fbo(GL_READ_FRAMEBUFFER, &a); fbo(GL_DRAW_FRAMEBUFFER, &b); }
}
static void copyblit(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh, GLbitfield m, GLenum fl) { glDisable(GL_SCISSOR_TEST); glBlitFramebuffer(sx, sy, sx + sw, sy + sh, dx, dy, dx + dw, dy + dh, m, fl); glEnable(GL_SCISSOR_TEST); }
void SDL_CopyGPUTextureToTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureLocation *s, const SDL_GPUTextureLocation *t, Uint32 w, Uint32 h, Uint32 d, bool cycle) {
    for (Uint32 i = 0; i < d; i++) { rw(s->texture, s->mip_level, s->layer + s->z + i, t->texture, t->mip_level, t->layer + t->z + i); copyblit(s->x, s->y, w, h, t->x, t->y, w, h, s->texture->f->kind == DEPTH_ ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT, GL_NEAREST); }
}
void SDL_BlitGPUTexture(SDL_GPUCommandBuffer *c, const SDL_GPUBlitInfo *b) {
    const SDL_GPUBlitRegion *s = &b->source, *t = &b->destination; rw(s->texture, s->mip_level, s->layer_or_depth_plane, t->texture, t->mip_level, t->layer_or_depth_plane);
    int dx = t->x, dy = t->y, dw = t->w, dh = t->h; if (t->texture->swap) { dy = n9_window()->w.h - dy; dh = -dh; }
    if (b->flip_mode & SDL_FLIP_HORIZONTAL) { dx += dw; dw = -dw; } if (b->flip_mode & SDL_FLIP_VERTICAL) { dy += dh; dh = -dh; }
    copyblit(s->x, s->y, s->w, s->h, dx, dy, dw, dh, GL_COLOR_BUFFER_BIT, b->filter == SDL_GPU_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST);
    if (t->texture->swap) { glDisable(GL_SCISSOR_TEST); glColorMask(0, 0, 0, 1); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_SCISSOR_TEST); applied = NULL; }   /* 窓は透けない */
}
static Uint16 half(float f) { union { float f; Uint32 u; } x = { f }; Uint32 s = x.u >> 16 & 0x8000, m = x.u & 0x7fffff; int e = (int)(x.u >> 23 & 255) - 112; if (e >= 31) return s | 0x7c00 | ((x.u >> 23 & 255) == 255 && m ? 0x200 : 0); if (e <= 0) { if (e < -10) return s; m |= 0x800000; int k = 14 - e; return s | ((m + (1u << (k - 1))) >> k); } return s + ((e << 10) | m >> 13) + (m >> 12 & 1); }
void SDL_DownloadFromGPUTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureRegion *r, const SDL_GPUTextureTransferInfo *o) {
    SDL_GPUTexture *t = r->texture; const Fmt *f = t->f; Uint32 row = (o->pixels_per_row ? o->pixels_per_row : r->w) * f->size, ih = o->rows_per_layer ? o->rows_per_layer : r->h;
    for (Uint32 z = 0; z < r->d; z++) {
        Uint8 *q = o->transfer_buffer->p + o->offset + z * row * ih; Key k = one(t, r->mip_level, r->layer + r->z + z); fbo(GL_READ_FRAMEBUFFER, &k); size_t n = (size_t)r->w * r->h;
        if (f->in == GL_RGBA8 || f->in == GL_SRGB8_ALPHA8) { if (row == r->w * 4) { glReadPixels(r->x, r->y, r->w, r->h, GL_RGBA, GL_UNSIGNED_BYTE, q); continue; } }
        /* WebGL が必ず読めるのは RGBA だけなので、そこから直す */
        bool fl = f->kind == FLT, ui = f->kind == UINT_, ten = f->in == GL_RGB10_A2; int es = fl || ui ? 4 : 1; if (ten) es = 4; Uint8 *b = malloc(n * 4 * es);
        glReadPixels(r->x, r->y, r->w, r->h, ui ? GL_RGBA_INTEGER : GL_RGBA, fl ? GL_FLOAT : ui ? GL_UNSIGNED_INT : ten ? GL_UNSIGNED_INT_2_10_10_10_REV : GL_UNSIGNED_BYTE, b);
        for (Uint32 y = 0; y < r->h; y++) for (Uint32 x = 0; x < r->w; x++) {
            size_t i = (size_t)y * r->w + x; Uint8 *p = q + y * row + x * f->size;
            if (ten) memcpy(p, b + i * 4, 4);
            else if (f->in == GL_R11F_G11F_B10F) { const float *v = (float *)b + i * 4; Uint32 h[3]; for (int j = 0; j < 3; j++) h[j] = half(v[j] < 0 ? 0 : v[j]) >> (j == 2 ? 5 : 4); *(Uint32 *)p = h[0] | h[1] << 11 | h[2] << 22; }
            else for (int j = 0; j < f->ch; j++) if (fl) { float v = ((float *)b)[i * 4 + j]; if (f->t == GL_FLOAT) ((float *)p)[j] = v; else ((Uint16 *)p)[j] = half(v); } else if (ui) { Uint32 v = ((Uint32 *)b)[i * 4 + j]; if (f->t == GL_UNSIGNED_INT) ((Uint32 *)p)[j] = v; else p[j] = v; } else p[j] = b[i * 4 + j];
        }
        free(b);
    }
}

/* ----- サンプラー ----- */
SDL_GPUSampler *SDL_CreateGPUSampler(SDL_GPUDevice *d, const SDL_GPUSamplerCreateInfo *c) {
    if (!ready()) return NULL;
    static const GLenum W[] = { GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE }; SDL_GPUSampler *s = calloc(1, sizeof *s); s->cmp = c->enable_compare; s->linear = c->min_filter || c->mag_filter || c->mipmap_mode;
    for (int i = 0; i < 2; i++) {      /* 2 つ目は、深さの絵のように、間をなめらかに取れない絵のためのもの */
        GLuint g; glGenSamplers(1, &g); int mi = i ? 0 : c->min_filter, ma = i ? 0 : c->mag_filter, mm = i ? 0 : c->mipmap_mode;
        glSamplerParameteri(g, GL_TEXTURE_MIN_FILTER, mi ? (mm ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST) : mm ? GL_NEAREST_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST); glSamplerParameteri(g, GL_TEXTURE_MAG_FILTER, ma ? GL_LINEAR : GL_NEAREST);
        glSamplerParameteri(g, GL_TEXTURE_WRAP_S, W[c->address_mode_u]); glSamplerParameteri(g, GL_TEXTURE_WRAP_T, W[c->address_mode_v]); glSamplerParameteri(g, GL_TEXTURE_WRAP_R, W[c->address_mode_w]);
        glSamplerParameterf(g, GL_TEXTURE_MIN_LOD, c->min_lod); glSamplerParameterf(g, GL_TEXTURE_MAX_LOD, c->max_lod > 1000 ? 1000 : c->max_lod);
        if (c->enable_anisotropy && !i && strstr(ext, "texture_filter_anisotropic")) glSamplerParameterf(g, 0x84fe, c->max_anisotropy < 1 ? 1 : c->max_anisotropy);
        if (c->enable_compare) { glSamplerParameteri(g, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glSamplerParameteri(g, GL_TEXTURE_COMPARE_FUNC, GL_NEVER + c->compare_op - 1); }
        if (i) s->flat = g; else s->s = g;
    }
    return s;
}
void SDL_ReleaseGPUSampler(SDL_GPUDevice *d, SDL_GPUSampler *s) { if (!s) return; for (int i = 0; i < UNITS; i++) if (us[i] == s->s || us[i] == s->flat) us[i] = 0; for (int k = 0; k < 2; k++) for (int i = 0; i < 16; i++) if (want[k][i].s == s) want[k][i].s = NULL; glDeleteSamplers(1, &s->s); glDeleteSamplers(1, &s->flat); free(s); }

/* ----- シェーダー ----- コードの前に「//番号と名前」の行がある */
SDL_GPUShader *SDL_CreateGPUShader(SDL_GPUDevice *d, const SDL_GPUShaderCreateInfo *c) {
    if (!ready()) return NULL;
    char *z = malloc(c->code_size + 1); memcpy(z, c->code, c->code_size); z[c->code_size] = 0; char *g = strstr(z, "#version"), *wg = strstr(z, "\n//WGSL\n"); if (wg) *wg = 0; if (g && wg && g > wg) g = NULL;
    if (strncmp(z, "//neo9", 6) || !g) { free(z); n9_err("this shader cannot run on WebGL2, it needs WebGPU"); return NULL; }
    if (c->num_storage_textures) { free(z); n9_err("storage textures need compute-class hardware, which WebGL2 does not have"); return NULL; }
    SDL_GPUShader *s = calloc(1, sizeof *s); s->stage = c->stage; s->ns = c->num_samplers; s->nb = c->num_storage_buffers; s->nu = c->num_uniform_buffers; s->names = malloc(g - z + 1); memcpy(s->names, z, g - z); s->names[g - z] = 0;
    s->s = glCreateShader(c->stage ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); const char *p = g; glShaderSource(s->s, 1, &p, NULL); glCompileShader(s->s); free(z); return s;
}
void SDL_ReleaseGPUShader(SDL_GPUDevice *d, SDL_GPUShader *s) { if (s) { for (Prog **p = &progs, *q; (q = *p);) if (q->v == s || q->f == s) { if (prog == q->p) prog = 0, applied = NULL; glDeleteProgram(q->p); *p = q->next; free(q); } else p = &q->next; glDeleteShader(s->s); free(s->names); free(s); } }
static Prog *link(SDL_GPUShader *v, SDL_GPUShader *f) {
    for (Prog *p = progs; p; p = p->next) if (p->v == v && p->f == f) return p;
    GLuint g = glCreateProgram(); glAttachShader(g, v->s); glAttachShader(g, f->s); glLinkProgram(g); GLint ok = 0; glGetProgramiv(g, GL_LINK_STATUS, &ok);
    if (!ok) { char l[3][400] = { "", "", "" }; glGetShaderInfoLog(v->s, 400, NULL, l[0]); glGetShaderInfoLog(f->s, 400, NULL, l[1]); glGetProgramInfoLog(g, 400, NULL, l[2]); n9_err("shader: %s%s%s", l[0], l[1], l[2]); glDeleteProgram(g); return NULL; }
    Prog *p = calloc(1, sizeof *p); p->v = v; p->f = f; p->p = g; memset(p->tu, -1, sizeof p->tu); memset(p->bu, -1, sizeof p->bu); glUseProgram(prog = g); applied = NULL; int u = 0;
    for (int st = 0; st < 2; st++) {
        SDL_GPUShader *s = st ? f : v; char k, n[200], b[220]; int i;
        for (const char *q = s->names; (q = strstr(q, "\n//")) && sscanf(q + 3, "%c%d %199s", &k, &i, n) == 3; q += 3) {
            if (k == 'u' && i < 4) { snprintf(b, sizeof b, "cf_%s_%s", st ? "fs" : "vs", n); GLuint x = glGetUniformBlockIndex(g, b); if (x != GL_INVALID_INDEX) glUniformBlockBinding(g, x, st * 4 + i); }
            if (k == 's' && i < 16) { GLint x = glGetUniformLocation(g, n); if (x >= 0 && u < UNITS) { glUniform1i(x, u); p->tu[st][i] = u++; } }
        }
        for (i = 0; i < s->nb && i < 4; i++) { snprintf(b, sizeof b, "u_%s_storage_%d", st ? "fs" : "vs", i); GLint x = glGetUniformLocation(g, b); if (x >= 0 && u < UNITS) { glUniform1i(x, u); p->bu[st][i] = u++; } }
    }
    p->next = progs; return progs = p;
}

/* ----- パイプライン ----- */
static GLenum bfac(SDL_GPUBlendFactor f) { static const GLenum T[] = { GL_ZERO, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_CONSTANT_COLOR, GL_ONE_MINUS_CONSTANT_COLOR, GL_SRC_ALPHA_SATURATE }; return T[f]; }
static GLenum bop(SDL_GPUBlendOp o) { static const GLenum T[] = { GL_FUNC_ADD, GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT, GL_MIN, GL_MAX }; return T[o]; }
static GLenum sop(SDL_GPUStencilOp o) { static const GLenum T[] = { GL_KEEP, GL_KEEP, GL_ZERO, GL_REPLACE, GL_INCR, GL_DECR, GL_INVERT, GL_INCR_WRAP, GL_DECR_WRAP }; return T[o]; }
static GLenum cmpf(SDL_GPUCompareOp o) { return o ? GL_NEVER + o - 1 : GL_ALWAYS; }
SDL_GPUGraphicsPipeline *SDL_CreateGPUGraphicsPipeline(SDL_GPUDevice *d, const SDL_GPUGraphicsPipelineCreateInfo *c) {
    Prog *g = link(c->vertex_shader, c->fragment_shader); if (!g) return NULL;
    static const GLenum P[] = { GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_LINES, GL_LINE_STRIP, GL_POINTS }; SDL_GPUGraphicsPipeline *p = calloc(1, sizeof *p); p->p = g; p->prim = P[c->primitive_type];
    const SDL_GPURasterizerState *r = &c->rasterizer_state; p->cull = r->cull_mode != 0; p->face = r->cull_mode == SDL_GPU_CULLMODE_FRONT ? GL_FRONT : GL_BACK; p->cw = r->front_face == SDL_GPU_FRONTFACE_CLOCKWISE; p->bias = r->enable_depth_bias; p->bc = r->depth_bias_constant_factor; p->bs = r->depth_bias_slope_factor;
    const SDL_GPUDepthStencilState *z = &c->depth_stencil_state; p->dt = z->enable_depth_test; p->dw = z->enable_depth_write; p->dcmp = cmpf(z->compare_op); p->st = z->enable_stencil_test; p->sf = z->front_stencil_state; p->sb = z->back_stencil_state; p->cm = z->compare_mask; p->wm = z->write_mask;
    p->mask = 15; if (c->target_info.num_color_targets) { const SDL_GPUColorTargetBlendState *b = &c->target_info.color_target_descriptions[0].blend_state; p->blend = b->enable_blend; p->bf[0] = bfac(b->src_color_blendfactor); p->bf[1] = bfac(b->dst_color_blendfactor); p->bf[2] = bfac(b->src_alpha_blendfactor); p->bf[3] = bfac(b->dst_alpha_blendfactor); p->be[0] = bop(b->color_blend_op); p->be[1] = bop(b->alpha_blend_op); if (b->enable_color_write_mask) p->mask = b->color_write_mask; }
    p->na = c->vertex_input_state.num_vertex_attributes; p->nvb = c->vertex_input_state.num_vertex_buffers; if (p->na > 16 || p->nvb > 4) { free(p); n9_err("too many vertex inputs"); return NULL; }
    if (p->na) memcpy(p->a, c->vertex_input_state.vertex_attributes, p->na * sizeof p->a[0]); if (p->nvb) memcpy(p->vb, c->vertex_input_state.vertex_buffer_descriptions, p->nvb * sizeof p->vb[0]);
    return p;
}
void SDL_ReleaseGPUGraphicsPipeline(SDL_GPUDevice *d, SDL_GPUGraphicsPipeline *p) { if (applied == p) applied = NULL; if (pipe_ == p) pipe_ = NULL; free(p); }
static void apply(SDL_GPUGraphicsPipeline *p) {
    if (prog != p->p->p) glUseProgram(prog = p->p->p);
    on(GL_CULL_FACE, p->cull); if (p->cull) glCullFace(p->face); glFrontFace(p->cw ? GL_CCW : GL_CW);        /* 上下を返しているので、回る向きは逆になる */
    on(GL_POLYGON_OFFSET_FILL, p->bias); if (p->bias) glPolygonOffset(p->bs, p->bc);
    on(GL_DEPTH_TEST, p->dt || p->dw); glDepthMask(p->dw); if (p->dt || p->dw) glDepthFunc(p->dt ? p->dcmp : GL_ALWAYS);
    on(GL_BLEND, p->blend); if (p->blend) { glBlendFuncSeparate(p->bf[0], p->bf[1], p->bf[2], p->bf[3]); glBlendEquationSeparate(p->be[0], p->be[1]); } glColorMask(p->mask & 1, p->mask >> 1 & 1, p->mask >> 2 & 1, p->mask >> 3 & 1);
    on(GL_STENCIL_TEST, p->st); if (p->st) { glStencilMask(p->wm); for (int i = 0; i < 2; i++) { SDL_GPUStencilOpState *s = i ? &p->sb : &p->sf; GLenum f = i ? GL_BACK : GL_FRONT; glStencilFuncSeparate(f, cmpf(s->compare_op), 0, p->cm); glStencilOpSeparate(f, sop(s->fail_op), sop(s->depth_fail_op), sop(s->pass_op)); } }
    applied = p; vdirty = true;
}

/* ----- 描く ----- */
SDL_GPURenderPass *SDL_BeginGPURenderPass(SDL_GPUCommandBuffer *c, const SDL_GPUColorTargetInfo *ci, Uint32 n, const SDL_GPUDepthStencilTargetInfo *z) {
    Key k; memset(&k, 0, sizeof k); nct = n; for (Uint32 i = 0; i < n; i++) { ct[i] = ci[i]; k.c[i] = ci[i].texture; k.lv[i] = ci[i].mip_level; k.la[i] = ci[i].layer_or_depth_plane; } if (z) k.z = z->texture;
    fbo(GL_DRAW_FRAMEBUFFER, &k); bool clr = z && (z->load_op == SDL_GPU_LOADOP_CLEAR || (z->texture->f->ch == 2 && z->stencil_load_op == SDL_GPU_LOADOP_CLEAR)); for (Uint32 i = 0; i < n; i++) clr |= ci[i].load_op == SDL_GPU_LOADOP_CLEAR;
    if (clr) {
        glDisable(GL_SCISSOR_TEST); glColorMask(1, 1, 1, 1); glDepthMask(1); glStencilMask(255); applied = NULL;
        for (Uint32 i = 0; i < n; i++) if (ci[i].load_op == SDL_GPU_LOADOP_CLEAR) { float v[4] = { ci[i].clear_color.r, ci[i].clear_color.g, ci[i].clear_color.b, ci[i].clear_color.a }; if (ci[i].texture->f->kind == UINT_) { GLuint u[4] = { v[0], v[1], v[2], v[3] }; glClearBufferuiv(GL_COLOR, i, u); } else glClearBufferfv(GL_COLOR, i, v); }
        if (z && z->load_op == SDL_GPU_LOADOP_CLEAR) { if (z->texture->f->ch == 2) glClearBufferfi(GL_DEPTH_STENCIL, 0, z->clear_depth, z->clear_stencil); else glClearBufferfv(GL_DEPTH, 0, &z->clear_depth); }
        glEnable(GL_SCISSOR_TEST);
    }
    memset(want, 0, sizeof want); memset(wantb, 0, sizeof wantb); pipe_ = NULL; return &rpass;
}
void SDL_EndGPURenderPass(SDL_GPURenderPass *p) {
    for (int i = 0; i < nct; i++) if (ct[i].store_op == SDL_GPU_STOREOP_RESOLVE || ct[i].store_op == SDL_GPU_STOREOP_RESOLVE_AND_STORE) { SDL_GPUTexture *t = ct[i].texture; rw(t, ct[i].mip_level, ct[i].layer_or_depth_plane, ct[i].resolve_texture, ct[i].resolve_mip_level, ct[i].resolve_layer); copyblit(0, 0, t->w, t->h, 0, 0, t->w, t->h, GL_COLOR_BUFFER_BIT, GL_NEAREST); }
    nct = 0;
}
void SDL_BindGPUGraphicsPipeline(SDL_GPURenderPass *r, SDL_GPUGraphicsPipeline *p) { pipe_ = p; }
void SDL_SetGPUViewport(SDL_GPURenderPass *r, const SDL_GPUViewport *v) { glViewport((int)floorf(v->x), (int)floorf(v->y), (int)ceilf(v->w), (int)ceilf(v->h)); glDepthRangef(v->min_depth, v->max_depth); }
void SDL_SetGPUScissor(SDL_GPURenderPass *r, const SDL_Rect *s) { glScissor(s->x, s->y, s->w < 0 ? 0 : s->w, s->h < 0 ? 0 : s->h); }
void SDL_BindGPUVertexBuffers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUBufferBinding *b, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 4; i++) { vb[f + i].b = b[i].buffer; vb[f + i].off = b[i].offset; } vdirty = true; }
void SDL_BindGPUIndexBuffer(SDL_GPURenderPass *r, const SDL_GPUBufferBinding *b, SDL_GPUIndexElementSize z) { ib = b->buffer; iboff = b->offset; ib32 = z == SDL_GPU_INDEXELEMENTSIZE_32BIT; vdirty = true; }
static void bsmp(int st, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 16; i++) { want[st][f + i].t = b[i].texture; want[st][f + i].s = b[i].sampler; } }
static void bbuf(int st, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 4; i++) wantb[st][f + i] = b[i]; }
void SDL_BindGPUVertexSamplers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { bsmp(0, f, b, n); }
void SDL_BindGPUFragmentSamplers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { bsmp(1, f, b, n); }
void SDL_BindGPUVertexStorageBuffers(SDL_GPURenderPass *r, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { bbuf(0, f, b, n); }
void SDL_BindGPUFragmentStorageBuffers(SDL_GPURenderPass *r, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { bbuf(1, f, b, n); }
void SDL_BindGPUVertexStorageTextures(SDL_GPURenderPass *r, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) {}
void SDL_BindGPUFragmentStorageTextures(SDL_GPURenderPass *r, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) {}
static void push(int st, Uint32 i, const void *d, Uint32 n) { if (i > 3) return; if (uni[st][i].n == (int)n && !memcmp(uni[st][i].d, d, n)) return; if (uni[st][i].cap < (int)n) uni[st][i].d = realloc(uni[st][i].d, uni[st][i].cap = n + 256); memcpy(uni[st][i].d, d, n); uni[st][i].n = n; uni[st][i].dirty = true; }
void SDL_PushGPUVertexUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) { push(0, i, d, n); }
void SDL_PushGPUFragmentUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) { push(1, i, d, n); }
static void utex(int u, GLenum target, GLuint t, GLuint s) { if (ut[u] != t) { act(u); glBindTexture(target, t); ut[u] = t; } if (us[u] != s) { glBindSampler(u, s); us[u] = s; } }
/* シェーダーから読む表は、同じ中身の絵にして渡す (WebGL2 には表を直接読む仕組みがない) */
static void mirror(SDL_GPUBuffer *b) {
    if (b->mir && !b->stale) return;
    int n = b->room / 16, w = 1024, h = (n + w - 1) / w; act(UNITS);
    if (!b->mir) { glGenTextures(1, &b->mir); glBindTexture(GL_TEXTURE_2D, b->mir); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32UI, w, h); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); } else glBindTexture(GL_TEXTURE_2D, b->mir);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, b->b); int full = n / w; if (full) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, full, GL_RGBA_INTEGER, GL_UNSIGNED_INT, 0); if (n % w) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, full, n % w, 1, GL_RGBA_INTEGER, GL_UNSIGNED_INT, (void *)(uintptr_t)(full * w * 16)); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); b->stale = false;
}
static const struct { Uint8 n, size, norm, in; GLenum t; } VF[] = { { 0 }, { 1, 4, 0, 1, GL_INT }, { 2, 8, 0, 1, GL_INT }, { 3, 12, 0, 1, GL_INT }, { 4, 16, 0, 1, GL_INT }, { 1, 4, 0, 1, GL_UNSIGNED_INT }, { 2, 8, 0, 1, GL_UNSIGNED_INT }, { 3, 12, 0, 1, GL_UNSIGNED_INT }, { 4, 16, 0, 1, GL_UNSIGNED_INT }, { 1, 4, 0, 0, GL_FLOAT }, { 2, 8, 0, 0, GL_FLOAT }, { 3, 12, 0, 0, GL_FLOAT }, { 4, 16, 0, 0, GL_FLOAT }, { 2, 2, 0, 1, GL_BYTE }, { 4, 4, 0, 1, GL_BYTE }, { 2, 2, 0, 1, GL_UNSIGNED_BYTE }, { 4, 4, 0, 1, GL_UNSIGNED_BYTE }, { 2, 2, 1, 0, GL_BYTE }, { 4, 4, 1, 0, GL_BYTE }, { 2, 2, 1, 0, GL_UNSIGNED_BYTE }, { 4, 4, 1, 0, GL_UNSIGNED_BYTE }, { 2, 4, 0, 1, GL_SHORT }, { 4, 8, 0, 1, GL_SHORT }, { 2, 4, 0, 1, GL_UNSIGNED_SHORT }, { 4, 8, 0, 1, GL_UNSIGNED_SHORT }, { 2, 4, 1, 0, GL_SHORT }, { 4, 8, 1, 0, GL_SHORT }, { 2, 4, 1, 0, GL_UNSIGNED_SHORT }, { 4, 8, 1, 0, GL_UNSIGNED_SHORT }, { 2, 4, 0, 0, GL_HALF_FLOAT }, { 4, 8, 0, 0, GL_HALF_FLOAT } };
static bool prep(int vo, int io) {
    SDL_GPUGraphicsPipeline *p = pipe_; if (!p) return false;
    if (applied != p) apply(p); Prog *g = p->p;
    for (int s = 0; s < 2; s++) {
        SDL_GPUShader *h = s ? g->f : g->v;
        for (int i = 0; i < h->nu && i < 4; i++) if (uni[s][i].n && uni[s][i].dirty) {
            int n = (uni[s][i].n + 15) & ~15; if (ubat + n > UBO) { ubi = (ubi + 1) % 3; ubat = 0; for (int q = 0; q < 8; q++) uni[q >> 2][q & 3].dirty = true; } glBindBuffer(GL_UNIFORM_BUFFER, ubo[ubi]); glBufferSubData(GL_UNIFORM_BUFFER, ubat, uni[s][i].n, uni[s][i].d);
            glBindBufferRange(GL_UNIFORM_BUFFER, s * 4 + i, ubo[ubi], ubat, n); ubat = (ubat + n + 255) & ~255; uni[s][i].dirty = false; }
        for (int i = 0; i < h->ns && i < 16; i++) { int u = g->tu[s][i]; SDL_GPUTexture *t = want[s][i].t; SDL_GPUSampler *m = want[s][i].s; if (u < 0 || !t || !m) continue; bool flat = m->linear && ((t->f->kind == DEPTH_ && !m->cmp) || t->f->kind == UINT_ || (t->f->t == GL_FLOAT && t->f->kind == FLT && !strstr(ext, "OES_texture_float_linear"))); utex(u, t->target, t->t, flat ? m->flat : m->s); }
        for (int i = 0; i < h->nb && i < 4; i++) { int u = g->bu[s][i]; if (u >= 0 && wantb[s][i]) { mirror(wantb[s][i]); utex(u, GL_TEXTURE_2D, wantb[s][i]->mir, 0); } }
    }
    if (vdirty || vo != voff || io != ioff) {
        unsigned e = 0;
        for (int i = 0; i < p->na; i++) {
            SDL_GPUVertexAttribute *a = p->a + i; const SDL_GPUVertexBufferDescription *d = NULL; for (int j = 0; j < p->nvb; j++) if (p->vb[j].slot == a->buffer_slot) d = p->vb + j;
            if (!d || a->buffer_slot > 3 || !vb[a->buffer_slot].b) return false;
            bool ins = d->input_rate == SDL_GPU_VERTEXINPUTRATE_INSTANCE; void *o = (void *)(uintptr_t)(vb[a->buffer_slot].off + a->offset + (ins ? io : vo) * (int)d->pitch); GLuint l = a->location; glBindBuffer(GL_ARRAY_BUFFER, vb[a->buffer_slot].b->b);
            if (VF[a->format].in) glVertexAttribIPointer(l, VF[a->format].n, VF[a->format].t, d->pitch, o); else glVertexAttribPointer(l, VF[a->format].n, VF[a->format].t, VF[a->format].norm, d->pitch, o);
            glVertexAttribDivisor(l, ins); e |= 1u << l; }
        for (int l = 0; l < 16; l++) if ((e ^ enabled) >> l & 1) { if (e >> l & 1) glEnableVertexAttribArray(l); else glDisableVertexAttribArray(l); } enabled = e;
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib ? ib->b : 0); vdirty = false; voff = vo; ioff = io;
    }
    return true;
}
void SDL_DrawGPUPrimitives(SDL_GPURenderPass *r, Uint32 n, Uint32 k, Uint32 v, Uint32 i) { if (!n || !k || !prep(0, i)) return; if (k == 1) glDrawArrays(pipe_->prim, v, n); else glDrawArraysInstanced(pipe_->prim, v, n, k); }
void SDL_DrawGPUIndexedPrimitives(SDL_GPURenderPass *r, Uint32 n, Uint32 k, Uint32 f, Sint32 v, Uint32 i) { if (!n || !k || !ib || !prep(v, i)) return; GLenum t = ib32 ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT; void *o = (void *)(uintptr_t)(iboff + f * (ib32 ? 4 : 2)); if (k == 1) glDrawElements(pipe_->prim, n, t, o); else glDrawElementsInstanced(pipe_->prim, n, t, o, k); }
void SDL_DrawGPUPrimitivesIndirect(SDL_GPURenderPass *r, SDL_GPUBuffer *b, Uint32 off, Uint32 n) { SDL_GPUIndirectDrawCommand *c = bget(b, off, n * sizeof *c); for (Uint32 i = 0; i < n; i++) SDL_DrawGPUPrimitives(r, c[i].num_vertices, c[i].num_instances, c[i].first_vertex, c[i].first_instance); free(c); }
void SDL_DrawGPUIndexedPrimitivesIndirect(SDL_GPURenderPass *r, SDL_GPUBuffer *b, Uint32 off, Uint32 n) { SDL_GPUIndexedIndirectDrawCommand *c = bget(b, off, n * sizeof *c); for (Uint32 i = 0; i < n; i++) SDL_DrawGPUIndexedPrimitives(r, c[i].num_indices, c[i].num_instances, c[i].first_index, c[i].vertex_offset, c[i].first_instance); free(c); }

/* ----- 命令の束 ----- 呼んだその場で GL に渡すので、ためない */
SDL_GPUCommandBuffer *SDL_AcquireGPUCommandBuffer(SDL_GPUDevice *d) { if (!ready()) return NULL; return calloc(1, sizeof(SDL_GPUCommandBuffer)); }
bool SDL_WaitAndAcquireGPUSwapchainTexture(SDL_GPUCommandBuffer *c, SDL_Window *w, SDL_GPUTexture **t, Uint32 *W, Uint32 *H) { back.w = w->w.w; back.h = w->w.h; *t = &back; if (W) *W = back.w; if (H) *H = back.h; c->swap = true; return true; }
bool SDL_SubmitGPUCommandBuffer(SDL_GPUCommandBuffer *c) { if (c->swap) { SDL_Window *w = n9_window(); if (w) n9_glswap(vsync, w->w.w, w->w.h); n9_audio(); } free(c); return true; }
SDL_GPUFence *SDL_SubmitGPUCommandBufferAndAcquireFence(SDL_GPUCommandBuffer *c) { SDL_SubmitGPUCommandBuffer(c); return &fence; }
bool SDL_CancelGPUCommandBuffer(SDL_GPUCommandBuffer *c) { free(c); return true; }
bool SDL_WaitForGPUIdle(SDL_GPUDevice *d) { SDL_Window *w = n9_window(); if (w && w->gl) glFinish(); return true; }
bool SDL_WaitForGPUFences(SDL_GPUDevice *d, bool all, SDL_GPUFence *const *f, Uint32 n) { return true; }
bool SDL_QueryGPUFence(SDL_GPUDevice *d, SDL_GPUFence *f) { return true; }
void SDL_ReleaseGPUFence(SDL_GPUDevice *d, SDL_GPUFence *f) {}
SDL_GPUCopyPass *SDL_BeginGPUCopyPass(SDL_GPUCommandBuffer *c) { return &cpass; }
void SDL_EndGPUCopyPass(SDL_GPUCopyPass *c) {}

/* ----- 計算シェーダー ----- WebGL2 にはないので、作るところで知らせる */
SDL_GPUComputePipeline *SDL_CreateGPUComputePipeline(SDL_GPUDevice *d, const SDL_GPUComputePipelineCreateInfo *c) { n9_err("compute shaders are not available: WebGL2 has none"); return NULL; }
void SDL_ReleaseGPUComputePipeline(SDL_GPUDevice *d, SDL_GPUComputePipeline *p) {}
SDL_GPUComputePass *SDL_BeginGPUComputePass(SDL_GPUCommandBuffer *c, const SDL_GPUStorageTextureReadWriteBinding *t, Uint32 nt, const SDL_GPUStorageBufferReadWriteBinding *b, Uint32 nb) { n9_err("compute shaders are not available: WebGL2 has none"); return NULL; }
void SDL_EndGPUComputePass(SDL_GPUComputePass *p) {}
void SDL_BindGPUComputePipeline(SDL_GPUComputePass *p, SDL_GPUComputePipeline *c) {}
void SDL_BindGPUComputeSamplers(SDL_GPUComputePass *p, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) {}
void SDL_BindGPUComputeStorageTextures(SDL_GPUComputePass *p, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) {}
void SDL_BindGPUComputeStorageBuffers(SDL_GPUComputePass *p, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) {}
void SDL_PushGPUComputeUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) {}
void SDL_DispatchGPUCompute(SDL_GPUComputePass *p, Uint32 x, Uint32 y, Uint32 z) {}
void SDL_DispatchGPUComputeIndirect(SDL_GPUComputePass *p, SDL_GPUBuffer *b, Uint32 o) {}
