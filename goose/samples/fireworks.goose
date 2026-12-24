// 水辺の花火大会。6 万個の火の粉と、水に映る絵を、コアの数で手分けする (par for)。  goose fireworks.goose
// クリックした所に上がる。スペースで一斉に打ち上げ。ときどきネズミの顔が開く (M でいつでも)。ESC で終わる
import std;
import math;
import neo9;

const W = 960;
const H = 600;
const SEA = 450;                 // ここから下は水
const N = 60000;

struct Spark { x: f64, y: f64, vx: f64, vy: f64, life: f64, fade: f64, drag: f64, color: u32 }
struct Rocket { x: f64, y: f64, vy: f64, top: f64, kind: i64, hue: f64 }

// 2 つの光を足す。色ごとに 255 で止める
fn glow(a: u32, b: u32) -> u32 {
    let r = min((a >> 16 & 255) + (b >> 16 & 255), 255);
    let g = min((a >> 8 & 255) + (b >> 8 & 255), 255);
    let c = min((a & 255) + (b & 255), 255);
    return r << 16 | g << 8 | c;
}

// 光を k / 256 に弱める
fn dim(c: u32, k: u32) -> u32 {
    return ((c >> 16 & 255) * k >> 8) << 16 | ((c >> 8 & 255) * k >> 8) << 8 | ((c & 255) * k >> 8);
}

fn unit(r: rng&) -> f64 { return r.rand_int(100000) / 100000.0; }

struct Dot { x: f64, y: f64, color: u32 }

fn ring(a: f64, x: f64, y: f64, r: f64, color: u32) -> Dot { return Dot { x: x + cos(a) * r, y: y + sin(a) * r, color: color }; }

// ネズミの顔の点を 1 つ選ぶ。a は 0 から TAU まで、q は 0 から 1 までの乱数
fn mouse(i: i64, a: f64, q: f64) -> Dot {
    let side = if i % 2 == 0 { 1.0 } else { -1.0 };
    let part = i % 100;
    if part < 32 { return ring(a, 0.0, 0.6, 2.7, 0xffd9a0); }                       // 顔
    if part < 60 { return ring(a, side * 2.6, -2.1, 1.4, 0xffd9a0); }               // 耳
    if part < 68 { return ring(a, side * 2.6, -2.1, 0.8 * q, 0xff6f9c); }           // 耳の中
    if part < 76 { return ring(a, side * 0.95, 0.1, 0.32 * q, 0x70e0ff); }          // 目
    if part < 81 { return ring(a, 0.0, 1.0, 0.34 * q, 0xff6f9c); }                  // 鼻
    if part < 90 { return ring(0.5 + q * 2.14, 0.0, 1.2, 1.15, 0xffffff); }         // 口
    let up = (i / 100 % 3 - 1) as f64;                                              // ひげ
    return Dot { x: side * (1.5 + q * 2.0), y: 1.1 + up * (0.25 + q * 0.45), color: 0xc8d0ff };
}

// 花火が開く。sparks は輪のように使い、古い火の粉から上書きする
fn burst(sparks: Spark[:], at: i64&, r: rng&, k: Rocket) {
    let n = if k.kind == 3 { 1400 } else { 2200 };
    let c1 = neo9::hsv(k.hue, 0.75, 1.0) as u32;
    let c2 = neo9::hsv(k.hue + 140.0, 0.55, 1.0) as u32;
    for i in n {
        let a = unit(r) * TAU;
        var vx = 0.0;
        var vy = 0.0;
        var color = c1;
        var fade = 0.009 + unit(r) * 0.006;
        var drag = 0.975;
        if k.kind == 0 {                                 // 菊: 玉の形に広がる。芯は別の色
            let z = unit(r) * 2.0 - 1.0;
            let q = sqrt(1.0 - z * z);
            let v = if i % 4 == 0 { 2.4 } else { 5.2 };
            vx = cos(a) * q * v;
            vy = sin(a) * q * v;
            if i % 4 == 0 { color = c2; }
        } else if k.kind == 1 {                          // 輪: 傾いた輪が 2 つ
            let v = 4.6 + unit(r) * 0.25;
            let s = if i % 2 == 0 { 0.35 } else { 0.95 };
            vx = cos(a) * v;
            vy = sin(a) * v * s;
            if i % 2 == 0 { color = c2; }
        } else if k.kind == 2 {                          // ハート
            let s = sin(a);
            vx = 16.0 * s * s * s * 0.27;
            vy = -(13.0 * cos(a) - 5.0 * cos(2.0 * a) - 2.0 * cos(3.0 * a) - cos(4.0 * a)) * 0.27;
            color = 0xff4f7d;
        } else if k.kind == 4 {                          // ネズミの顔: 形がくずれないように、みな同じ速さで消える
            let d = mouse(i, a, unit(r));
            vx = d.x * 1.15;
            vy = d.y * 1.15;
            color = d.color;
            fade = 0.0075;
        } else {                                         // 柳: 金色で、ゆっくり長く垂れる
            let v = unit(r) * 4.4;
            vx = cos(a) * v;
            vy = sin(a) * v - 0.8;
            color = 0xffb84a;
            fade = 0.0045 + unit(r) * 0.002;
            drag = 0.968;
        }
        let j = (at + i) % sparks.len;
        sparks[j] = Spark { x: k.x, y: k.y, vx: vx, vy: vy, life: 1.0, fade: fade, drag: drag, color: color };
    }
    at = (at + n) % sparks.len;
}

fn any_kind(r: rng&) -> i64 { return if r.rand_int(10) == 0 { 4 } else { r.rand_int(4) }; }

