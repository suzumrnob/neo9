// webgpu.h の試験: 計算、読み戻し、絵、表の番号のずらし、間接、間違いの報告
#include <gfx.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <webgpu/neo9.h>
#define S(s) ((WGPUStringView){ s, WGPU_STRLEN })
static int ok, ng; static void A(const char *n, int v) { if (v) ok++; else { ng++; printf("NG %s\n", n); } }
static WGPUInstance in; static WGPUAdapter ad; static WGPUDevice dev; static WGPUQueue q;
static void on_ad(WGPURequestAdapterStatus s, WGPUAdapter a, WGPUStringView m, void *u, void *v) { ad = a; }
static void on_dev(WGPURequestDeviceStatus s, WGPUDevice d, WGPUStringView m, void *u, void *v) { dev = d; }
static void on_map(WGPUMapAsyncStatus s, WGPUStringView m, void *u, void *v) { *(int *)u = s; }
static void on_pop(WGPUPopErrorScopeStatus s, WGPUErrorType t, WGPUStringView m, void *u, void *v) { *(int *)u = t; }
static void on_done(WGPUQueueWorkDoneStatus s, WGPUStringView m, void *u, void *v) { *(int *)u = s; }
static WGPUShaderModule mod(const char *c) { WGPUShaderSourceWGSL w = { { 0, WGPUSType_ShaderSourceWGSL }, S(c) }; return wgpuDeviceCreateShaderModule(dev, &(WGPUShaderModuleDescriptor){ .nextInChain = &w.chain }); }
static WGPUBuffer buf(unsigned n, WGPUBufferUsage u) { return wgpuDeviceCreateBuffer(dev, &(WGPUBufferDescriptor){ .size = n, .usage = u }); }
static const void *map(WGPUBuffer b, unsigned n) {
    int st = 0; WGPUFuture f = wgpuBufferMapAsync(b, WGPUMapMode_Read, 0, n, (WGPUBufferMapCallbackInfo){ .mode = WGPUCallbackMode_WaitAnyOnly, .callback = on_map, .userdata1 = &st });
    WGPUFutureWaitInfo w = { f, 0 }; wgpuInstanceWaitAny(in, 1, &w, UINT64_MAX); return st == WGPUMapAsyncStatus_Success ? wgpuBufferGetConstMappedRange(b, 0, n) : 0; }

