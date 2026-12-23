// 計算シェーダーの見本: 100 万個の粒を、GPU だけで動かして描く。マウスに集まり、押すと散る
//   cc particles.c -lwebgpu -o particles; particles        (particles 個数 で増やせる)
// run: cc particles.c -lwebgpu -o particles; particles
// WebGPU を使わず、CPU だけで同じことをするのが particles_cpu.c。速さを比べられる
#include <gfx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webgpu/neo9.h>
#define S(s) ((WGPUStringView){ s, WGPU_STRLEN })

static const char *code =
"struct P { pos: vec2f, vel: vec2f }\n"
"struct U { mouse: vec2f, aspect: f32, push: f32, time: f32, dt: f32, gain: f32, n: u32 }\n"
"@group(0) @binding(0) var<uniform> u: U;\n"
"@group(0) @binding(1) var<storage, read_write> p: array<P>;\n"
"@group(0) @binding(2) var<storage, read> q: array<P>;\n"
"fn rnd(n: u32) -> f32 { var x = n * 747796405u + 2891336453u; x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u; return f32((x >> 22u) ^ x) / 4294967295.0; }\n"
"@compute @workgroup_size(128) fn init(@builtin(global_invocation_id) g: vec3u) {\n"
"  let i = g.x + g.y * 8388480u; if (i >= u.n) { return; }\n"
"  let a = rnd(i) * 6.2831853; let r = sqrt(rnd(i + 77777777u)) * 0.9;\n"
"  p[i].pos = vec2f(cos(a), sin(a)) * r; p[i].vel = vec2f(-sin(a), cos(a)) * 0.5;\n"
"}\n"
"// 粒ごとに決まった半径の所を回ろうとする。だから、いつまでも 1 点には縮まない。速さは 1 秒あたりで、コマ数が違っても同じに動く\n"
"@compute @workgroup_size(128) fn go(@builtin(global_invocation_id) g: vec3u) {\n"
"  let i = g.x + g.y * 8388480u; if (i >= u.n) { return; }\n"
"  var o = p[i]; let d = u.mouse - o.pos; let l = length(d); let h = rnd(i + 33333333u); let k = rnd(i + 55555555u);\n"
"  let a = h * 6.2831853; let dir = select(vec2f(cos(a), sin(a)), d / max(l, 0.0001), l > 0.001);\n"
"  let r = 0.06 + 0.8 * sqrt(h); let arm = sin(2.0 * atan2(d.y, d.x) + 9.0 * r + u.time * 0.8);\n"
"  var want = dir * clamp((l - r * (1.0 + 0.2 * arm)) * 3.0, -1.5, 2.5) + vec2f(-dir.y, dir.x) * 0.5 / (0.35 + r);\n"
"  if (u.push > 0.5) { want = -dir * (0.6 + 2.4 * k) * max(0.0, 1.0 - l / 2.6); }\n"
"  o.vel += (want - o.vel) * (1.0 - exp(-u.dt * (1.5 + 4.0 * k + 4.0 * u.push)));\n"
"  o.pos += o.vel * u.dt;\n"
"  p[i] = o;\n"
"}\n"
"struct V { @builtin(position) pos: vec4f, @location(0) c: vec3f }\n"
"@vertex fn vs(@builtin(vertex_index) i: u32) -> V {\n"
"  let a = q[i]; let s = clamp((length(a.vel) - 0.35) * 1.1, 0.0, 1.0);\n"
"  return V(vec4f(a.pos.x / u.aspect, a.pos.y, 0.0, 1.0), mix(vec3f(0.12, 0.3, 1.0), vec3f(1.0, 0.45, 0.12), s) * u.gain);\n"
"}\n"
"@fragment fn fs(v: V) -> @location(0) vec4f { return vec4f(v.c, 1.0); }\n";

static WGPUAdapter adapter; static WGPUDevice device;
static void on_adapter(WGPURequestAdapterStatus s, WGPUAdapter a, WGPUStringView m, void *u, void *v) { adapter = a; }
static void on_device(WGPURequestDeviceStatus s, WGPUDevice d, WGPUStringView m, void *u, void *v) { device = d; }

