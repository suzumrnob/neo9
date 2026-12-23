/* SDL_GPU を WebGPU の上に作る。シェーダーは goose が埋め込んだ WGSL を使う。計算シェーダーもこちらで動く。
   座標の向きも深さの範囲も SDL_GPU と同じなので、上下を返す必要はない */
#include "wg_names.h"
#include "n9sdl3.h"
#include <webgpu/webgpu.h>
#include <webgpu/neo9.h>
#include <stdio.h>
#define SV(s) ((WGPUStringView){ s, WGPU_STRLEN })

/* ----- 絵の形式 ----- */
typedef struct { WGPUTextureFormat f; Uint8 size, depth, bw, bh; } Fmt;
static const Fmt *fmt(SDL_GPUTextureFormat f) {
#define C(s, a, n) case SDL_GPU_TEXTUREFORMAT_##s: { static const Fmt x = { WGPUTextureFormat_##a, n, 0, 1, 1 }; return &x; }
#define D(s, a, n, k) case SDL_GPU_TEXTUREFORMAT_##s: { static const Fmt x = { WGPUTextureFormat_##a, n, k, 1, 1 }; return &x; }
#define Z(s, a, n, w, h) case SDL_GPU_TEXTUREFORMAT_##s: { static const Fmt x = { WGPUTextureFormat_##a, n, 0, w, h }; return &x; }
    switch (f) {
        C(R8_UNORM, R8Unorm, 1) C(R8G8_UNORM, RG8Unorm, 2) C(R8G8B8A8_UNORM, RGBA8Unorm, 4) C(B8G8R8A8_UNORM, BGRA8Unorm, 4) C(R8G8B8A8_UNORM_SRGB, RGBA8UnormSrgb, 4) C(R10G10B10A2_UNORM, RGB10A2Unorm, 4)
        C(R16_FLOAT, R16Float, 2) C(R16G16_FLOAT, RG16Float, 4) C(R16G16B16A16_FLOAT, RGBA16Float, 8) C(R32_FLOAT, R32Float, 4) C(R32G32_FLOAT, RG32Float, 8) C(R32G32B32A32_FLOAT, RGBA32Float, 16) C(R11G11B10_UFLOAT, RG11B10Ufloat, 4)
        C(R32_UINT, R32Uint, 4) C(R8G8B8A8_UINT, RGBA8Uint, 4)
        D(D16_UNORM, Depth16Unorm, 2, 1) D(D24_UNORM, Depth24Plus, 4, 1) D(D32_FLOAT, Depth32Float, 4, 1) D(D24_UNORM_S8_UINT, Depth24PlusStencil8, 4, 2)
        Z(BC1_RGBA_UNORM, BC1RGBAUnorm, 8, 4, 4) Z(BC3_RGBA_UNORM, BC3RGBAUnorm, 16, 4, 4) Z(BC7_RGBA_UNORM, BC7RGBAUnorm, 16, 4, 4)
        Z(ASTC_4x4_UNORM, ASTC4x4Unorm, 16, 4, 4) Z(ASTC_5x5_UNORM, ASTC5x5Unorm, 16, 5, 5) Z(ASTC_6x6_UNORM, ASTC6x6Unorm, 16, 6, 6) Z(ASTC_8x8_UNORM, ASTC8x8Unorm, 16, 8, 8)
        default: return NULL;
    }
}
Uint32 SDL_CalculateGPUTextureFormatSize(SDL_GPUTextureFormat f, Uint32 w, Uint32 h, Uint32 d) { const Fmt *x = fmt(f); return x ? (w + x->bw - 1) / x->bw * ((h + x->bh - 1) / x->bh) * d * x->size : 0; }

/* ----- 物 ----- */
typedef struct { int g, b; Uint8 k, dim, st, acc; WGPUTextureFormat f; bool ms; } Bind;                   /* k: u 定数 s 表 t 絵 p サンプラー i 書ける絵 */
struct SDL_GPUBuffer { WGPUBuffer b; Uint32 size, room; };
typedef struct Down { struct Down *next; WGPUBuffer b; SDL_GPUTransferBuffer *t; Uint32 off, n, row, srow, rows, layers, ih, skip; } Down;
struct SDL_GPUTransferBuffer { Uint32 size; int refs; bool gone; Uint8 p[]; };
typedef struct View { struct View *next; WGPUTextureView v; int kind, mip, layer; } View;
struct SDL_GPUTexture { WGPUTexture t; View *v; const Fmt *f; SDL_GPUTextureFormat format; SDL_GPUTextureType type; int w, h, d, mips, samples; bool swap; };
struct SDL_GPUSampler { WGPUSampler s, flat; bool linear; };
struct SDL_GPUShader { WGPUShaderModule m; int stage, ns, nt, nb, nu, n; Bind b[40]; };
typedef struct Layout { struct Layout *next; Bind b[40]; int n; WGPUBindGroupLayout g[4]; WGPUPipelineLayout l; } Layout;
typedef struct Var { struct Var *next; Uint32 mask; int strip; Layout *l; WGPURenderPipeline p; } Var;
struct SDL_GPUGraphicsPipeline { SDL_GPUShader *v, *f; Var *var; WGPUPrimitiveState prim; WGPUDepthStencilState ds; bool hasds; WGPUMultisampleState ms; WGPUColorTargetState ct[4]; WGPUBlendState bl[4]; int nct; WGPUVertexAttribute a[16]; WGPUVertexBufferLayout vb[4]; int nvb; };
struct SDL_GPUComputePipeline { WGPUComputePipeline p; Layout *l; SDL_GPUShader s; int nrt, nrb; };
struct SDL_GPUDevice { int x; };
struct SDL_GPUFence { int left, refs; };
struct SDL_GPUCommandBuffer { WGPUCommandEncoder e; bool dirty, swap; WGPUTexture surf; Down *down; };
struct SDL_GPURenderPass { SDL_GPUCommandBuffer *c; WGPURenderPassEncoder r; int w, h; };
struct SDL_GPUCopyPass { SDL_GPUCommandBuffer *c; };
struct SDL_GPUComputePass { SDL_GPUCommandBuffer *c; WGPUComputePassEncoder p; };
static SDL_GPUDevice thedev; static SDL_GPURenderPass rp; static SDL_GPUCopyPass cpy; static SDL_GPUComputePass cp; static SDL_GPUTexture back = { .swap = true, .samples = 1 };
static WGPUInstance inst; static WGPUAdapter adp; static WGPUDevice dev; static WGPUQueue q; static WGPUSurface surf; static int sw, sh, vsync = 1, svsync = -1; static Layout *layouts; static bool lin32;
static void pump(void) { wgpuInstanceProcessEvents(inst); }

