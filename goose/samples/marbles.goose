// はねるガラス玉のレイトレーシング。画面を 150 枚のタイルに分け、職人 (スレッド) たちが待ち行列から取って塗る。  goose marbles.goose
// スペースで、どのタイルを誰が塗ったかの色を出す・消す。マウスで見る向きが変わる。ESC で終わる
import std;
import math;
import neo9;

const W = 960;
const H = 600;
const TW = 64;
const TH = 60;
const COLS = W / TW;
const ROWS = H / TH;
const BALLS = 10;

struct Ball { x: f64, y: f64, z: f64, r: f64, vx: f64, vy: f64, vz: f64, cr: f64, cg: f64, cb: f64 }
struct Scene { balls: Ball[BALLS], angle: f64 }
struct Job { tile: i64, scene: Scene }                  // tile が -1 なら仕事は終わり
struct Tile { tile: i64, who: i64, cells: u32[] }       // 塗り終わったタイル。1 つの値のまま待ち行列を渡る
struct Hit { ball: i64, t: f64 }

// 点 (x,y,z) から (dx,dy,dz) へ進んで、最初に当たる玉。なければ ball は -1
fn cast(s: const Scene&, x: f64, y: f64, z: f64, dx: f64, dy: f64, dz: f64) -> Hit {
    var hit = Hit { ball: -1, t: 1000000.0 };
    for &b, i in s.balls {
        let ox = x - b.x;
        let oy = y - b.y;
        let oz = z - b.z;
        let h = ox * dx + oy * dy + oz * dz;
        let c = ox * ox + oy * oy + oz * oz - b.r * b.r;
        let q = h * h - c;
        if q > 0.0 {
            let t = -h - sqrt(q);
            if t > 0.001 && t < hit.t { hit = Hit { ball: i, t: t }; }
        }
    }
    return hit;
}

fn trace(s: const Scene&, x0: f64, y0: f64, z0: f64, dx0: f64, dy0: f64, dz0: f64) -> u32 {
    var x = x0;
    var y = y0;
    var z = z0;
    var dx = dx0;
    var dy = dy0;
    var dz = dz0;
    var r = 0.0;
    var g = 0.0;
    var b = 0.0;
    var left = 1.0;                                     // 残りの光。はね返るたびに減る
    for bounce in 4 {
        let hit = cast(s, x, y, z, dx, dy, dz);
        let floor_t = if dy < -0.0001 { -y / dy } else { 1000000.0 };
        if hit.ball < 0 && floor_t > 60.0 {             // 空
            let k = clamp(dy, 0.0, 1.0);
            r += left * (0.95 - 0.70 * k);
            g += left * (0.62 - 0.32 * k);
            b += left * (0.55 + 0.15 * k);
            break;
        }
        var nx = 0.0;
        var ny = 1.0;
        var nz = 0.0;
        var cr = 0.0;
        var cg = 0.0;
        var cb = 0.0;
        var mirror = 0.22;
        let on_floor = floor_t < hit.t;
        let t = min(floor_t, hit.t);
        x += dx * t;
        y += dy * t;
        z += dz * t;
        if on_floor {
            let odd = (floor(x) as i64 + floor(z) as i64) & 1;
            let c = if odd == 0 { 0.88 } else { 0.16 };
            cr = c;
            cg = c * 0.95;
            cb = c * 0.90;
        } else {
            let o = s.balls[hit.ball];
            nx = (x - o.x) / o.r;
            ny = (y - o.y) / o.r;
            nz = (z - o.z) / o.r;
            cr = o.cr;
            cg = o.cg;
            cb = o.cb;
            mirror = 0.45;
        }
        // 光は左上の手前から。さえぎる玉があれば影
        let lx = -0.48;
        let ly = 0.78;
        let lz = -0.40;
        let shade = cast(s, x + nx * 0.001, y + ny * 0.001, z + nz * 0.001, lx, ly, lz).ball >= 0;
        let lit = if shade { 0.0 } else { max(nx * lx + ny * ly + nz * lz, 0.0) };
        let k = left * (1.0 - mirror) * (0.25 + 0.85 * lit);
        r += k * cr;
        g += k * cg;
        b += k * cb;
        let d = 2.0 * (dx * nx + dy * ny + dz * nz);
        dx -= d * nx;
        dy -= d * ny;
        dz -= d * nz;
        if !shade && !on_floor {
            let shine = max(dx * lx + dy * ly + dz * lz, 0.0);
            let s2 = shine * shine * shine * shine;
            let s8 = s2 * s2 * s2 * s2 * s2 * s2;
            r += left * s8;
            g += left * s8;
            b += left * s8;
        }
        left *= mirror;
        x += nx * 0.001;
        y += ny * 0.001;
        z += nz * 0.001;
    }
    return (min(r, 1.0) * 255.0) as u32 << 16 | (min(g, 1.0) * 255.0) as u32 << 8 | (min(b, 1.0) * 255.0) as u32;
}

