# 端末から: mruby /h0/PKG/mruby/samples/webgpu_sparks.rb
# WebGPU: 20 万個の火の粉を、GPU が計算して GPU が描く。マウスの所から吹き出す。Esc で終わり
# 書き方はブラウザーの WebGPU と同じ:  device.createBuffer({...}) は device.create_buffer(...)
require "webgpu"

COUNT = 200_000
CODE = <<WGSL
struct Spark { place: vec2f, speed: vec2f }
struct Now { mouse: vec2f, time: f32, step: f32 }
@group(0) @binding(0) var<uniform> now: Now;
@group(0) @binding(1) var<storage, read_write> sparks: array<Spark>;

fn random(n: u32) -> f32 {
  var x = n * 747796405u + 2891336453u;
  x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
  return f32((x >> 22u) ^ x) / 4294967295.0;
}

@compute @workgroup_size(64) fn fly(@builtin(global_invocation_id) id: vec3u) {
  let i = id.x;
  if (i >= arrayLength(&sparks)) { return; }
  var s = sparks[i];
  s.speed.y -= 1.1 * now.step;                          // 重さで落ちる
  s.place += s.speed * now.step;
  if (s.place.y < -1.1 || now.time < random(i) * 3.0) { // 落ちきったら、マウスの所から出直す
    let seed = i + u32(now.time * 1000.0);
    let a = random(seed) * 6.2832;
    let power = sqrt(random(seed + 7777u)) * 0.45;
    s = Spark(now.mouse, vec2f(cos(a) * power, sin(a) * power + 0.75));
  }
  sparks[i] = s;
}

@group(0) @binding(2) var<storage, read> shown: array<Spark>;
struct Dot { @builtin(position) at: vec4f, @location(0) color: vec3f }
@vertex fn dot(@builtin(vertex_index) i: u32) -> Dot {
  let s = shown[i];
  let heat = clamp(s.speed.y + 0.6, 0.0, 1.4) / 1.4;
  return Dot(vec4f(s.place, 0.0, 1.0), mix(vec3f(0.5, 0.08, 0.04), vec3f(1.0, 0.8, 0.35), heat) * 0.45);
}
@fragment fn paint(d: Dot) -> @location(0) vec4f { return vec4f(d.color, 1.0); }
WGSL

device = WebGPU.device
window = WebGPU.window("Ruby と WebGPU", 640, 440)
code = device.create_shader_module(code: CODE)

usage = WebGPU::BufferUsage
now = device.create_buffer(size: 16, usage: usage::UNIFORM | usage::COPY_DST)
sparks = device.create_buffer(size: COUNT * 16, usage: usage::STORAGE)

fly = device.create_compute_pipeline(layout: "auto", compute: { module: code, entry_point: "fly" })
draw = device.create_render_pipeline(
  layout: "auto",
  vertex: { module: code, entry_point: "dot" },
  primitive: { topology: "point-list" },
  fragment: { module: code, entry_point: "paint", targets: [{
    format: window.format,
    blend: { color: { src_factor: "one", dst_factor: "one" }, alpha: {} }   # 重なるほど明るく
  }] }
)
fly_group = device.create_bind_group(layout: fly.get_bind_group_layout(0), entries: [
  { binding: 0, buffer: now }, { binding: 1, buffer: sparks }])
draw_group = device.create_bind_group(layout: draw.get_bind_group_layout(0), entries: [{ binding: 2, buffer: sparks }])

start = last = Gfx.time
WebGPU.loop do
  time = Gfx.time
  x = Gfx.mousex > 0 ? Gfx.mousex / 320.0 - 1 : 0.0
  y = Gfx.mousey > 0 ? 1 - Gfx.mousey / 220.0 : -0.4
  device.queue.write_buffer(now, 0, [x, y, (time - start) / 1000, [(time - last) / 1000, 0.05].min])
  last = time

  encoder = device.create_command_encoder
  pass = encoder.begin_compute_pass
  pass.set_pipeline(fly)
  pass.set_bind_group(0, fly_group)
  pass.dispatch_workgroups((COUNT + 63) / 64)
  pass.end
  pass = encoder.begin_render_pass(color_attachments: [{
    view: window.view, load_op: "clear", store_op: "store", clear_value: [0.02, 0.025, 0.06, 1]
  }])
  pass.set_pipeline(draw)
  pass.set_bind_group(0, draw_group)
  pass.draw(COUNT)
  pass.end
  device.queue.submit([encoder.finish])
end
