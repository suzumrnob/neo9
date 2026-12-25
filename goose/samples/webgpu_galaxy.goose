// 端末から: goose /h0/PKG/goose/samples/webgpu_galaxy.goose
// WebGPU: 2 つの銀河がすれちがう。10 万個の星を GPU が計算して、GPU が描く
// マウスで見る向きが変わる。スペースで最初から、Esc で終わり
// Goose の公式の gfx を使う。neo9 では、これがブラウザーの WebGPU で動く
import std;
import vec;
import math;
import gfx;

const STARS = 100000;

struct Star { place: float4, speed: float4 }           // place.w は色
struct Now { a: float4, b: float4, step: float4 }      // 2 つの中心 (w は重さ) と、進める時間
struct Eye { view_proj: gfx::mat4, right: float4, up: float4 }

// 銀河 1 つ分の星を、中心のまわりを回る速さで置く
fn galaxy(stars: Star[>..]&, r: rng&, n: i64, c: float4, v: float4, tilt: f64, size: f64, hue: f64) {
    for i in n {
        let d = 0.12 + size * r.rand_flt() * r.rand_flt();
        let a = r.rand_flt() * 6.2832;
        let s = 1.0 / sqrt(d + 0.05);
        let x = cos(a) * d;
        let z = sin(a) * d;
        let h = (r.rand_flt() - 0.5) * 0.06;
        let ct = cos(tilt);
        let st = sin(tilt);
        stars.push(Star {
            place: float4 { c.x + x as f32, c.y + (h * ct - z * st) as f32, c.z + (z * ct + h * st) as f32,
                            (hue + d * 0.3) as f32 },
            speed: float4 { v.x - (sin(a) * s) as f32, v.y - (cos(a) * s * st) as f32, v.z + (cos(a) * s * ct) as f32, 0.0 },
        });
    }
}

fn start(r: rng&) -> Star[>..] {
    var stars: Star[>..] = [];
    galaxy(stars, r, STARS * 6 / 10, float4 { -1.6, 0.0, 0.0, 0.0 }, float4 { 0.18, 0.0, 0.16, 0.0 }, 0.35, 1.5, 0.0);
    galaxy(stars, r, STARS * 4 / 10, float4 { 1.8, 0.3, 0.0, 0.0 }, float4 { -0.27, 0.0, -0.24, 0.0 }, 1.1, 1.1, 0.75);
    return stars;
}

