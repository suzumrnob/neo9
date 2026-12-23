// webgpu.h を neo9 の窓で使うための、ただ 1 つの足し物。
//   gfx.h の窓に描く:  WGPUSurface s = neo9_surface(instance, gfx_window());
#ifndef WEBGPU_NEO9_H
#define WEBGPU_NEO9_H
#include <webgpu/webgpu.h>
#define WGPUSType_SurfaceSourceNeo9 ((WGPUSType)0x4e390001)
typedef struct { WGPUChainedStruct chain; void *window; } WGPUSurfaceSourceNeo9;
typedef struct { int ver, w, h; } N9Win_;                                  // 窓の始めの部分 (今の大きさ)
static inline WGPUSurface neo9_surface(WGPUInstance i, void *window) {
    WGPUSurfaceSourceNeo9 s = { { 0, WGPUSType_SurfaceSourceNeo9 }, window };
    WGPUSurfaceDescriptor d = { &s.chain, { 0, 0 } };
    return wgpuInstanceCreateSurface(i, &d);
}
#endif