/* ----- 装置 ----- */
static void onerr(WGPUDevice const *d, WGPUErrorType t, WGPUStringView m, void *a, void *b) { n9_err("WebGPU: %.*s", (int)m.length, m.data); fprintf(stderr, "gfx: WebGPU: %.*s\n", (int)m.length, m.data); }
static void onadp(WGPURequestAdapterStatus s, WGPUAdapter a, WGPUStringView m, void *u, void *v) { adp = a; }
static void ondev(WGPURequestDeviceStatus s, WGPUDevice d, WGPUStringView m, void *u, void *v) { dev = d; if (!d) n9_err("WebGPU: %.*s", (int)m.length, m.data); }
SDL_GPUDevice *SDL_CreateGPUDeviceWithProperties(SDL_PropertiesID p) {
    inst = wgpuCreateInstance(0); adp = NULL; dev = NULL; surf = NULL; sw = sh = 0;
    wgpuInstanceRequestAdapter(inst, NULL, (WGPURequestAdapterCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = onadp }); if (!adp) { n9_err("WebGPU is not available"); return NULL; }
    WGPUSupportedFeatures f; wgpuAdapterGetFeatures(adp, &f); WGPUFeatureName want[16]; int n = 0;
    for (size_t i = 0; i < f.featureCount; i++) switch (f.features[i]) { case WGPUFeatureName_TextureCompressionBC: case WGPUFeatureName_TextureCompressionASTC: case WGPUFeatureName_Float32Filterable: case WGPUFeatureName_Float32Blendable: case WGPUFeatureName_RG11B10UfloatRenderable: case WGPUFeatureName_IndirectFirstInstance: case WGPUFeatureName_TextureFormatsTier1: case WGPUFeatureName_TextureFormatsTier2: case WGPUFeatureName_TextureCompressionUnaligned: want[n++] = f.features[i]; default: break; }
    WGPULimits l = WGPU_LIMITS_INIT; wgpuAdapterGetLimits(adp, &l);
    wgpuAdapterRequestDevice(adp, &(WGPUDeviceDescriptor){ .requiredFeatureCount = n, .requiredFeatures = want, .requiredLimits = &l, .uncapturedErrorCallbackInfo.callback = onerr }, (WGPURequestDeviceCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = ondev });
    if (!dev) return NULL; q = wgpuDeviceGetQueue(dev); lin32 = wgpuDeviceHasFeature(dev, WGPUFeatureName_Float32Filterable); return &thedev;
}
SDL_GPUShaderFormat SDL_GetGPUShaderFormats(SDL_GPUDevice *d) { return SDL_GPU_SHADERFORMAT_MSL; }
const char *SDL_GetGPUDeviceDriver(SDL_GPUDevice *d) { return "webgpu"; }
bool SDL_ClaimWindowForGPUDevice(SDL_GPUDevice *d, SDL_Window *w) { surf = neo9_surface(inst, &w->w); return surf || n9_err("WebGPU cannot draw in the window"); }
void SDL_ReleaseWindowFromGPUDevice(SDL_GPUDevice *d, SDL_Window *w) { if (surf) wgpuSurfaceRelease(surf); surf = NULL; }
bool SDL_WindowSupportsGPUPresentMode(SDL_GPUDevice *d, SDL_Window *w, SDL_GPUPresentMode m) { return m != SDL_GPU_PRESENTMODE_MAILBOX; }
bool SDL_SetGPUSwapchainParameters(SDL_GPUDevice *d, SDL_Window *w, SDL_GPUSwapchainComposition c, SDL_GPUPresentMode m) { vsync = m == SDL_GPU_PRESENTMODE_VSYNC; return true; }
static bool has(WGPUFeatureName f) { return wgpuDeviceHasFeature(dev, f); }
bool SDL_GPUTextureSupportsFormat(SDL_GPUDevice *d, SDL_GPUTextureFormat f, SDL_GPUTextureType type, SDL_GPUTextureUsageFlags u) {
    const Fmt *x = fmt(f); if (!x || type == SDL_GPU_TEXTURETYPE_CUBE_ARRAY) return false;
    if (x->bw > 1) return u == SDL_GPU_TEXTUREUSAGE_SAMPLER && type != SDL_GPU_TEXTURETYPE_3D && has(x->f >= WGPUTextureFormat_ASTC4x4Unorm ? WGPUFeatureName_TextureCompressionASTC : WGPUFeatureName_TextureCompressionBC);
    if (x->depth) return !(u & 0x78) && type != SDL_GPU_TEXTURETYPE_3D;
    if (x->f == WGPUTextureFormat_RG11B10Ufloat && (u & SDL_GPU_TEXTUREUSAGE_COLOR_TARGET) && !has(WGPUFeatureName_RG11B10UfloatRenderable)) return false;
    if (u & 0x78) {                                   /* 計算シェーダーなどから読み書きできる形式 */
        bool base = x->f == WGPUTextureFormat_RGBA8Unorm || x->f == WGPUTextureFormat_RGBA8Uint || x->f == WGPUTextureFormat_RGBA16Float || x->f == WGPUTextureFormat_R32Float || x->f == WGPUTextureFormat_R32Uint || x->f == WGPUTextureFormat_RG32Float || x->f == WGPUTextureFormat_RGBA32Float;
        if (x->f == WGPUTextureFormat_RGBA8UnormSrgb || x->f == WGPUTextureFormat_BGRA8Unorm) return false; if (!base && !has(WGPUFeatureName_TextureFormatsTier1)) return false;
        if ((u & SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE) && x->f != WGPUTextureFormat_R32Float && x->f != WGPUTextureFormat_R32Uint && !has(WGPUFeatureName_TextureFormatsTier2)) return false;
    }
    return true;
}

/* ----- 命令の束 ----- 途中で表や絵を書きかえるときは、そこまでを先に出して順番を守る */
#define PAGE (1 << 20)
typedef struct Page { struct Page *next; WGPUBuffer b; Uint8 *d; int at; } Page; static Page *pages, *page;
static struct { Uint8 d[4096 * 2]; Uint8 *big; int n; Page *pg; int off; bool dirty; } uni[3][4];
static WGPUCommandEncoder enc(SDL_GPUCommandBuffer *c) { if (!c->e) c->e = wgpuDeviceCreateCommandEncoder(dev, NULL); c->dirty = true; return c->e; }
static void flush(SDL_GPUCommandBuffer *c) {
    if (!c->e) return;
    for (Page *p = pages; p; p = p->next) if (p->at) { wgpuQueueWriteBuffer(q, p->b, 0, p->d, p->at); p->at = 0; } page = pages; for (int i = 0; i < 12; i++) uni[i / 4][i % 4].dirty = true;
    WGPUCommandBuffer b = wgpuCommandEncoderFinish(c->e, NULL); wgpuQueueSubmit(q, 1, &b); wgpuCommandBufferRelease(b); wgpuCommandEncoderRelease(c->e); c->e = NULL; c->dirty = false;
}
SDL_GPUCommandBuffer *SDL_AcquireGPUCommandBuffer(SDL_GPUDevice *d) { return calloc(1, sizeof(SDL_GPUCommandBuffer)); }
static void ondown(WGPUMapAsyncStatus s, WGPUStringView m, void *a, void *b) {
    Down *d = a; SDL_GPUFence *f = b;
    if (s == WGPUMapAsyncStatus_Success && !d->t->gone) { const Uint8 *p = wgpuBufferGetConstMappedRange(d->b, 0, d->n); if (p) p += d->skip; if (p) for (Uint32 z = 0; z < d->layers; z++) for (Uint32 y = 0; y < d->rows; y++) memcpy(d->t->p + d->off + (size_t)(z * d->ih + y) * d->row, p + (size_t)(z * d->rows + y) * d->srow, d->row < d->srow ? d->row : d->srow); }
    wgpuBufferUnmap(d->b); wgpuBufferDestroy(d->b); wgpuBufferRelease(d->b); if (!--d->t->refs && d->t->gone) free(d->t); free(d); f->left--; if (!f->left && !f->refs) free(f);
}
static void onwork(WGPUQueueWorkDoneStatus s, WGPUStringView m, void *a, void *b) { SDL_GPUFence *f = a; f->left--; if (!f->left && !f->refs) free(f); }
static SDL_GPUFence *submit(SDL_GPUCommandBuffer *c, bool fence) {
    flush(c); SDL_GPUFence *f = NULL;
    if (fence || c->down) { f = calloc(1, sizeof *f); f->refs = fence; f->left = 1; for (Down *d = c->down, *n; d; d = n) { n = d->next; f->left++; wgpuBufferMapAsync(d->b, WGPUMapMode_Read, 0, d->n, (WGPUBufferMapCallbackInfo){ .mode = WGPUCallbackMode_AllowProcessEvents, .callback = ondown, .userdata1 = d, .userdata2 = f }); } wgpuQueueOnSubmittedWorkDone(q, (WGPUQueueWorkDoneCallbackInfo){ .mode = WGPUCallbackMode_AllowProcessEvents, .callback = onwork, .userdata1 = f }); }
    if (c->surf) { wgpuTextureRelease(c->surf); wgpuSurfacePresent(surf); n9_audio(); } free(c); pump(); return f;
}
bool SDL_SubmitGPUCommandBuffer(SDL_GPUCommandBuffer *c) { submit(c, false); return true; }
SDL_GPUFence *SDL_SubmitGPUCommandBufferAndAcquireFence(SDL_GPUCommandBuffer *c) { return submit(c, true); }
bool SDL_CancelGPUCommandBuffer(SDL_GPUCommandBuffer *c) { if (c->e) wgpuCommandEncoderRelease(c->e); free(c); return true; }
bool SDL_QueryGPUFence(SDL_GPUDevice *d, SDL_GPUFence *f) { pump(); return !f->left; }
bool SDL_WaitForGPUFences(SDL_GPUDevice *d, bool all, SDL_GPUFence *const *f, Uint32 n) { for (int k = 0;; k++) { Uint32 done = 0; pump(); for (Uint32 i = 0; i < n; i++) done += !f[i]->left; if (all ? done == n : done > 0) return true; if (k > 200) F_Sleep(.2); if ((k & 63) == 63) n9_audio(); } }
void SDL_ReleaseGPUFence(SDL_GPUDevice *d, SDL_GPUFence *f) { if (f) { f->refs = 0; if (!f->left) free(f); } }
bool SDL_WaitForGPUIdle(SDL_GPUDevice *d) { SDL_GPUFence *f = submit(SDL_AcquireGPUCommandBuffer(d), true); SDL_WaitForGPUFences(d, true, &f, 1); SDL_ReleaseGPUFence(d, f); return true; }

