// 5 万個の粒が、マウスに集まって渦を巻く。  goose swarm.goose
// 左ボタンで引き寄せ、右ボタンで押しのける。ESC で終わる
import std;
import math;
import neo9;

const W = 960;
const H = 600;
const N = 50000;

struct Dot { x: f32, y: f32, vx: f32, vy: f32 }

fn main() {
    guard neo9::open("Goose の粒", W, H) else { print("窓を開けません"); return; }
    var r = rng { 7 };
    var dots: Dot[>..] = [];
    for i in N {
        dots.push(Dot { r.rand_int(W), r.rand_int(H), 0.0, 0.0 });
    }
    var light: u32[>..] = [];
    light.resize(W * H, 0);
    var frames = 0;
    var t0 = neo9::ms();
    var speed = 0.0;
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        let b = neo9::mouseb();
        let mx = neo9::mousex() as f32;
        let my = neo9::mousey() as f32;
        let pull: f32 = if b == 2 { -60.0 } else if b == 1 { 90.0 } else { 18.0 };
        // 前の光を少しずつ暗くする
        for i in light.len {
            let c = light[i];
            light[i] = ((c >> 1) & 0x7f7f7f) + ((c >> 2) & 0x3f3f3f) + ((c >> 3) & 0x1f1f1f);
        }
        for &d in dots {
            let dx = mx - d.x;
            let dy = my - d.y;
            let q = pull / (dx * dx + dy * dy + 900.0);
            d.vx = (d.vx + (dx - dy * 0.6) * q) * 0.985;
            d.vy = (d.vy + (dy + dx * 0.6) * q) * 0.985;
            d.x += d.vx;
            d.y += d.vy;
            if d.x < 0.0 { d.x += W; }
            if d.y < 0.0 { d.y += H; }
            if d.x >= W { d.x -= W; }
            if d.y >= H { d.y -= H; }
            let px = d.x as i64;
            let py = d.y as i64;
            if px >= 0 && py >= 0 && px < W && py < H {
                let v = min(d.vx * d.vx + d.vy * d.vy, 300.0) / 300.0;
                let c = ((40.0 + 210.0 * v) as u32 << 16) | ((90.0 + 80.0 * (1.0 - v)) as u32 << 8) | (250.0 - 200.0 * v) as u32;
                light[py * W + px] = light[py * W + px] | c;
            }
        }
        neo9::blit(light);
        frames += 1;
        if frames % 30 == 0 {
            let t = neo9::ms();
            speed = 30000.0 / (t - t0);
            t0 = t;
        }
        neo9::color(0xffffff);
        neo9::font(16.0, 0);
        neo9::text(12.0, 10.0, str(N, " 個   ", speed as i64, " コマ/秒"));
        neo9::show();
    }
}