int main(int argc, char **argv) {
    unsigned n = argc > 1 ? atoi(argv[1]) : 1000000; int W = 960, H = 600; if (n < 1) n = 1;
    WGPUInstance in = wgpuCreateInstance(0);
    wgpuInstanceRequestAdapter(in, 0, (WGPURequestAdapterCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_adapter });
    if (!adapter) { puts("このブラウザーでは WebGPU が使えません"); return 1; }
    WGPULimits lim = WGPU_LIMITS_INIT; wgpuAdapterGetLimits(adapter, &lim);
    unsigned most = lim.maxStorageBufferBindingSize / 16; if (n > most) { n = most; printf("%u 個までにします\n", n); }
    wgpuAdapterRequestDevice(adapter, &(WGPUDeviceDescriptor){ .requiredLimits = &lim }, (WGPURequestDeviceCallbackInfo){ .mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_device });
    if (!device) return 1;
    WGPUQueue queue = wgpuDeviceGetQueue(device);
    gfx_open("粒", W, H); gfx_keepopen(1);
    WGPUSurface surf = neo9_surface(in, gfx_window());
    WGPUSurfaceCapabilities cap = WGPU_SURFACE_CAPABILITIES_INIT; wgpuSurfaceGetCapabilities(surf, adapter, &cap);
    wgpuSurfaceConfigure(surf, &(WGPUSurfaceConfiguration){ .device = device, .format = cap.formats[0], .usage = WGPUTextureUsage_RenderAttachment, .width = W, .height = H, .presentMode = WGPUPresentMode_Fifo });

    WGPUShaderSourceWGSL src = { { 0, WGPUSType_ShaderSourceWGSL }, S(code) };
    WGPUShaderModule mod = wgpuDeviceCreateShaderModule(device, &(WGPUShaderModuleDescriptor){ .nextInChain = &src.chain });
    WGPUBuffer ub = wgpuDeviceCreateBuffer(device, &(WGPUBufferDescriptor){ .size = 32, .usage = WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst });
    WGPUBuffer pb = wgpuDeviceCreateBuffer(device, &(WGPUBufferDescriptor){ .size = (uint64_t)n * 16, .usage = WGPUBufferUsage_Storage });
    WGPUBindGroupLayoutEntry le[3] = {
        { .binding = 0, .visibility = WGPUShaderStage_Compute | WGPUShaderStage_Vertex, .buffer.type = WGPUBufferBindingType_Uniform },
        { .binding = 1, .visibility = WGPUShaderStage_Compute, .buffer.type = WGPUBufferBindingType_Storage },
        { .binding = 2, .visibility = WGPUShaderStage_Vertex, .buffer.type = WGPUBufferBindingType_ReadOnlyStorage } };
    WGPUBindGroupLayout cl = wgpuDeviceCreateBindGroupLayout(device, &(WGPUBindGroupLayoutDescriptor){ .entryCount = 2, .entries = le });
    le[1] = le[2];
    WGPUBindGroupLayout rl = wgpuDeviceCreateBindGroupLayout(device, &(WGPUBindGroupLayoutDescriptor){ .entryCount = 2, .entries = le });
    WGPUPipelineLayout cp = wgpuDeviceCreatePipelineLayout(device, &(WGPUPipelineLayoutDescriptor){ .bindGroupLayoutCount = 1, .bindGroupLayouts = &cl });
    WGPUPipelineLayout rp = wgpuDeviceCreatePipelineLayout(device, &(WGPUPipelineLayoutDescriptor){ .bindGroupLayoutCount = 1, .bindGroupLayouts = &rl });
    WGPUBindGroupEntry e[2] = { { .binding = 0, .buffer = ub, .size = 32 }, { .binding = 1, .buffer = pb, .size = WGPU_WHOLE_SIZE } };
    WGPUBindGroup cg = wgpuDeviceCreateBindGroup(device, &(WGPUBindGroupDescriptor){ .layout = cl, .entryCount = 2, .entries = e });
    e[1].binding = 2;
    WGPUBindGroup rg = wgpuDeviceCreateBindGroup(device, &(WGPUBindGroupDescriptor){ .layout = rl, .entryCount = 2, .entries = e });
    WGPUComputePipeline init = wgpuDeviceCreateComputePipeline(device, &(WGPUComputePipelineDescriptor){ .layout = cp, .compute = { .module = mod, .entryPoint = S("init") } });
    WGPUComputePipeline go = wgpuDeviceCreateComputePipeline(device, &(WGPUComputePipelineDescriptor){ .layout = cp, .compute = { .module = mod, .entryPoint = S("go") } });
    WGPUBlendComponent add = { WGPUBlendOperation_Add, WGPUBlendFactor_One, WGPUBlendFactor_One }; WGPUBlendState blend = { add, add };
    WGPUColorTargetState ct = { .format = cap.formats[0], .blend = &blend, .writeMask = WGPUColorWriteMask_All };
    WGPUFragmentState fs = { .module = mod, .entryPoint = S("fs"), .targetCount = 1, .targets = &ct };
    WGPURenderPipeline draw = wgpuDeviceCreateRenderPipeline(device, &(WGPURenderPipelineDescriptor){ .layout = rp, .vertex = { .module = mod, .entryPoint = S("vs") }, .primitive.topology = WGPUPrimitiveTopology_PointList, .multisample = { .count = 1, .mask = 0xffffffff }, .fragment = &fs });

    // 明るさ (gain) は、粒が多いほど 1 つを暗くする。重なっても白くつぶれず、色が見える
    struct { float mx, my, aspect, push, time, dt, gain; unsigned n; } u = { 0, 0, (float)W / H, 0, 0, 0, 90000.f / n, n };
    if (u.gain > 0.8f) u.gain = 0.8f; if (u.gain < 0.02f) u.gain = 0.02f;
    double start = gfx_time(), last = start;
    for (int frame = 0;; frame++) {
        GEvent ev; int quit = 0;
        while (gfx_event(&ev)) if (ev.type == EV_CLOSE || (ev.type == EV_KEY && ev.a == K_ESC)) quit = 1;
        if (quit) break;
        if (gfx_mousex() >= 0) { u.mx = (gfx_mousex() * 2.f / W - 1) * u.aspect; u.my = 1 - gfx_mousey() * 2.f / H; }
        double now = gfx_time(); u.dt = (now - last) / 1000; last = now; if (u.dt > 0.05f) u.dt = 0.05f;
        u.push = gfx_mouseb() ? 1 : 0; u.time = (now - start) / 1000;
        wgpuQueueWriteBuffer(queue, ub, 0, &u, sizeof u);
        WGPUSurfaceTexture st = WGPU_SURFACE_TEXTURE_INIT; wgpuSurfaceGetCurrentTexture(surf, &st); if (!st.texture) continue;
        WGPUTextureView view = wgpuTextureCreateView(st.texture, 0);
        WGPUCommandEncoder enc = wgpuDeviceCreateCommandEncoder(device, 0);
        WGPUComputePassEncoder c = wgpuCommandEncoderBeginComputePass(enc, 0);
        unsigned g = (n + 127) / 128, gx = g < 65535 ? g : 65535, gy = (g + 65534) / 65535;
        wgpuComputePassEncoderSetBindGroup(c, 0, cg, 0, 0);
        if (!frame) { wgpuComputePassEncoderSetPipeline(c, init); wgpuComputePassEncoderDispatchWorkgroups(c, gx, gy, 1); }
        wgpuComputePassEncoderSetPipeline(c, go); wgpuComputePassEncoderDispatchWorkgroups(c, gx, gy, 1);
        wgpuComputePassEncoderEnd(c); wgpuComputePassEncoderRelease(c);
        WGPURenderPassColorAttachment ca = { .view = view, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED, .loadOp = WGPULoadOp_Clear, .storeOp = WGPUStoreOp_Store, .clearValue = { 0.01, 0.015, 0.04, 1 } };
        WGPURenderPassEncoder r = wgpuCommandEncoderBeginRenderPass(enc, &(WGPURenderPassDescriptor){ .colorAttachmentCount = 1, .colorAttachments = &ca });
        wgpuRenderPassEncoderSetPipeline(r, draw); wgpuRenderPassEncoderSetBindGroup(r, 0, rg, 0, 0); wgpuRenderPassEncoderDraw(r, n, 1, 0, 0);
        wgpuRenderPassEncoderEnd(r); wgpuRenderPassEncoderRelease(r);
        WGPUCommandBuffer cb = wgpuCommandEncoderFinish(enc, 0); wgpuQueueSubmit(queue, 1, &cb);
        wgpuCommandBufferRelease(cb); wgpuCommandEncoderRelease(enc); wgpuTextureViewRelease(view); wgpuTextureRelease(st.texture);
        wgpuSurfacePresent(surf);
    }
    gfx_close();
}