/* ----- バッファー ----- */
static WGPUBuffer mkbuf(Uint32 n, WGPUBufferUsage u) { return wgpuDeviceCreateBuffer(dev, &(WGPUBufferDescriptor){ .size = n, .usage = u }); }
static void forget(const void *b);
SDL_GPUBuffer *SDL_CreateGPUBuffer(SDL_GPUDevice *d, const SDL_GPUBufferCreateInfo *c) {
    WGPUBufferUsage u = WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst; if (c->usage & 1) u |= WGPUBufferUsage_Vertex; if (c->usage & 2) u |= WGPUBufferUsage_Index; if (c->usage & 4) u |= WGPUBufferUsage_Indirect; if (c->usage & 0x38) u |= WGPUBufferUsage_Storage;
    SDL_GPUBuffer *b = calloc(1, sizeof *b); b->size = c->size; b->room = (c->size + 15) & ~15u; b->b = mkbuf(b->room, u); return b;
}
void SDL_ReleaseGPUBuffer(SDL_GPUDevice *d, SDL_GPUBuffer *b) { if (!b) return; forget(b); wgpuBufferRelease(b->b); free(b); }
SDL_GPUTransferBuffer *SDL_CreateGPUTransferBuffer(SDL_GPUDevice *d, const SDL_GPUTransferBufferCreateInfo *c) { SDL_GPUTransferBuffer *t = calloc(1, sizeof *t + c->size + 16); if (!t) { n9_err("out of memory"); return NULL; } t->size = c->size; return t; }
void SDL_ReleaseGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t) { if (!t) return; if (t->refs) t->gone = true; else free(t); }
void *SDL_MapGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t, bool cycle) { return t->p; }
void SDL_UnmapGPUTransferBuffer(SDL_GPUDevice *d, SDL_GPUTransferBuffer *t) {}
SDL_GPUCopyPass *SDL_BeginGPUCopyPass(SDL_GPUCommandBuffer *c) { cpy.c = c; return &cpy; }
void SDL_EndGPUCopyPass(SDL_GPUCopyPass *c) {}
void SDL_UploadToGPUBuffer(SDL_GPUCopyPass *c, const SDL_GPUTransferBufferLocation *s, const SDL_GPUBufferRegion *r, bool cycle) {
    Uint8 *p = s->transfer_buffer->p + s->offset; Uint32 o = r->offset, n = r->size, a = o & 3, e = (o + n) & 3; if (c->c->dirty) flush(c->c);
    if (!a && (!e || o + n == r->buffer->size)) { Uint8 keep[4]; Uint32 z = (4 - e) & 3; if (e) { memcpy(keep, p + n, z); memset(p + n, 0, z); } wgpuQueueWriteBuffer(q, r->buffer->b, o, p, n + z * (e != 0)); if (e) memcpy(p + n, keep, z); return; }
    /* WebGPU は 4 バイトずつしか書けないので、端の 4 バイトは先に読む */
    SDL_GPUCommandBuffer *k = SDL_AcquireGPUCommandBuffer(NULL); SDL_GPUTransferBuffer *t = SDL_CreateGPUTransferBuffer(NULL, &(SDL_GPUTransferBufferCreateInfo){ .size = n + 8 }); SDL_GPUCopyPass cc = { k }; Uint32 o4 = o - a, n4 = (a + n + 3) & ~3u;
    SDL_DownloadFromGPUBuffer(&cc, &(SDL_GPUBufferRegion){ r->buffer, o4, n4 }, &(SDL_GPUTransferBufferLocation){ t, 0 }); SDL_GPUFence *f = submit(k, true); SDL_WaitForGPUFences(NULL, true, &f, 1); SDL_ReleaseGPUFence(NULL, f); memcpy(t->p + a, p, n); wgpuQueueWriteBuffer(q, r->buffer->b, o4, t->p, n4); SDL_ReleaseGPUTransferBuffer(NULL, t);
}
static Down *down(SDL_GPUCommandBuffer *c, SDL_GPUTransferBuffer *t, Uint32 off, Uint32 n) { Down *d = calloc(1, sizeof *d); d->t = t; t->refs++; d->off = off; d->n = (n + 3) & ~3u; d->b = mkbuf(d->n, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst); d->next = c->down; c->down = d; return d; }
void SDL_DownloadFromGPUBuffer(SDL_GPUCopyPass *c, const SDL_GPUBufferRegion *r, const SDL_GPUTransferBufferLocation *t) {
    Uint32 a = r->offset & 3; Down *d = down(c->c, t->transfer_buffer, t->offset, r->size + a); d->rows = d->layers = d->ih = 1; d->row = r->size; d->srow = d->n; d->skip = a; wgpuCommandEncoderCopyBufferToBuffer(enc(c->c), r->buffer->b, r->offset - a, d->b, 0, d->n);
}
void SDL_CopyGPUBufferToBuffer(SDL_GPUCopyPass *c, const SDL_GPUBufferLocation *s, const SDL_GPUBufferLocation *t, Uint32 n, bool cycle) {
    if (s->buffer == t->buffer) { WGPUBuffer b = mkbuf((n + 3) & ~3u, WGPUBufferUsage_CopySrc | WGPUBufferUsage_CopyDst); wgpuCommandEncoderCopyBufferToBuffer(enc(c->c), s->buffer->b, s->offset, b, 0, (n + 3) & ~3u); wgpuCommandEncoderCopyBufferToBuffer(enc(c->c), b, 0, t->buffer->b, t->offset, (n + 3) & ~3u); wgpuBufferRelease(b); return; }
    wgpuCommandEncoderCopyBufferToBuffer(enc(c->c), s->buffer->b, s->offset, t->buffer->b, t->offset, (n + 3) & ~3u);
}