int main(void) {
    in = wgpuCreateInstance(0);
    wgpuInstanceRequestAdapter(in, 0, (WGPURequestAdapterCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_ad });
    if (!ad) { puts("no webgpu"); return 3; }
    wgpuAdapterRequestDevice(ad, 0, (WGPURequestDeviceCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_dev }); A("device", dev != 0); q = wgpuDeviceGetQueue(dev);
    WGPULimits L = WGPU_LIMITS_INIT; wgpuDeviceGetLimits(dev, &L); A("limits", L.maxTextureDimension2D >= 8192 && L.maxBindGroups >= 4 && L.maxBufferSize >= 1 << 28);
    WGPUAdapterInfo I = WGPU_ADAPTER_INFO_INIT; wgpuAdapterGetInfo(ad, &I); printf("GPU %.*s %.*s\n", (int)I.vendor.length, I.vendor.data, (int)I.architecture.length, I.architecture.data);
    WGPUProcDeviceGetQueue gq = (WGPUProcDeviceGetQueue)wgpuGetProcAddress(S("wgpuDeviceGetQueue")); wgpuSurfaceSetLabel(0, S("x")); A("proc", gq && gq(dev) == q && wgpuGetProcAddress((WGPUStringView){ "wgpuQueueSubmitX", 15 }) && !wgpuGetProcAddress(S("wgpuNothing")) && !wgpuGetProcAddress(S("wgpuQueue")));
    // 計算 (自動の layout、間接の回数)
    enum { N = 4096 }; static unsigned a[N]; for (int i = 0; i < N; i++) a[i] = i;
    WGPUBuffer sb = buf(sizeof a, WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst | WGPUBufferUsage_CopySrc), rb = buf(sizeof a, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst), ib = buf(12, WGPUBufferUsage_Indirect | WGPUBufferUsage_CopyDst);
    wgpuQueueWriteBuffer(q, sb, 0, a, sizeof a); wgpuQueueWriteBuffer(q, ib, 0, (unsigned[]){ N / 64, 1, 1 }, 12);
    WGPUShaderModule cm = mod("@group(0) @binding(0) var<storage, read_write> a: array<u32>; @compute @workgroup_size(64) fn main(@builtin(global_invocation_id) g: vec3u) { a[g.x] = a[g.x] * a[g.x] + 1u; }");
    WGPUComputePipeline cp = wgpuDeviceCreateComputePipeline(dev, &(WGPUComputePipelineDescriptor){ .compute = { .module = cm, .entryPoint = S("main") } });
    WGPUBindGroupLayout cl = wgpuComputePipelineGetBindGroupLayout(cp, 0);
    WGPUBindGroup cg = wgpuDeviceCreateBindGroup(dev, &(WGPUBindGroupDescriptor){ .layout = cl, .entryCount = 1, .entries = &(WGPUBindGroupEntry){ .buffer = sb, .size = WGPU_WHOLE_SIZE } });
    WGPUCommandEncoder e = wgpuDeviceCreateCommandEncoder(dev, 0); WGPUComputePassEncoder c = wgpuCommandEncoderBeginComputePass(e, 0);
    wgpuComputePassEncoderSetPipeline(c, cp); wgpuComputePassEncoderSetBindGroup(c, 0, cg, 0, 0); wgpuComputePassEncoderDispatchWorkgroups(c, N / 64, 1, 1); wgpuComputePassEncoderDispatchWorkgroupsIndirect(c, ib, 0); wgpuComputePassEncoderEnd(c);
    wgpuCommandEncoderCopyBufferToBuffer(e, sb, 0, rb, 0, sizeof a); WGPUCommandBuffer cb = wgpuCommandEncoderFinish(e, 0); wgpuQueueSubmit(q, 1, &cb);
    const unsigned *r = map(rb, sizeof a); int same = r != 0; for (int i = 0; r && i < N; i++) { unsigned v = i * i + 1; v = v * v + 1; if (r[i] != v) same = 0; } A("compute", same); wgpuBufferUnmap(rb);
    // 同じ入れ物を何度も読み戻す
    { int good = 0; for (int k = 0; k < 50; k++) { wgpuQueueWriteBuffer(q, sb, 0, &k, 4); e = wgpuDeviceCreateCommandEncoder(dev, 0); wgpuCommandEncoderCopyBufferToBuffer(e, sb, 0, rb, 0, 4); cb = wgpuCommandEncoderFinish(e, 0); wgpuQueueSubmit(q, 1, &cb); const int *p = map(rb, 4); if (p && *p == k) good++; wgpuBufferUnmap(rb); } A("map 50", good == 50); }
    // 絵: 三角を 2 つ、uniform をずらして。4 倍の標本を 1 つにまとめる
    enum { W = 64 }; unsigned al = L.minUniformBufferOffsetAlignment; WGPUBuffer ub = buf(al * 2, WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst);
    wgpuQueueWriteBuffer(q, ub, 0, (float[]){ 1, 0, 0, 1 }, 16); wgpuQueueWriteBuffer(q, ub, al, (float[]){ 0, 1, 0, 1 }, 16);
    WGPUShaderModule rm = mod("@group(0) @binding(0) var<uniform> c: vec4f; @vertex fn vs(@builtin(vertex_index) i: u32, @location(0) p: vec2f) -> @builtin(position) vec4f { return vec4f(p, 0.5, 1.0); } @fragment fn fs() -> @location(0) vec4f { return c; }");
    WGPUBindGroupLayout ul = wgpuDeviceCreateBindGroupLayout(dev, &(WGPUBindGroupLayoutDescriptor){ .entryCount = 1, .entries = &(WGPUBindGroupLayoutEntry){ .visibility = WGPUShaderStage_Fragment, .buffer = { .type = WGPUBufferBindingType_Uniform, .hasDynamicOffset = 1, .minBindingSize = 16 } } });
    WGPUBindGroup ug = wgpuDeviceCreateBindGroup(dev, &(WGPUBindGroupDescriptor){ .layout = ul, .entryCount = 1, .entries = &(WGPUBindGroupEntry){ .buffer = ub, .size = 16 } });
    WGPUPipelineLayout pl = wgpuDeviceCreatePipelineLayout(dev, &(WGPUPipelineLayoutDescriptor){ .bindGroupLayoutCount = 1, .bindGroupLayouts = &ul });
    WGPUVertexAttribute va = { .format = WGPUVertexFormat_Float32x2 }; WGPUVertexBufferLayout vl = { .stepMode = WGPUVertexStepMode_Vertex, .arrayStride = 8, .attributeCount = 1, .attributes = &va };
    WGPUColorTargetState ct = { .format = WGPUTextureFormat_RGBA8Unorm, .writeMask = WGPUColorWriteMask_All }; WGPUFragmentState fs = { .module = rm, .entryPoint = S("fs"), .targetCount = 1, .targets = &ct };
    WGPURenderPipeline rp = wgpuDeviceCreateRenderPipeline(dev, &(WGPURenderPipelineDescriptor){ .layout = pl, .vertex = { .module = rm, .entryPoint = S("vs"), .bufferCount = 1, .buffers = &vl }, .primitive = { .topology = WGPUPrimitiveTopology_TriangleList }, .multisample = { .count = 4, .mask = ~0u }, .fragment = &fs });
    float v[] = { -1, -1, 1, -1, -1, 1, 1, -1, 1, 1, -1, 1 }; WGPUBuffer vb = buf(sizeof v, WGPUBufferUsage_Vertex | WGPUBufferUsage_CopyDst); wgpuQueueWriteBuffer(q, vb, 0, v, sizeof v);
    WGPUTextureDescriptor td = { .usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc, .dimension = WGPUTextureDimension_2D, .size = { W, W, 1 }, .format = WGPUTextureFormat_RGBA8Unorm, .mipLevelCount = 1, .sampleCount = 1 };
    WGPUTexture t = wgpuDeviceCreateTexture(dev, &td); td.sampleCount = 4; td.usage = WGPUTextureUsage_RenderAttachment; WGPUTexture ms = wgpuDeviceCreateTexture(dev, &td); A("texture get", wgpuTextureGetWidth(t) == W && wgpuTextureGetSampleCount(ms) == 4);
    WGPURenderPassColorAttachment ca = { .view = wgpuTextureCreateView(ms, 0), .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED, .resolveTarget = wgpuTextureCreateView(t, 0), .loadOp = WGPULoadOp_Clear, .storeOp = WGPUStoreOp_Discard, .clearValue = { 0, 0, 1, 1 } };
    e = wgpuDeviceCreateCommandEncoder(dev, 0); WGPURenderPassEncoder p = wgpuCommandEncoderBeginRenderPass(e, &(WGPURenderPassDescriptor){ .colorAttachmentCount = 1, .colorAttachments = &ca });
    wgpuRenderPassEncoderSetPipeline(p, rp); wgpuRenderPassEncoderSetVertexBuffer(p, 0, vb, 0, WGPU_WHOLE_SIZE); wgpuRenderPassEncoderSetScissorRect(p, 0, 0, W, W / 2);
    for (uint32_t k = 0, o; k < 2; k++) { o = al * k; wgpuRenderPassEncoderSetBindGroup(p, 0, ug, 1, &o); wgpuRenderPassEncoderDraw(p, 3, 1, k * 3, 0); } wgpuRenderPassEncoderEnd(p);
    WGPUBuffer pb = buf(W * 256, WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst);
    wgpuCommandEncoderCopyTextureToBuffer(e, &(WGPUTexelCopyTextureInfo){ .texture = t }, &(WGPUTexelCopyBufferInfo){ .layout = { .bytesPerRow = 256, .rowsPerImage = W }, .buffer = pb }, &(WGPUExtent3D){ W, W, 1 });
    cb = wgpuCommandEncoderFinish(e, 0); wgpuQueueSubmit(q, 1, &cb); const unsigned *x = map(pb, W * 256);
#define AT(X, Y) x[(Y) * 64 + (X)]
    A("draw", x && AT(4, 20) == 0xff0000ff && AT(60, 20) == 0xff00ff00 && AT(30, 50) == 0xffff0000); wgpuBufferUnmap(pb);
    // 仕事の終わりを待つ、間違いを受け取る
    int st = 0; WGPUFutureWaitInfo w = { wgpuQueueOnSubmittedWorkDone(q, (WGPUQueueWorkDoneCallbackInfo){ .mode = WGPUCallbackMode_WaitAnyOnly, .callback = on_done, .userdata1 = &st }), 0 }; wgpuInstanceWaitAny(in, 1, &w, UINT64_MAX); A("work done", st == WGPUQueueWorkDoneStatus_Success);
    int et = -1; wgpuDevicePushErrorScope(dev, WGPUErrorFilter_Validation); buf(16, WGPUBufferUsage_MapRead | WGPUBufferUsage_Storage);
    w.future = wgpuDevicePopErrorScope(dev, (WGPUPopErrorScopeCallbackInfo){ .mode = WGPUCallbackMode_WaitAnyOnly, .callback = on_pop, .userdata1 = &et }); w.completed = 0; wgpuInstanceWaitAny(in, 1, &w, UINT64_MAX); A("error scope", et == WGPUErrorType_Validation);
    fflush(stdout); mod("fn broken( {"); // 受け取る人のいない間違いは、文で端末へ
    st = 0; w.future = wgpuQueueOnSubmittedWorkDone(q, (WGPUQueueWorkDoneCallbackInfo){ .mode = WGPUCallbackMode_WaitAnyOnly, .callback = on_done, .userdata1 = &st }); w.completed = 0; wgpuInstanceWaitAny(in, 1, &w, UINT64_MAX);
    printf("%d ok, %d ng\n", ok, ng); return ng != 0;
}