fn launch(rockets: Rocket[>..]&, r: rng&, x: f64, top: f64, kind: i64) {
    if rockets.len < 40 {
        rockets.push(Rocket { x: x, y: SEA, vy: -sqrt((SEA - top) * 0.16), top: top, kind: kind, hue: r.rand_int(360) });
    }
}

fn main() {
    guard neo9::open("Goose の花火大会", W, H) else { print("窓を開けません"); return; }
    var r = rng { 2026 };
    var sparks: Spark[>..] = [];
    sparks.resize(N, Spark { x: 0.0, y: 0.0, vx: 0.0, vy: 0.0, life: 0.0, fade: 1.0, drag: 1.0, color: 0 });
    var rockets: Rocket[>..] = [];
    var light: u32[>..] = [];                  // 空の光。少しずつ暗くなるので、尾を引いて見える
    light.resize(W * SEA, 0);
    var view: u32[>..] = [];
    view.resize(W * H, 0);
    var stars: u32[>..] = [];
    stars.resize(W * SEA, 0);
    for i in 260 { stars[r.rand_int(W * SEA)] = 0x505868 + 0x101010 * r.rand_int(8) as u32; }
    var at = 0;
    var frame = 0;
    var held = 0;
    var speed = 0.0;
    for i in 4 { neo9::vol(i as i32, 0.5); neo9::wave(i as i32, 4); }      // 4 は雑音。ドーンの音に
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        let b = neo9::mouseb();
        if b != 0 && held == 0 { launch(rockets, r, neo9::mousex(), clamp(neo9::mousey() as f64, 40.0, 330.0), any_kind(r)); }
        held = b;
        if k == 32 { for i in 9 { launch(rockets, r, 90 + i * 97, 70 + r.rand_int(170), any_kind(r)); } }
        if k == 'm' || k == 'M' { launch(rockets, r, 200 + r.rand_int(W - 400), 130 + r.rand_int(60), 4); }
        if frame % 38 == 0 { launch(rockets, r, 100 + r.rand_int(W - 200), 60 + r.rand_int(190), any_kind(r)); }

        let t0 = neo9::ms();
        // 手分け 1: 空の光を暗くする
        par for &c in light { c = dim(c, 232); }
        // 手分け 2: 火の粉を 1 つずつ動かす
        par for &p in sparks {
            if p.life <= 0.0 { continue; }
            p.vx *= p.drag;
            p.vy = p.vy * p.drag + 0.035;
            p.x += p.vx;
            p.y += p.vy;
            p.life -= p.fade;
            if p.y >= SEA - 1 || p.x < 1.0 || p.x >= W - 1 { p.life = 0.0; }
        }
        speed = speed * 0.95 + (neo9::ms() - t0) * 0.05;

        // 光を置くのは 1 本で。同じ点に何人もが書くと混ざるため
        for &p in sparks {
            if p.life <= 0.0 || p.y < 1.0 { continue; }
            let i = p.y as i64 * W + p.x as i64;
            // 消えぎわは、ちらちらまたたく
            let q = if p.life < 0.35 && (i + frame) % 3 == 0 { 255 } else { (p.life * 200.0) as i64 };
            let c = dim(p.color, q as u32);
            light[i] = glow(light[i], c);
            if p.life > 0.6 { light[i + 1] = glow(light[i + 1], dim(c, 110)); light[i - 1] = glow(light[i - 1], dim(c, 110)); }
        }
        var i = 0;
        while i < rockets.len {
            let c = rockets[i];
            if c.y > 2.0 && c.y < SEA - 3 {
                let j = c.y as i64 * W + c.x as i64;
                light[j] = 0xffe8b0;
                light[j + W] = 0xffc060;
                light[j + W * 2] = 0xa06030;
            }
            rockets[i].y += c.vy;
            rockets[i].vy += 0.08;
            if c.y <= c.top || c.vy > -0.3 {
                burst(sparks, at, r, c);
                neo9::tone(i as i32 % 4, 160 + r.rand_int(160), 260.0);
                rockets[i] = rockets[rockets.len - 1];
                rockets.pop();
            } else { i++; }
        }

        // 手分け 3: 画面の横 1 列ずつ、空と、水に映ってゆれる空を作る
        let t1 = neo9::ms();
        par for y in H {
            let row = view.chunk(y, H);
            if y < SEA {
                let sky = (y / 9) as u32;
                let base = (sky / 3) << 16 | (sky / 3) << 8 | (14 + sky);
                for &c, x in row { c = glow(base, max(light[y * W + x], stars[y * W + x])); }
            } else {
                let d = y - SEA;
                let from = SEA - 2 - min(d * 3, SEA - 3);
                let wave = sin(d * 0.55 + frame * 0.09) * (1.5 + d * 0.06);
                for &c, x in row {
                    let sx = clamp(x + (wave + sin(x * 0.045 + frame * 0.05) * 2.0) as i64, 0, W - 1);
                    c = glow(0x040a1c, dim(light[from * W + sx], 150));
                }
            }
        }
        speed += (neo9::ms() - t1) * 0.05;
        neo9::blit(view);
        neo9::color(0xffffff);
        neo9::font(16.0, 0);
        neo9::text(12.0, 10.0, str("火の粉 ", N, " 個   手分けの時間 ", (speed * 10.0) as i64 / 10, ".", (speed * 10.0) as i64 % 10, " ミリ秒   クリック 打ち上げ  スペース 一斉に  M ネズミ  ESC 終わり"));
        neo9::show();
        frame++;
    }
}