fn main() {
    guard gfx::open("Goose と WebGPU", 760, 500) else { print("WebGPU を使えません: ", gfx::error()); return; }
    defer gfx::close();

    // 星を動かす計算。GPU の中で、たくさんの星を同時に進める
    let move = gfx::compute_pipeline(embed_shader("comp", """
        #version 450
        layout(local_size_x = 64) in;
        struct Star { vec4 place; vec4 speed; };
        layout(std430, set = 1, binding = 0) buffer Stars { Star stars[]; };
        layout(set = 2, binding = 0) uniform Now { vec4 a; vec4 b; vec4 dt; };
        vec3 pull(vec4 c, vec3 p) {
            vec3 d = c.xyz - p;
            float r = dot(d, d) + 0.02;
            return d * c.w / (r * sqrt(r));
        }
        void main() {
            uint i = gl_GlobalInvocationID.x;
            if (i >= uint(dt.y)) return;
            vec3 p = stars[i].place.xyz;
            vec3 v = stars[i].speed.xyz;
            v += (pull(a, p) + pull(b, p)) * dt.x;
            stars[i].place.xyz = p + v * dt.x;
            stars[i].speed.xyz = v;
        }
        """));
    // 星 1 つを、いつもこちらを向く小さな四角で描く
    let vs = embed_shader("vert", """
        #version 450
        struct Star { vec4 place; vec4 speed; };
        layout(std430, set = 0, binding = 0) readonly buffer Stars { Star stars[]; };
        layout(set = 1, binding = 0) uniform Eye { mat4 view_proj; vec4 right; vec4 up; };
        layout(location = 0) out vec2 v_at;
        layout(location = 1) out vec3 v_color;
        void main() {
            Star s = stars[gl_VertexIndex / 6];
            int k = gl_VertexIndex % 6;
            vec2 at = vec2((k == 1 || k == 2 || k == 4) ? 1.0 : -1.0, (k == 2 || k == 4 || k == 5) ? 1.0 : -1.0);
            float fast = clamp(length(s.speed.xyz) * 0.45, 0.0, 1.0);
            vec3 cold = mix(vec3(0.25, 0.45, 1.0), vec3(1.0, 0.35, 0.45), clamp(s.place.w, 0.0, 1.0));
            v_color = mix(cold, vec3(1.0, 0.9, 0.7), fast) * 0.2;
            v_at = at;
            gl_Position = view_proj * vec4(s.place.xyz + (right.xyz * at.x + up.xyz * at.y) * 0.011, 1.0);
        }
        """);
    let fs = embed_shader("frag", """
        #version 450
        layout(location = 0) in vec2 v_at;
        layout(location = 1) in vec3 v_color;
        layout(location = 0) out vec4 result;
        void main() {
            float light = max(1.0 - dot(v_at, v_at), 0.0);
            result = vec4(v_color * light, 1.0);
        }
        """);
    let draw = gfx::pipeline(vs, fs, gfx::PipelineDesc { blend: gfx::BLEND_ADD });

    var r = rng { 9 };
    let usage = gfx::BUFFER_STORAGE | gfx::BUFFER_COMPUTE_WRITE;
    var stars = gfx::buffer(usage, bytes_of(start(r)));
    var a = float4 { -1.6, 0.0, 0.0, 1.0 };             // 銀河の中心と重さ
    var b = float4 { 1.8, 0.3, 0.0, 0.7 };
    var va = float3 { 0.18, 0.0, 0.16 };
    var vb = float3 { -0.27, 0.0, -0.24 };

    while gfx::frame() {
        if gfx::key_pressed("Escape") { break; }
        if gfx::key_pressed("Space") {
            gfx::release(stars);
            stars = gfx::buffer(usage, bytes_of(start(r)));
            a = float4 { -1.6, 0.0, 0.0, 1.0 };
            b = float4 { 1.8, 0.3, 0.0, 0.7 };
            va = float3 { 0.18, 0.0, 0.16 };
            vb = float3 { -0.27, 0.0, -0.24 };
        }
        let dt = (min(gfx::delta_time(), 0.04) * 0.45) as f32;
        // 中心どうしも、引き合って動く
        let dx = b.x - a.x;
        let dy = b.y - a.y;
        let dz = b.z - a.z;
        let q = dx * dx + dy * dy + dz * dz + 0.1;
        let f = dt / (q * sqrt(q));
        va = va + float3 { dx * f * b.w, dy * f * b.w, dz * f * b.w };
        vb = vb - float3 { dx * f * a.w, dy * f * a.w, dz * f * a.w };
        a = float4 { a.x + va.x * dt, a.y + va.y * dt, a.z + va.z * dt, a.w };
        b = float4 { b.x + vb.x * dt, b.y + vb.y * dt, b.z + vb.z * dt, b.w };

        gfx::uniforms(gfx::COMPUTE, 0, Now { a: a, b: b, step: float4 { dt, STARS, 0.0, 0.0 } });
        gfx::begin_compute([stars]);
        gfx::bind(move);
        gfx::dispatch((STARS + 63) / 64, 1, 1);
        gfx::end_compute();

        let size = gfx::screen_size();
        let mouse = gfx::mouse_pos();
        let turn = gfx::time() * 0.12 + mouse.x / size.x * 3.0;
        let high = 0.5 + mouse.y / size.y;
        let eye = float3 { (sin(turn) * 4.2) as f32, high * 2.0, (cos(turn) * 4.2) as f32 };
        let front = normalize(float3_0 - eye);
        let right = normalize(cross(front, float3 { 0.0, 1.0, 0.0 }));
        let up = cross(right, front);
        let see = gfx::mul(gfx::perspective(0.9, size.x as f32 / size.y, 0.05, 50.0),
                           gfx::look_at(eye, float3_0, float3 { 0.0, 1.0, 0.0 }));
        gfx::begin_pass(gfx::screen(), gfx::Texture { 0 }, float4 { 0.01, 0.012, 0.03, 1.0 });
        gfx::bind(draw);
        gfx::bind_storage_buffer(gfx::VERTEX, 0, stars);
        gfx::uniforms(gfx::VERTEX, 0, Eye { view_proj: see, right: float4 { right.x, right.y, right.z, 0.0 },
                                            up: float4 { up.x, up.y, up.z, 0.0 } });
        gfx::draw(STARS * 6);
        gfx::end_pass();
    }
}