/* ----- 絵 ----- */
SDL_GPUTexture *SDL_CreateGPUTexture(SDL_GPUDevice *d, const SDL_GPUTextureCreateInfo *c) {
    const Fmt *f = fmt(c->format); if (!f) { n9_err("texture format not supported"); return NULL; } int ms = c->sample_count ? 4 : 1; WGPUTextureUsage u = ms > 1 ? 0 : WGPUTextureUsage_CopySrc | WGPUTextureUsage_CopyDst;
    if (c->usage & SDL_GPU_TEXTUREUSAGE_SAMPLER) u |= WGPUTextureUsage_TextureBinding; if (c->usage & 6) u |= WGPUTextureUsage_RenderAttachment; if (c->usage & 0x78) u |= WGPUTextureUsage_StorageBinding;
    SDL_GPUTexture *t = calloc(1, sizeof *t); *t = (SDL_GPUTexture){ .f = f, .format = c->format, .type = c->type, .w = c->width, .h = c->height, .d = c->layer_count_or_depth, .mips = c->num_levels, .samples = ms };
    t->t = wgpuDeviceCreateTexture(dev, &(WGPUTextureDescriptor){ .usage = u, .dimension = c->type == SDL_GPU_TEXTURETYPE_3D ? WGPUTextureDimension_3D : WGPUTextureDimension_2D, .size = { t->w, t->h, t->d }, .format = f->f, .mipLevelCount = t->mips, .sampleCount = ms }); return t;
}
void SDL_ReleaseGPUTexture(SDL_GPUDevice *d, SDL_GPUTexture *t) { if (!t) return; forget(t); for (View *v = t->v, *n; v; v = n) { n = v->next; wgpuTextureViewRelease(v->v); free(v); } wgpuTextureRelease(t->t); free(t); }
enum { V_ALL, V_ONE, V_3D };
static WGPUTextureView view(SDL_GPUTexture *t, int kind, int mip, int layer) {        /* 一度作った見方は、とっておく */
    for (View *v = t->v; v; v = v->next) if (v->kind == kind && v->mip == mip && v->layer == layer) return v->v;
    static const WGPUTextureViewDimension D[] = { WGPUTextureViewDimension_2D, WGPUTextureViewDimension_2DArray, WGPUTextureViewDimension_3D, WGPUTextureViewDimension_Cube }; bool d3 = t->type == SDL_GPU_TEXTURETYPE_3D;
    WGPUTextureViewDescriptor d = { .format = t->f->f, .dimension = kind == V_ONE ? (d3 ? WGPUTextureViewDimension_3D : WGPUTextureViewDimension_2D) : D[t->type], .baseMipLevel = kind ? mip : 0, .mipLevelCount = kind ? 1 : t->mips, .baseArrayLayer = kind && !d3 ? layer : 0, .arrayLayerCount = kind || d3 ? 1 : t->type == SDL_GPU_TEXTURETYPE_CUBE ? 6 : t->d, .aspect = kind == V_ALL && t->f->depth == 2 ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All };
    View *v = malloc(sizeof *v); *v = (View){ t->v, wgpuTextureCreateView(t->t, &d), kind, mip, layer }; t->v = v; return v->v;
}
static WGPUTexelCopyTextureInfo loc(SDL_GPUTexture *t, int mip, int layer, int x, int y, int z) { return (WGPUTexelCopyTextureInfo){ .texture = t->t, .mipLevel = mip, .origin = { x, y, t->type == SDL_GPU_TEXTURETYPE_3D ? z : layer } }; }
void SDL_UploadToGPUTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureTransferInfo *s, const SDL_GPUTextureRegion *r, bool cycle) {
    SDL_GPUTexture *t = r->texture; const Fmt *f = t->f; if (c->c->dirty) flush(c->c); Uint32 w = s->pixels_per_row ? s->pixels_per_row : r->w, h = s->rows_per_layer ? s->rows_per_layer : r->h, row = (w + f->bw - 1) / f->bw * f->size, rows = (h + f->bh - 1) / f->bh; WGPUTexelCopyTextureInfo l = loc(t, r->mip_level, r->layer, r->x, r->y, r->z); WGPUExtent3D z = { (r->w + f->bw - 1) / f->bw * f->bw, (r->h + f->bh - 1) / f->bh * f->bh, r->d };
    wgpuQueueWriteTexture(q, &l, s->transfer_buffer->p + s->offset, row * rows * r->d, &(WGPUTexelCopyBufferLayout){ 0, row, rows }, &z);
}
void SDL_DownloadFromGPUTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureRegion *r, const SDL_GPUTextureTransferInfo *o) {
    SDL_GPUTexture *t = r->texture; Uint32 row = r->w * t->f->size, s = (row + 255) & ~255u; Down *d = down(c->c, o->transfer_buffer, o->offset, s * r->h * r->d); d->rows = r->h; d->layers = r->d; d->srow = s; d->row = o->pixels_per_row ? o->pixels_per_row * t->f->size : row; d->ih = o->rows_per_layer ? o->rows_per_layer : r->h; if (d->row > row) d->row = row;
    WGPUTexelCopyTextureInfo l = loc(t, r->mip_level, r->layer, r->x, r->y, r->z); wgpuCommandEncoderCopyTextureToBuffer(enc(c->c), &l, &(WGPUTexelCopyBufferInfo){ { 0, s, r->h }, d->b }, &(WGPUExtent3D){ r->w, r->h, r->d });
}
void SDL_CopyGPUTextureToTexture(SDL_GPUCopyPass *c, const SDL_GPUTextureLocation *s, const SDL_GPUTextureLocation *t, Uint32 w, Uint32 h, Uint32 d, bool cycle) { WGPUTexelCopyTextureInfo a = loc(s->texture, s->mip_level, s->layer, s->x, s->y, s->z), b = loc(t->texture, t->mip_level, t->layer, t->x, t->y, t->z); wgpuCommandEncoderCopyTextureToTexture(enc(c->c), &a, &b, &(WGPUExtent3D){ w, h, d }); }
/* 大きさや形式を変えて写す。縮めた絵 (mip) も、これで作る */
static const char *BLIT = "@group(0) @binding(0) var t: texture_2d<f32>; @group(0) @binding(1) var s: sampler; @group(0) @binding(2) var<uniform> r: vec4f; struct V { @builtin(position) p: vec4f, @location(0) u: vec2f }\n@vertex fn vs(@builtin(vertex_index) i: u32) -> V { let q = vec2f(f32(i & 1u), f32(i >> 1u)) * 2.0; return V(vec4f(q.x * 2.0 - 1.0, 1.0 - q.y * 2.0, 0.0, 1.0), r.xy + q * r.zw); }\n@fragment fn fs(v: V) -> @location(0) vec4f { return textureSampleLevel(t, s, v.u, 0.0); }";
static struct { WGPUTextureFormat f; WGPURenderPipeline p; WGPUBindGroupLayout l; } bp[12]; static WGPUShaderModule bm; static WGPUSampler bs[2];
static WGPUShaderModule wgsl(const char *s) { WGPUShaderSourceWGSL w = { { 0, WGPUSType_ShaderSourceWGSL }, SV(s) }; return wgpuDeviceCreateShaderModule(dev, &(WGPUShaderModuleDescriptor){ .nextInChain = &w.chain }); }
static void blit(SDL_GPUCommandBuffer *c, WGPUTextureView from, WGPUTextureView to, WGPUTextureFormat f, const float r[4], const int v[4], bool clear, bool lin) {
    int i = 0; while (i < 11 && bp[i].p && bp[i].f != f) i++;
    if (!bp[i].p || bp[i].f != f) { if (!bm) { bm = wgsl(BLIT); for (int k = 0; k < 2; k++) bs[k] = wgpuDeviceCreateSampler(dev, &(WGPUSamplerDescriptor){ .addressModeU = WGPUAddressMode_ClampToEdge, .addressModeV = WGPUAddressMode_ClampToEdge, .addressModeW = WGPUAddressMode_ClampToEdge, .magFilter = k ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest, .minFilter = k ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest, .mipmapFilter = WGPUMipmapFilterMode_Nearest, .lodMaxClamp = 32, .maxAnisotropy = 1 }); }
        WGPUColorTargetState ct = { .format = f, .writeMask = WGPUColorWriteMask_All }; WGPUFragmentState fs = { .module = bm, .entryPoint = SV("fs"), .targetCount = 1, .targets = &ct }; bp[i].f = f; bp[i].p = wgpuDeviceCreateRenderPipeline(dev, &(WGPURenderPipelineDescriptor){ .vertex = { .module = bm, .entryPoint = SV("vs") }, .primitive.topology = WGPUPrimitiveTopology_TriangleList, .multisample = { .count = 1, .mask = ~0u }, .fragment = &fs }); bp[i].l = wgpuRenderPipelineGetBindGroupLayout(bp[i].p, 0); }
    WGPUBuffer u = mkbuf(16, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst); wgpuQueueWriteBuffer(q, u, 0, r, 16); WGPUBindGroupEntry e[3] = { { .binding = 0, .textureView = from }, { .binding = 1, .sampler = bs[lin] }, { .binding = 2, .buffer = u, .size = 16 } };
    WGPUBindGroup g = wgpuDeviceCreateBindGroup(dev, &(WGPUBindGroupDescriptor){ .layout = bp[i].l, .entryCount = 3, .entries = e }); WGPURenderPassColorAttachment ca = { .view = to, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED, .loadOp = clear ? WGPULoadOp_Clear : WGPULoadOp_Load, .storeOp = WGPUStoreOp_Store };
    WGPURenderPassEncoder p = wgpuCommandEncoderBeginRenderPass(enc(c), &(WGPURenderPassDescriptor){ .colorAttachmentCount = 1, .colorAttachments = &ca }); wgpuRenderPassEncoderSetPipeline(p, bp[i].p); wgpuRenderPassEncoderSetBindGroup(p, 0, g, 0, NULL); wgpuRenderPassEncoderSetViewport(p, v[0], v[1], v[2], v[3], 0, 1); wgpuRenderPassEncoderSetScissorRect(p, v[0], v[1], v[2], v[3]); wgpuRenderPassEncoderDraw(p, 3, 1, 0, 0); wgpuRenderPassEncoderEnd(p); wgpuRenderPassEncoderRelease(p); wgpuBindGroupRelease(g); wgpuBufferRelease(u);
}
void SDL_BlitGPUTexture(SDL_GPUCommandBuffer *c, const SDL_GPUBlitInfo *b) {
    const SDL_GPUBlitRegion *s = &b->source, *t = &b->destination; SDL_GPUTexture *a = s->texture, *z = t->texture; bool sw_ = z->swap; WGPUTextureFormat zf = sw_ ? WGPUTextureFormat_RGBA8Unorm : z->f->f; WGPUTexture zt = sw_ ? c->surf : z->t; if (!zt) return;
    if (s->w == t->w && s->h == t->h && a->f->f == zf && !b->flip_mode) { WGPUTexelCopyTextureInfo x = loc(a, s->mip_level, s->layer_or_depth_plane, s->x, s->y, s->layer_or_depth_plane), y = { .texture = zt, .mipLevel = t->mip_level, .origin = { t->x, t->y, sw_ ? 0 : t->layer_or_depth_plane } }; wgpuCommandEncoderCopyTextureToTexture(enc(c), &x, &y, &(WGPUExtent3D){ s->w, s->h, 1 }); return; }
    float w = a->w >> s->mip_level, h = a->h >> s->mip_level; if (w < 1) w = 1; if (h < 1) h = 1; float r[4] = { s->x / w, s->y / h, s->w / w, s->h / h }; if (b->flip_mode & SDL_FLIP_HORIZONTAL) { r[0] += r[2]; r[2] = -r[2]; } if (b->flip_mode & SDL_FLIP_VERTICAL) { r[1] += r[3]; r[3] = -r[3]; }
    int v[4] = { t->x, t->y, t->w, t->h }; WGPUTextureView tv = sw_ ? wgpuTextureCreateView(zt, NULL) : view(z, V_ONE, t->mip_level, t->layer_or_depth_plane); blit(c, view(a, V_ONE, s->mip_level, s->layer_or_depth_plane), tv, zf, r, v, b->load_op == SDL_GPU_LOADOP_CLEAR, b->filter == SDL_GPU_FILTER_LINEAR); if (sw_) wgpuTextureViewRelease(tv);
}
void SDL_GenerateMipmapsForGPUTexture(SDL_GPUCommandBuffer *c, SDL_GPUTexture *t) {
    if (t->type == SDL_GPU_TEXTURETYPE_3D) { n9_err("mips of 3D textures are not available on WebGPU"); fprintf(stderr, "gfx: mips of 3D textures are not made\n"); return; } int n = t->type == SDL_GPU_TEXTURETYPE_CUBE ? 6 : t->d; static const float r[4] = { 0, 0, 1, 1 };
    for (int l = 0; l < n; l++) for (int m = 1; m < t->mips; m++) { int w = t->w >> m, h = t->h >> m, v[4] = { 0, 0, w ? w : 1, h ? h : 1 }; blit(c, view(t, V_ONE, m - 1, l), view(t, V_ONE, m, l), t->f->f, r, v, true, true); }
}

/* ----- サンプラー ----- */
SDL_GPUSampler *SDL_CreateGPUSampler(SDL_GPUDevice *d, const SDL_GPUSamplerCreateInfo *c) {
    static const WGPUAddressMode W[] = { WGPUAddressMode_Repeat, WGPUAddressMode_MirrorRepeat, WGPUAddressMode_ClampToEdge }; SDL_GPUSampler *s = calloc(1, sizeof *s); s->linear = c->min_filter || c->mag_filter || c->mipmap_mode;
    for (int i = 0; i < 2; i++) { int a = !i && c->min_filter, b = !i && c->mag_filter, m = !i && c->mipmap_mode; WGPUSampler x = wgpuDeviceCreateSampler(dev, &(WGPUSamplerDescriptor){ .addressModeU = W[c->address_mode_u], .addressModeV = W[c->address_mode_v], .addressModeW = W[c->address_mode_w], .minFilter = a + 1, .magFilter = b + 1, .mipmapFilter = m + 1, .lodMinClamp = c->min_lod, .lodMaxClamp = c->max_lod < c->min_lod ? c->min_lod : c->max_lod > 1000 ? 1000 : c->max_lod, .compare = c->enable_compare ? (WGPUCompareFunction)c->compare_op : 0, .maxAnisotropy = c->enable_anisotropy && a && b && m && c->max_anisotropy > 1 ? (Uint16)c->max_anisotropy : 1 }); if (i) s->flat = x; else s->s = x; }
    return s;
}
void SDL_ReleaseGPUSampler(SDL_GPUDevice *d, SDL_GPUSampler *s) { if (!s) return; forget(s); wgpuSamplerRelease(s->s); wgpuSamplerRelease(s->flat); free(s); }