// タイルを 1 枚塗る
fn paint(tile: i64, s: const Scene&) -> u32[>..] {
    let sa = sin(s.angle);
    let ca = cos(s.angle);
    let left = tile % COLS * TW;
    let top = tile / COLS * TH;
    var cells: u32[>..] = [];
    for y in TH {
        for x in TW {
            let u = (left + x - W / 2) / 520.0;
            let v = (H / 2 - top - y) / 520.0 - 0.22;
            let n = 1.0 / sqrt(u * u + v * v + 1.0);
            // 目は、中心のまわりを回る
            cells.push(trace(s, -sa * 9.0, 3.4, -ca * 9.0, (u * ca + sa) * n, v * n, (ca - u * sa) * n));
        }
    }
    return cells;
}

// 職人。仕事を取り、タイルを塗って返す。これをくり返す
thread_fn worker(who: i64) {
    loop {
        let job = qget<Job>();
        guard job.tile >= 0 else { break; }
        qput(Tile { tile: job.tile, who: who, cells: paint(job.tile, job.scene) });
    }
}
// 玉を動かす。壁と床ではね、玉どうしもぶつかる
fn step(s: Scene&) {
    for &b in s.balls {
        b.vy -= 0.006;
        b.x += b.vx;
        b.y += b.vy;
        b.z += b.vz;
        if b.y < b.r { b.y = b.r; b.vy = max(-b.vy * 0.98, 0.09 + b.r * 0.06); }
        if b.x < -3.6 { b.x = -3.6; b.vx = -b.vx; }
        if b.x > 3.6 { b.x = 3.6; b.vx = -b.vx; }
        if b.z < -3.0 { b.z = -3.0; b.vz = -b.vz; }
        if b.z > 4.0 { b.z = 4.0; b.vz = -b.vz; }
    }
    for i in BALLS {
        for j in i + 1..BALLS {
            let p = s.balls[i];
            let q = s.balls[j];
            let dx = q.x - p.x;
            let dy = q.y - p.y;
            let dz = q.z - p.z;
            let d = sqrt(dx * dx + dy * dy + dz * dz) + 0.0001;
            let near = ((p.vx - q.vx) * dx + (p.vy - q.vy) * dy + (p.vz - q.vz) * dz) / d;
            if d < p.r + q.r && near > 0.0 {
                s.balls[i].vx -= near * dx / d;
                s.balls[i].vy -= near * dy / d;
                s.balls[i].vz -= near * dz / d;
                s.balls[j].vx += near * dx / d;
                s.balls[j].vy += near * dy / d;
                s.balls[j].vz += near * dz / d;
                neo9::tone(i as i32 % 4, 500 + 90 * j, 60.0);
            }
        }
    }
}

fn main() {
    guard neo9::open("Goose のガラス玉", W, H) else { print("窓を開けません"); return; }
    var r = rng { 5 };
    var scene = Scene { .. };
    for &b, i in scene.balls {
        let c = neo9::hsv(i * 36, 0.8, 1.0);
        b = Ball { x: -3.0 + (i % 5) * 1.5, y: 1.5 + r.rand_int(200) / 100.0, z: -1.5 + i / 5 * 2.4, r: 0.38 + (i * 7 % 5) * 0.09,
                   vx: (r.rand_int(100) - 50) / 1200.0, vy: 0.0, vz: (r.rand_int(100) - 50) / 1200.0,
                   cr: (c >> 16 & 255) / 255.0, cg: (c >> 8 & 255) / 255.0, cb: (c & 255) / 255.0 };
    }
    for i in 4 { neo9::vol(i as i32, 0.15); }
    let n = max(1, hardware_threads());
    var ids: i64[>..] = [];
    for i in n { ids.push(thread_spawn(worker, i)); }
    var pixels: u32[>..] = [];
    pixels.resize(W * H, 0);
    var who: i64[>..] = [];
    who.resize(COLS * ROWS, 0);
    var show_who = true;
    var turn = 0.0;
    var speed = 0.0;
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        if k == 32 { show_who = !show_who; }
        step(scene);
        turn += 0.004;
        scene.angle = turn + (neo9::mousex() - W / 2) * 0.002;

        let t0 = neo9::ms();
        for i in COLS * ROWS { qput(Job { tile: i, scene: scene }); }
        // 塗り終わった順に届く。順番はばらばらでよい
        for i in COLS * ROWS {
            let done = qget<Tile>();
            who[done.tile] = done.who;
            let at = done.tile / COLS * TH * W + done.tile % COLS * TW;
            for y in TH {
                for x in TW { pixels[at + y * W + x] = done.cells[y * TW + x]; }
            }
        }
        speed = speed * 0.9 + (neo9::ms() - t0) * 0.1;

        neo9::blit(pixels);
        if show_who {
            for &w, i in who {
                neo9::color(neo9::hsv(w * 360.0 / n, 0.85, 1.0));
                neo9::alpha(60);
                neo9::bar(i % COLS * TW, i / COLS * TH, TW, TH);
                neo9::alpha(255);
                neo9::box(i % COLS * TW + 1, i / COLS * TH + 1, TW - 3, TH - 3);
            }
        }
        neo9::color(0xffffff);
        neo9::font(16.0, 0);
        neo9::text(12.0, 10.0, str("職人 ", n, " 人   1 枚 ", speed as i64, " ミリ秒   スペース 塗った人の色  ESC 終わり"));
        neo9::show();
    }
    for i in n { qput(Job { tile: -1, scene: scene }); }
    for id in ids { thread_wait(id); }
}