/* ----- シェーダー ----- WGSL の宣言 (@group(g) @binding(b) var...: 型) を読んで、つなぎ方の表を作る */
static bool shader(SDL_GPUShader *s, const void *code, size_t n, int stage) {
    char *z = malloc(n + 80), *w; memcpy(z, code, n); z[n] = 0; w = strstr(z, "\n//WGSL\n"); if (strncmp(z, "//neo9", 6) || !w || !strstr(w, "fn ")) { n9_err("this shader has no WGSL: %.300s", w ? w + 8 : "compile the program with goose on neo9"); free(z); return false; } w += 8;
    s->stage = stage; s->n = 0;
    for (char *p = w; (p = strstr(p, "@group(")) && s->n < 40; p++) {
        Bind b = { 0 }; char k[40] = "", ty[80] = ""; if (sscanf(p, "@group(%d) @binding(%d)", &b.g, &b.b) != 2) continue; char *v = strstr(p, "var"), *c = v ? strchr(v, ':') : NULL; if (!c) continue; if (v[3] == '<') sscanf(v + 4, "%39[^>]", k); sscanf(c + 1, " %79[^;]", ty);
        if (!strncmp(k, "uniform", 7)) b.k = 'u'; else if (!strncmp(k, "storage", 7)) { b.k = 's'; b.acc = strstr(k, "read_write") ? 2 : 1; } else if (!strcmp(ty, "sampler")) b.k = 'p'; else if (!strcmp(ty, "sampler_comparison")) { b.k = 'p'; b.acc = 1; }
        else { bool st = !strncmp(ty, "texture_storage_", 16); char *x = strstr(ty, "_2d") ? strstr(ty, "_2d") : strstr(ty, "_3d") ? strstr(ty, "_3d") : strstr(ty, "_cube"); if (!x) continue; b.k = st ? 'i' : 't'; b.dim = !strncmp(x, "_2d_array", 9) ? WGPUTextureViewDimension_2DArray : !strncmp(x, "_2d", 3) ? WGPUTextureViewDimension_2D : x[1] == '3' ? WGPUTextureViewDimension_3D : WGPUTextureViewDimension_Cube;
            if (st) { static const struct { const char *n; WGPUTextureFormat f; } F[] = { { "rgba8unorm", WGPUTextureFormat_RGBA8Unorm }, { "rgba8uint", WGPUTextureFormat_RGBA8Uint }, { "rgba16float", WGPUTextureFormat_RGBA16Float }, { "rgba32float", WGPUTextureFormat_RGBA32Float }, { "r32float", WGPUTextureFormat_R32Float }, { "r32uint", WGPUTextureFormat_R32Uint }, { "rg32float", WGPUTextureFormat_RG32Float }, { "r8unorm", WGPUTextureFormat_R8Unorm }, { "rg8unorm", WGPUTextureFormat_RG8Unorm }, { "r16float", WGPUTextureFormat_R16Float }, { "rg16float", WGPUTextureFormat_RG16Float }, { "rgb10a2unorm", WGPUTextureFormat_RGB10A2Unorm }, { "rg11b10ufloat", WGPUTextureFormat_RG11B10Ufloat } }; char *l = strchr(ty, '<') + 1; for (int i = 0; i < 13; i++) { size_t n = strlen(F[i].n); if (!strncmp(l, F[i].n, n) && l[n] == ',') b.f = F[i].f; } b.acc = strstr(l, "read_write") ? WGPUStorageTextureAccess_ReadWrite : strstr(l, "write") ? WGPUStorageTextureAccess_WriteOnly : WGPUStorageTextureAccess_ReadOnly; }
            else b.st = strstr(ty, "_depth_") ? WGPUTextureSampleType_Depth : strstr(ty, "u32") ? WGPUTextureSampleType_Uint : strstr(ty, "i32") ? WGPUTextureSampleType_Sint : WGPUTextureSampleType_Float; }
        s->b[s->n++] = b;
    }
    /* 分かれ道の中で絵を読むシェーダーも、ほかの方式と同じように通す */
    char *full = malloc(strlen(w) + 60); sprintf(full, "diagnostic(off, derivative_uniformity);\n%s", w); s->m = wgsl(full); free(full); free(z); return true;
}
SDL_GPUShader *SDL_CreateGPUShader(SDL_GPUDevice *d, const SDL_GPUShaderCreateInfo *c) { SDL_GPUShader *s = calloc(1, sizeof *s); if (!shader(s, c->code, c->code_size, c->stage)) { free(s); return NULL; } s->ns = c->num_samplers; s->nt = c->num_storage_textures; s->nb = c->num_storage_buffers; s->nu = c->num_uniform_buffers; return s; }
void SDL_ReleaseGPUShader(SDL_GPUDevice *d, SDL_GPUShader *s) { if (s) { wgpuShaderModuleRelease(s->m); free(s); } }
static Layout *layout(const Bind *b, int n, WGPUShaderStage stage[4]) {
    for (Layout *l = layouts; l; l = l->next) if (l->n == n && !memcmp(l->b, b, n * sizeof *b)) return l;
    Layout *l = calloc(1, sizeof *l); l->n = n; memcpy(l->b, b, n * sizeof *b);
    for (int g = 0; g < 4; g++) { WGPUBindGroupLayoutEntry e[40]; int k = 0; memset(e, 0, sizeof e);
        for (int i = 0; i < n; i++) if (b[i].g == g) { e[k].binding = b[i].b; e[k].visibility = stage[g]; switch (b[i].k) { case 'u': e[k].buffer.type = WGPUBufferBindingType_Uniform; e[k].buffer.hasDynamicOffset = 1; break; case 's': e[k].buffer.type = b[i].acc == 2 ? WGPUBufferBindingType_Storage : WGPUBufferBindingType_ReadOnlyStorage; break; case 'p': e[k].sampler.type = b[i].acc == 1 ? WGPUSamplerBindingType_Comparison : b[i].acc == 2 ? WGPUSamplerBindingType_NonFiltering : WGPUSamplerBindingType_Filtering; break; case 't': e[k].texture.sampleType = b[i].st; e[k].texture.viewDimension = b[i].dim; break; case 'i': e[k].storageTexture.access = b[i].acc; e[k].storageTexture.format = b[i].f; e[k].storageTexture.viewDimension = b[i].dim; break; } k++; }
        l->g[g] = wgpuDeviceCreateBindGroupLayout(dev, &(WGPUBindGroupLayoutDescriptor){ .entryCount = k, .entries = e }); }
    l->l = wgpuDeviceCreatePipelineLayout(dev, &(WGPUPipelineLayoutDescriptor){ .bindGroupLayoutCount = stage[3] ? 4 : 3, .bindGroupLayouts = l->g }); l->next = layouts; return layouts = l;
}

/* ----- パイプライン ----- */
static WGPUBlendFactor bf(SDL_GPUBlendFactor f) { static const Uint8 T[] = { 1, 1, 2, 3, 4, 7, 8, 5, 6, 9, 10, 12, 13, 11 }; return T[f]; }
static WGPUBlendOperation bo(SDL_GPUBlendOp o) { return o ? (WGPUBlendOperation)o : WGPUBlendOperation_Add; }
static WGPUStencilFaceState sf(const SDL_GPUStencilOpState *s) { static const WGPUStencilOperation O[] = { 1, 1, 2, 3, 5, 6, 4, 7, 8 }; return (WGPUStencilFaceState){ s->compare_op ? (WGPUCompareFunction)s->compare_op : WGPUCompareFunction_Always, O[s->fail_op], O[s->depth_fail_op], O[s->pass_op] }; }
static WGPUVertexFormat vf(SDL_GPUVertexElementFormat f) { static const WGPUVertexFormat T[] = { 0, WGPUVertexFormat_Sint32, WGPUVertexFormat_Sint32x2, WGPUVertexFormat_Sint32x3, WGPUVertexFormat_Sint32x4, WGPUVertexFormat_Uint32, WGPUVertexFormat_Uint32x2, WGPUVertexFormat_Uint32x3, WGPUVertexFormat_Uint32x4, WGPUVertexFormat_Float32, WGPUVertexFormat_Float32x2, WGPUVertexFormat_Float32x3, WGPUVertexFormat_Float32x4, WGPUVertexFormat_Sint8x2, WGPUVertexFormat_Sint8x4, WGPUVertexFormat_Uint8x2, WGPUVertexFormat_Uint8x4, WGPUVertexFormat_Snorm8x2, WGPUVertexFormat_Snorm8x4, WGPUVertexFormat_Unorm8x2, WGPUVertexFormat_Unorm8x4, WGPUVertexFormat_Sint16x2, WGPUVertexFormat_Sint16x4, WGPUVertexFormat_Uint16x2, WGPUVertexFormat_Uint16x4, WGPUVertexFormat_Snorm16x2, WGPUVertexFormat_Snorm16x4, WGPUVertexFormat_Unorm16x2, WGPUVertexFormat_Unorm16x4, WGPUVertexFormat_Float16x2, WGPUVertexFormat_Float16x4 }; return T[f]; }
static Var *variant(SDL_GPUGraphicsPipeline *p, Uint32 mask, int strip) {
    for (Var *v = p->var; v; v = v->next) if (v->mask == mask && v->strip == strip) return v;
    Bind b[40]; memset(b, 0, sizeof b); int n = 0; for (int i = 0; i < p->v->n && n < 40; i++) b[n++] = p->v->b[i]; for (int i = 0; i < p->f->n && n < 40; i++) b[n++] = p->f->b[i];
    for (int i = 0; i < n; i++) if (mask >> ((b[i].g == 2) * 16 + b[i].b % 100) & 1) { if (b[i].k == 't' && b[i].st == WGPUTextureSampleType_Float) b[i].st = WGPUTextureSampleType_UnfilterableFloat; if (b[i].k == 'p' && !b[i].acc) b[i].acc = 2; }
    Var *v = calloc(1, sizeof *v); v->mask = mask; v->strip = strip; v->l = layout(b, n, (WGPUShaderStage[]){ WGPUShaderStage_Vertex, WGPUShaderStage_Vertex, WGPUShaderStage_Fragment, WGPUShaderStage_Fragment }); p->prim.stripIndexFormat = strip;
    WGPUFragmentState fs = { .module = p->f->m, .entryPoint = SV("main"), .targetCount = p->nct, .targets = p->ct }; v->p = wgpuDeviceCreateRenderPipeline(dev, &(WGPURenderPipelineDescriptor){ .layout = v->l->l, .vertex = { .module = p->v->m, .entryPoint = SV("main"), .bufferCount = p->nvb, .buffers = p->vb }, .primitive = p->prim, .depthStencil = p->hasds ? &p->ds : NULL, .multisample = p->ms, .fragment = &fs }); v->next = p->var; return p->var = v;
}
SDL_GPUGraphicsPipeline *SDL_CreateGPUGraphicsPipeline(SDL_GPUDevice *d, const SDL_GPUGraphicsPipelineCreateInfo *c) {
    static const WGPUPrimitiveTopology P[] = { WGPUPrimitiveTopology_TriangleList, WGPUPrimitiveTopology_TriangleStrip, WGPUPrimitiveTopology_LineList, WGPUPrimitiveTopology_LineStrip, WGPUPrimitiveTopology_PointList }; SDL_GPUGraphicsPipeline *p = calloc(1, sizeof *p); p->v = c->vertex_shader; p->f = c->fragment_shader; const SDL_GPURasterizerState *r = &c->rasterizer_state; bool tri = c->primitive_type <= SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
    p->prim = (WGPUPrimitiveState){ .topology = P[c->primitive_type], .frontFace = r->front_face == SDL_GPU_FRONTFACE_CLOCKWISE ? WGPUFrontFace_CW : WGPUFrontFace_CCW, .cullMode = r->cull_mode == SDL_GPU_CULLMODE_NONE ? WGPUCullMode_None : r->cull_mode == SDL_GPU_CULLMODE_FRONT ? WGPUCullMode_Front : WGPUCullMode_Back }; p->ms = (WGPUMultisampleState){ .count = c->multisample_state.sample_count ? 4 : 1, .mask = ~0u };
    if (c->target_info.has_depth_stencil_target) { const SDL_GPUDepthStencilState *z = &c->depth_stencil_state; p->hasds = true; p->ds = (WGPUDepthStencilState){ .format = fmt(c->target_info.depth_stencil_format)->f, .depthWriteEnabled = z->enable_depth_write, .depthCompare = z->enable_depth_test ? (WGPUCompareFunction)z->compare_op : WGPUCompareFunction_Always, .stencilReadMask = z->compare_mask, .stencilWriteMask = z->write_mask, .depthBias = tri && r->enable_depth_bias ? (int)r->depth_bias_constant_factor : 0, .depthBiasSlopeScale = tri && r->enable_depth_bias ? r->depth_bias_slope_factor : 0 }; WGPUStencilFaceState keep = { WGPUCompareFunction_Always, WGPUStencilOperation_Keep, WGPUStencilOperation_Keep, WGPUStencilOperation_Keep }; p->ds.stencilFront = z->enable_stencil_test ? sf(&z->front_stencil_state) : keep; p->ds.stencilBack = z->enable_stencil_test ? sf(&z->back_stencil_state) : keep; }
    p->nct = c->target_info.num_color_targets; for (int i = 0; i < p->nct && i < 4; i++) { const SDL_GPUColorTargetBlendState *b = &c->target_info.color_target_descriptions[i].blend_state; p->bl[i] = (WGPUBlendState){ { bo(b->color_blend_op), bf(b->src_color_blendfactor), bf(b->dst_color_blendfactor) }, { bo(b->alpha_blend_op), bf(b->src_alpha_blendfactor), bf(b->dst_alpha_blendfactor) } }; p->ct[i] = (WGPUColorTargetState){ .format = fmt(c->target_info.color_target_descriptions[i].format)->f, .blend = b->enable_blend ? &p->bl[i] : NULL, .writeMask = b->enable_color_write_mask ? b->color_write_mask : WGPUColorWriteMask_All }; }
    const SDL_GPUVertexInputState *vi = &c->vertex_input_state; int at = 0; for (Uint32 i = 0; i < vi->num_vertex_buffers; i++) { const SDL_GPUVertexBufferDescription *b = vi->vertex_buffer_descriptions + i; WGPUVertexBufferLayout *l = &p->vb[b->slot]; if ((int)b->slot >= p->nvb) p->nvb = b->slot + 1; l->stepMode = b->input_rate ? WGPUVertexStepMode_Instance : WGPUVertexStepMode_Vertex; l->arrayStride = b->pitch; l->attributes = p->a + at; for (Uint32 k = 0; k < vi->num_vertex_attributes && at < 16; k++) { const SDL_GPUVertexAttribute *a = vi->vertex_attributes + k; if (a->buffer_slot == b->slot) { p->a[at++] = (WGPUVertexAttribute){ .format = vf(a->format), .offset = a->offset, .shaderLocation = a->location }; l->attributeCount++; } } }
    if (tri || !p->prim.stripIndexFormat) variant(p, 0, 0); return p;
}
static SDL_GPUGraphicsPipeline *pip; static SDL_GPUComputePipeline *cpip;
void SDL_ReleaseGPUGraphicsPipeline(SDL_GPUDevice *d, SDL_GPUGraphicsPipeline *p) { if (!p) return; if (pip == p) pip = NULL; for (Var *v = p->var, *n; v; v = n) { n = v->next; wgpuRenderPipelineRelease(v->p); free(v); } free(p); }

/* ----- つなぐもの ----- [0] 頂点 [1] 色 [2] 計算 */
static struct { SDL_GPUTexture *t; SDL_GPUSampler *s; } wt[3][16]; static SDL_GPUTexture *wi[3][8]; static SDL_GPUBuffer *wb[3][8]; static struct { SDL_GPUTexture *t; int mip, layer; } rwt[8]; static SDL_GPUBuffer *rwb[8]; static bool gd[4]; static Var *cur; static Layout *curl;
static SDL_GPUBuffer *ib; static Uint32 iboff; static bool ib32, ibset;
static void forget(const void *b) { for (int s = 0; s < 3; s++) { for (int i = 0; i < 16; i++) if (wt[s][i].t == b || (void *)wt[s][i].s == b) wt[s][i].t = NULL, wt[s][i].s = NULL; for (int i = 0; i < 8; i++) { if (wb[s][i] == b) wb[s][i] = NULL; if (wi[s][i] == b) wi[s][i] = NULL; } } if (ib == b) ib = NULL; }
static void clearbind(void) { memset(wt, 0, sizeof wt); memset(wi, 0, sizeof wi); memset(wb, 0, sizeof wb); memset(gd, 1, sizeof gd); cur = NULL; curl = NULL; ib = NULL; ibset = false; }
static void push(int s, Uint32 i, const void *d, Uint32 n) { if (i > 3) return; if (n > sizeof uni[s][i].d) uni[s][i].big = realloc(uni[s][i].big, n); memcpy(n > sizeof uni[s][i].d ? uni[s][i].big : uni[s][i].d, d, n); if (uni[s][i].n != (int)n) gd[s == 2 ? 2 : s * 2 + 1] = true; uni[s][i].n = n; uni[s][i].dirty = true; }
void SDL_PushGPUVertexUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) { push(0, i, d, n); }
void SDL_PushGPUFragmentUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) { push(1, i, d, n); }
void SDL_PushGPUComputeUniformData(SDL_GPUCommandBuffer *c, Uint32 i, const void *d, Uint32 n) { push(2, i, d, n); }
static void place(int s, int i) { int n = uni[s][i].n, m = (n + 15) & ~15; if (!uni[s][i].dirty) return; if (!page || page->at + m > PAGE) { Page *p = page ? page->next : pages; if (!p) { p = calloc(1, sizeof *p); p->d = calloc(1, PAGE); p->b = mkbuf(PAGE, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst); if (page) page->next = p; else pages = p; } page = p; } if (uni[s][i].pg != page) gd[s == 2 ? 2 : s * 2 + 1] = true; uni[s][i].pg = page; uni[s][i].off = page->at; memcpy(page->d + page->at, n > (int)sizeof uni[s][i].d ? uni[s][i].big : uni[s][i].d, n); page->at = (page->at + m + 255) & ~255; uni[s][i].dirty = false; }
/* 組 g の中身をそろえて、変わっていたらつなぎ直す */
static bool group(int g, int s, bool un, bool rw, const SDL_GPUShader *h, void (*set)(Uint32, WGPUBindGroup, size_t, const Uint32 *)) {
    static WGPUBindGroup held[4]; static Layout *hl[4]; Uint32 off[4]; int no = 0; bool ud = false;
    if (un) for (int i = 0; i < h->nu && i < 4; i++) { ud |= uni[s][i].dirty; place(s, i); }
    for (int b = 0; un && b < 4; b++) for (int i = 0; i < curl->n; i++) if (curl->b[i].g == g && curl->b[i].k == 'u' && curl->b[i].b == b) off[no++] = uni[s][b].off;
    if (gd[g] || hl[g] != curl) {
        WGPUBindGroupEntry e[40]; int k = 0; memset(e, 0, sizeof e);
        for (int i = 0; i < curl->n; i++) { const Bind *b = curl->b + i; if (b->g != g) continue; WGPUBindGroupEntry *x = &e[k++]; x->binding = b->b;
            switch (b->k) {
                case 'u': x->buffer = uni[s][b->b].pg ? uni[s][b->b].pg->b : NULL; x->size = (uni[s][b->b].n + 15) & ~15; if (!x->buffer) return false; break;
                case 'p': { SDL_GPUSampler *m = wt[s][b->b - 100].s; if (!m) return false; x->sampler = b->acc == 2 ? m->flat : m->s; break; }
                case 't': if (!wt[s][b->b].t) return false; x->textureView = view(wt[s][b->b].t, V_ALL, 0, 0); break;
                case 'i': if (rw) { if (!rwt[b->b].t) return false; x->textureView = view(rwt[b->b].t, V_ONE, rwt[b->b].mip, rwt[b->b].layer); } else { SDL_GPUTexture *t = wi[s][b->b - h->ns]; if (!t) return false; x->textureView = b->dim == WGPUTextureViewDimension_2D || t->mips > 1 ? view(t, V_ONE, 0, 0) : view(t, V_ALL, 0, 0); } break;
                case 's': { SDL_GPUBuffer *f = rw ? rwb[b->b - cpip->nrt] : wb[s][b->b - h->ns - h->nt]; if (!f) return false; x->buffer = f->b; x->size = f->room; break; } } }
        if (held[g]) wgpuBindGroupRelease(held[g]); held[g] = wgpuDeviceCreateBindGroup(dev, &(WGPUBindGroupDescriptor){ .layout = curl->g[g], .entryCount = k, .entries = e }); hl[g] = curl; gd[g] = false; ud = true; set(g, held[g], no, off); return true;
    }
    if (ud && no) set(g, held[g], no, off); return true;
}
static void rset(Uint32 g, WGPUBindGroup b, size_t n, const Uint32 *o) { wgpuRenderPassEncoderSetBindGroup(rp.r, g, b, n, o); }
static void cset(Uint32 g, WGPUBindGroup b, size_t n, const Uint32 *o) { wgpuComputePassEncoderSetBindGroup(cp.p, g, b, n, o); }

/* ----- 描く ----- */
SDL_GPURenderPass *SDL_BeginGPURenderPass(SDL_GPUCommandBuffer *c, const SDL_GPUColorTargetInfo *ci, Uint32 n, const SDL_GPUDepthStencilTargetInfo *z) {
    WGPURenderPassColorAttachment a[4]; memset(a, 0, sizeof a); SDL_GPUTexture *t0 = n ? ci[0].texture : z->texture; int m0 = n ? ci[0].mip_level : 0;
    for (Uint32 i = 0; i < n; i++) { SDL_GPUTexture *t = ci[i].texture; bool d3 = t->type == SDL_GPU_TEXTURETYPE_3D, rs = ci[i].store_op >= SDL_GPU_STOREOP_RESOLVE; a[i] = (WGPURenderPassColorAttachment){ .view = view(t, V_ONE, ci[i].mip_level, d3 ? 0 : ci[i].layer_or_depth_plane), .depthSlice = d3 ? ci[i].layer_or_depth_plane : WGPU_DEPTH_SLICE_UNDEFINED, .resolveTarget = rs ? view(ci[i].resolve_texture, V_ONE, ci[i].resolve_mip_level, ci[i].resolve_layer) : NULL, .loadOp = ci[i].load_op == SDL_GPU_LOADOP_LOAD ? WGPULoadOp_Load : WGPULoadOp_Clear, .storeOp = ci[i].store_op == SDL_GPU_STOREOP_RESOLVE || ci[i].store_op == SDL_GPU_STOREOP_DONT_CARE ? WGPUStoreOp_Discard : WGPUStoreOp_Store, .clearValue = { ci[i].clear_color.r, ci[i].clear_color.g, ci[i].clear_color.b, ci[i].clear_color.a } }; }
    WGPURenderPassDepthStencilAttachment d = { 0 }; if (z) { d.view = view(z->texture, V_ONE, 0, 0); d.depthLoadOp = z->load_op == SDL_GPU_LOADOP_LOAD ? WGPULoadOp_Load : WGPULoadOp_Clear; d.depthStoreOp = z->store_op == SDL_GPU_STOREOP_DONT_CARE ? WGPUStoreOp_Discard : WGPUStoreOp_Store; d.depthClearValue = z->clear_depth; if (z->texture->f->depth == 2) { d.stencilLoadOp = z->stencil_load_op == SDL_GPU_LOADOP_LOAD ? WGPULoadOp_Load : WGPULoadOp_Clear; d.stencilStoreOp = z->stencil_store_op == SDL_GPU_STOREOP_DONT_CARE ? WGPUStoreOp_Discard : WGPUStoreOp_Store; d.stencilClearValue = z->clear_stencil; } }
    rp.c = c; rp.w = t0->w >> m0 ? t0->w >> m0 : 1; rp.h = t0->h >> m0 ? t0->h >> m0 : 1; rp.r = wgpuCommandEncoderBeginRenderPass(enc(c), &(WGPURenderPassDescriptor){ .colorAttachmentCount = n, .colorAttachments = a, .depthStencilAttachment = z ? &d : NULL }); clearbind(); pip = NULL; return &rp;
}
void SDL_EndGPURenderPass(SDL_GPURenderPass *p) { wgpuRenderPassEncoderEnd(p->r); wgpuRenderPassEncoderRelease(p->r); p->r = NULL; }
void SDL_BindGPUGraphicsPipeline(SDL_GPURenderPass *r, SDL_GPUGraphicsPipeline *p) { if (pip != p) cur = NULL; pip = p; }
void SDL_SetGPUViewport(SDL_GPURenderPass *r, const SDL_GPUViewport *v) { wgpuRenderPassEncoderSetViewport(r->r, v->x, v->y, v->w, v->h, v->min_depth, v->max_depth); }
void SDL_SetGPUScissor(SDL_GPURenderPass *r, const SDL_Rect *s) { int x = s->x < 0 ? 0 : s->x, y = s->y < 0 ? 0 : s->y, x2 = s->x + s->w, y2 = s->y + s->h; if (x2 > r->w) x2 = r->w; if (y2 > r->h) y2 = r->h; if (x > r->w) x = r->w; if (y > r->h) y = r->h; if (x2 < x) x2 = x; if (y2 < y) y2 = y; wgpuRenderPassEncoderSetScissorRect(r->r, x, y, x2 - x, y2 - y); }
void SDL_BindGPUVertexBuffers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUBufferBinding *b, Uint32 n) { for (Uint32 i = 0; i < n; i++) wgpuRenderPassEncoderSetVertexBuffer(r->r, f + i, b[i].buffer->b, b[i].offset, b[i].buffer->room - b[i].offset); }
void SDL_BindGPUIndexBuffer(SDL_GPURenderPass *r, const SDL_GPUBufferBinding *b, SDL_GPUIndexElementSize z) { ib = b->buffer; ib32 = z == SDL_GPU_INDEXELEMENTSIZE_32BIT; wgpuRenderPassEncoderSetIndexBuffer(r->r, ib->b, ib32 ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16, b->offset, ib->room - b->offset); }
static int gi(int s) { return s == 1 ? 2 : 0; }
static void bsmp(int s, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 16; i++) if (wt[s][f + i].t != b[i].texture || wt[s][f + i].s != b[i].sampler) { wt[s][f + i].t = b[i].texture; wt[s][f + i].s = b[i].sampler; gd[gi(s)] = true; } }
static void bimg(int s, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 8; i++) { wi[s][f + i] = t[i]; gd[gi(s)] = true; } }
static void bbuf(int s, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { for (Uint32 i = 0; i < n && f + i < 8; i++) { wb[s][f + i] = b[i]; gd[gi(s)] = true; } }
void SDL_BindGPUVertexSamplers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { bsmp(0, f, b, n); }
void SDL_BindGPUFragmentSamplers(SDL_GPURenderPass *r, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { bsmp(1, f, b, n); }
void SDL_BindGPUVertexStorageBuffers(SDL_GPURenderPass *r, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { bbuf(0, f, b, n); }
void SDL_BindGPUFragmentStorageBuffers(SDL_GPURenderPass *r, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { bbuf(1, f, b, n); }
void SDL_BindGPUVertexStorageTextures(SDL_GPURenderPass *r, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) { bimg(0, f, t, n); }
void SDL_BindGPUFragmentStorageTextures(SDL_GPURenderPass *r, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) { bimg(1, f, t, n); }
static bool prep(bool idx) {
    if (!pip) return false; Uint32 m = 0; int st = 0;
    for (int s = 0; s < 2; s++) { SDL_GPUShader *h = s ? pip->f : pip->v; for (int i = 0; i < h->ns && i < 16; i++) if (wt[s][i].t && (wt[s][i].t->f->depth || (!lin32 && (wt[s][i].t->f->f == WGPUTextureFormat_R32Float || wt[s][i].t->f->f == WGPUTextureFormat_RG32Float || wt[s][i].t->f->f == WGPUTextureFormat_RGBA32Float)))) for (int k = 0; k < h->n; k++) if (h->b[k].k == 't' && h->b[k].b == i && h->b[k].st == WGPUTextureSampleType_Float) m |= 1u << (s * 16 + i); }
    if (idx && (pip->prim.topology == WGPUPrimitiveTopology_TriangleStrip || pip->prim.topology == WGPUPrimitiveTopology_LineStrip)) st = ib32 ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16;
    if (!cur || cur->mask != m || cur->strip != st) { cur = variant(pip, m, st); wgpuRenderPassEncoderSetPipeline(rp.r, cur->p); if (curl != cur->l) { curl = cur->l; memset(gd, 1, sizeof gd); } }
    return group(0, 0, false, false, pip->v, rset) && group(1, 0, true, false, pip->v, rset) && group(2, 1, false, false, pip->f, rset) && group(3, 1, true, false, pip->f, rset);
}
void SDL_DrawGPUPrimitives(SDL_GPURenderPass *r, Uint32 n, Uint32 k, Uint32 v, Uint32 i) { if (n && k && prep(false)) wgpuRenderPassEncoderDraw(r->r, n, k, v, i); }
void SDL_DrawGPUIndexedPrimitives(SDL_GPURenderPass *r, Uint32 n, Uint32 k, Uint32 f, Sint32 v, Uint32 i) { if (n && k && ib && prep(true)) wgpuRenderPassEncoderDrawIndexed(r->r, n, k, f, v, i); }
void SDL_DrawGPUPrimitivesIndirect(SDL_GPURenderPass *r, SDL_GPUBuffer *b, Uint32 o, Uint32 n) { if (prep(false)) for (Uint32 i = 0; i < n; i++) wgpuRenderPassEncoderDrawIndirect(r->r, b->b, o + i * 16); }
void SDL_DrawGPUIndexedPrimitivesIndirect(SDL_GPURenderPass *r, SDL_GPUBuffer *b, Uint32 o, Uint32 n) { if (ib && prep(true)) for (Uint32 i = 0; i < n; i++) wgpuRenderPassEncoderDrawIndexedIndirect(r->r, b->b, o + i * 20); }

/* ----- 計算 ----- */
SDL_GPUComputePipeline *SDL_CreateGPUComputePipeline(SDL_GPUDevice *d, const SDL_GPUComputePipelineCreateInfo *c) {
    SDL_GPUComputePipeline *p = calloc(1, sizeof *p); if (!shader(&p->s, c->code, c->code_size, 2)) { free(p); return NULL; } p->s.ns = c->num_samplers; p->s.nt = c->num_readonly_storage_textures; p->s.nb = c->num_readonly_storage_buffers; p->s.nu = c->num_uniform_buffers; p->nrt = c->num_readwrite_storage_textures; p->nrb = c->num_readwrite_storage_buffers;
    p->l = layout(p->s.b, p->s.n, (WGPUShaderStage[]){ WGPUShaderStage_Compute, WGPUShaderStage_Compute, WGPUShaderStage_Compute, 0 }); p->p = wgpuDeviceCreateComputePipeline(dev, &(WGPUComputePipelineDescriptor){ .layout = p->l->l, .compute = { .module = p->s.m, .entryPoint = SV("main") } }); return p;
}
void SDL_ReleaseGPUComputePipeline(SDL_GPUDevice *d, SDL_GPUComputePipeline *p) { if (!p) return; if (cpip == p) cpip = NULL; wgpuComputePipelineRelease(p->p); wgpuShaderModuleRelease(p->s.m); free(p); }
SDL_GPUComputePass *SDL_BeginGPUComputePass(SDL_GPUCommandBuffer *c, const SDL_GPUStorageTextureReadWriteBinding *t, Uint32 nt, const SDL_GPUStorageBufferReadWriteBinding *b, Uint32 nb) {
    memset(rwt, 0, sizeof rwt); memset(rwb, 0, sizeof rwb); for (Uint32 i = 0; i < nt && i < 8; i++) { rwt[i].t = t[i].texture; rwt[i].mip = t[i].mip_level; rwt[i].layer = t[i].layer; } for (Uint32 i = 0; i < nb && i < 8; i++) rwb[i] = b[i].buffer; clearbind(); cpip = NULL; cp.c = c; cp.p = wgpuCommandEncoderBeginComputePass(enc(c), NULL); return &cp;
}
void SDL_EndGPUComputePass(SDL_GPUComputePass *p) { wgpuComputePassEncoderEnd(p->p); wgpuComputePassEncoderRelease(p->p); p->p = NULL; }
void SDL_BindGPUComputePipeline(SDL_GPUComputePass *p, SDL_GPUComputePipeline *c) { cpip = c; curl = c->l; memset(gd, 1, sizeof gd); wgpuComputePassEncoderSetPipeline(p->p, c->p); }
void SDL_BindGPUComputeSamplers(SDL_GPUComputePass *p, Uint32 f, const SDL_GPUTextureSamplerBinding *b, Uint32 n) { bsmp(2, f, b, n); }
void SDL_BindGPUComputeStorageTextures(SDL_GPUComputePass *p, Uint32 f, SDL_GPUTexture *const *t, Uint32 n) { bimg(2, f, t, n); }
void SDL_BindGPUComputeStorageBuffers(SDL_GPUComputePass *p, Uint32 f, SDL_GPUBuffer *const *b, Uint32 n) { bbuf(2, f, b, n); }
static bool cprep(void) { if (!cpip) return false; return group(0, 2, false, false, &cpip->s, cset) && group(1, 2, false, true, &cpip->s, cset) && group(2, 2, true, false, &cpip->s, cset); }
void SDL_DispatchGPUCompute(SDL_GPUComputePass *p, Uint32 x, Uint32 y, Uint32 z) { if (cprep()) wgpuComputePassEncoderDispatchWorkgroups(p->p, x, y, z); }
void SDL_DispatchGPUComputeIndirect(SDL_GPUComputePass *p, SDL_GPUBuffer *b, Uint32 o) { if (cprep()) wgpuComputePassEncoderDispatchWorkgroupsIndirect(p->p, b->b, o); }

/* ----- 窓に出す ----- */
bool SDL_WaitAndAcquireGPUSwapchainTexture(SDL_GPUCommandBuffer *c, SDL_Window *w, SDL_GPUTexture **t, Uint32 *W, Uint32 *H) {
    if (w->w.w != sw || w->w.h != sh || svsync != vsync) { sw = w->w.w; sh = w->w.h; svsync = vsync; wgpuSurfaceConfigure(surf, &(WGPUSurfaceConfiguration){ .device = dev, .format = WGPUTextureFormat_RGBA8Unorm, .usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopyDst, .width = sw, .height = sh, .presentMode = vsync ? WGPUPresentMode_Fifo : WGPUPresentMode_Immediate }); }
    WGPUSurfaceTexture s = { 0 }; wgpuSurfaceGetCurrentTexture(surf, &s); c->surf = s.texture; back.w = sw; back.h = sh; *t = s.texture ? &back : NULL; if (W) *W = sw; if (H) *H = sh; return true;
}
void SDL_DestroyGPUDevice(SDL_GPUDevice *d) {
    for (int i = 0; i < 12; i++) uni[i / 4][i % 4].pg = NULL, uni[i / 4][i % 4].n = 0; for (Page *p = pages, *n; p; p = n) { n = p->next; wgpuBufferRelease(p->b); free(p->d); free(p); } pages = page = NULL;
    for (Layout *l = layouts, *n; l; l = n) { n = l->next; for (int i = 0; i < 4; i++) wgpuBindGroupLayoutRelease(l->g[i]); wgpuPipelineLayoutRelease(l->l); free(l); } layouts = NULL; memset(bp, 0, sizeof bp); bm = NULL; bs[0] = bs[1] = NULL; clearbind(); wgpuDeviceDestroy(dev); dev = NULL;
}
