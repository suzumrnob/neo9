// 夕焼けの空を、3000 羽のガチョウが 3 つの群れで飛ぶ。1 羽ずつの判断を、コアの数で手分けする (par for)。  goose geese.goose
// マウスを追いかける。左ボタンでタカになって追い散らす。スペースで一斉に鳴く。ESC で終わる
import std;
import math;
import neo9;

const W = 960;
const H = 600;
const N = 3000;
const CELL = 40;                 // 近くの仲間を探すための升目の大きさ
const GW = W / CELL;
const GH = H / CELL;

struct Goose { x: f64, y: f64, vx: f64, vy: f64, size: f64, flap: f64 }

fn cell_of(x: f64, y: f64) -> i64 {
    let cx = clamp(x as i64 / CELL, 0, GW - 1);
    let cy = clamp(y as i64 / CELL, 0, GH - 1);
    return cy * GW + cx;
}

// 1 羽の次の動き。仲間 (flock) は読むだけなので、何羽でも同時に計算できる
fn think(me: Goose, flock: const Goose[:], start: const i64[:], order: const i64[:], tx: f64, ty: f64, hawk: bool) -> Goose {
    var g = me;
    var n = 0;
    var ax = 0.0;
    var ay = 0.0;
    var mx = 0.0;
    var my = 0.0;
    var sx = 0.0;
    var sy = 0.0;
    let cx = clamp(g.x as i64 / CELL, 0, GW - 1);
    let cy = clamp(g.y as i64 / CELL, 0, GH - 1);
    for yy in max(cy - 1, 0)..min(cy + 2, GH) {
        for xx in max(cx - 1, 0)..min(cx + 2, GW) {
            let c = yy * GW + xx;
            let count = start[c + 1] - start[c];
            for j in min(count, 14) {                   // 混んだ升では、とびとびに 14 羽だけ見る
                let o = flock[order[start[c] + j * count / min(count, 14)]];
                let dx = o.x - g.x;
                let dy = o.y - g.y;
                let d = dx * dx + dy * dy;
                if d > 0.0 && d < 1600.0 {
                    n++;
                    ax += o.vx;
                    ay += o.vy;
                    mx += dx;
                    my += dy;
                    if d < 420.0 { sx -= dx / (d + 8.0); sy -= dy / (d + 8.0); }
                }
            }
        }
    }
    if n > 0 {
        g.vx += (ax / n - g.vx) * 0.06 + mx / n * 0.001 + sx * 1.1;     // 向きをそろえる、集まる、ぶつからない
        g.vy += (ay / n - g.vy) * 0.06 + my / n * 0.001 + sy * 1.1;
    }
    let dx = tx - g.x;
    let dy = ty - g.y;
    let d = sqrt(dx * dx + dy * dy) + 1.0;
    if hawk {
        if d < 170.0 { g.vx -= dx / d * 1.3; g.vy -= dy / d * 1.3; }
    } else {
        g.vx += dx / d * 0.045;
        g.vy += dy / d * 0.045;
    }
    if g.x < 30.0 { g.vx += 0.25; }
    if g.x > W - 30 { g.vx -= 0.25; }
    if g.y < 30.0 { g.vy += 0.25; }
    if g.y > H - 90 { g.vy -= 0.3; }
    let v = sqrt(g.vx * g.vx + g.vy * g.vy) + 0.001;
    let want = clamp(v, 1.6, if hawk { 6.0 } else { 3.6 });
    g.vx *= want / v;
    g.vy *= want / v;
    g.x += g.vx;
    g.y += g.vy;
    g.flap += 0.18 + want * 0.05;
    return g;
}

fn draw(g: Goose) {
    let v = sqrt(g.vx * g.vx + g.vy * g.vy) + 0.001;
    let ux = g.vx / v * g.size;
    let uy = g.vy / v * g.size;
    let w = 1.3 + sin(g.flap) * 0.9;           // 羽ばたき
    // 首と体、それから左右の羽
    neo9::tri(g.x + ux * 2.2, g.y + uy * 2.2, g.x - ux - uy * 0.35, g.y - uy + ux * 0.35, g.x - ux + uy * 0.35, g.y - uy - ux * 0.35);
    neo9::tri(g.x + ux * 0.5, g.y + uy * 0.5, g.x - ux * 0.5, g.y - uy * 0.5, g.x - ux - uy * w, g.y - uy + ux * w);
    neo9::tri(g.x + ux * 0.5, g.y + uy * 0.5, g.x - ux * 0.5, g.y - uy * 0.5, g.x - ux + uy * w, g.y - uy - ux * w);
}

fn main() {
    guard neo9::open("ガチョウの群れ", W, H) else { print("窓を開けません"); return; }
    var r = rng { 9 };
    var flock: Goose[>..] = [];
    for i in N {
        let a = r.rand_int(628) / 100.0;
        flock.push(Goose { x: r.rand_int(W), y: r.rand_int(H - 120), vx: cos(a) * 2.0, vy: sin(a) * 2.0,
                           size: 2.4 + r.rand_int(100) / 40.0, flap: r.rand_int(628) / 100.0 });
    }
    var next: Goose[>..] = [];
    next.append(flock);
    var start: i64[>..] = [];
    var fillp: i64[>..] = [];
    var order: i64[>..] = [];
    order.resize(N, 0);
    neo9::vol(0, 0.25);
    neo9::vol(1, 0.25);
    var frame = 0;
    var speed = 0.0;
    var lastx = neo9::mousex();
    var lasty = neo9::mousey();
    var still = 1000;                          // マウスが動かなくなってからのコマ数
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        let hawk = neo9::mouseb() == 1;
        if neo9::mousex() != lastx || neo9::mousey() != lasty || hawk { still = 0; } else { still++; }
        lastx = neo9::mousex();
        lasty = neo9::mousey();
        // マウスがしばらく止まっていたら、3 つの群れが、それぞれ 8 の字を描いて飛ぶ
        let t = frame * 0.008;
        let led = still < 180;

        // どの升に誰がいるかの表を作る
        start.clear();
        start.resize(GW * GH + 1, 0);
        for &g in flock { start[cell_of(g.x, g.y) + 1] += 1; }
        for c in GW * GH { start[c + 1] += start[c]; }
        fillp.clear();
        fillp.append(start);
        for &g, i in flock {
            let c = cell_of(g.x, g.y);
            order[fillp[c]] = i;
            fillp[c] += 1;
        }

        // ここが手分け。i 番目は next[i] だけに書く。混ざらないことは、コンパイラーが確かめる
        let t0 = neo9::ms();
        par for &g, i in next {
            let u = t + i % 3 * 2.1;
            let tx = if led { lastx as f64 } else { W * (0.5 + 0.40 * sin(u)) };
            let ty = if led { lasty as f64 } else { H * (0.42 + 0.30 * sin(u * 2.0)) };
            g = think(flock[i], flock, start, order, tx, ty, hawk);
        }
        par for &g, i in flock { g = next[i]; }
        speed = speed * 0.95 + (neo9::ms() - t0) * 0.05;

        neo9::grad(0.0, 0.0, W, H, 0x2b1b54, 0xff9a4a);
        neo9::color(0xffe2a0);
        neo9::disc(W * 0.7, H - 120, 62.0);
        neo9::color(0x3a1c3f);
        for i in 7 { neo9::ellipse(i * 170, H + 20, 150.0, 60 + (i * 37) % 50); }
        neo9::color(0x1c1026);
        for &g, i in flock { if i % 3 == 1 { draw(g); } }
        neo9::color(0xffc27a);
        for &g, i in flock { if i % 3 == 2 { draw(g); } }
        neo9::color(0xfff4e6);
        for &g, i in flock { if i % 3 == 0 { draw(g); } }
        if hawk {
            neo9::color(0xd03020);
            draw(Goose { x: lastx, y: lasty, vx: 1.0, vy: 0.3, size: 13.0, flap: frame * 0.3 });
        }
        if k == 32 || (hawk && frame % 9 == 0) || r.rand_int(90) == 0 {
            neo9::tone((frame % 2) as i32, 300 + r.rand_int(260), 90.0);           // ガァ
        }
        neo9::color(0xffffff);
        neo9::font(16.0, 0);
        neo9::text(12.0, 10.0, str(N, " 羽   考える時間 ", (speed * 10.0) as i64 / 10, ".", (speed * 10.0) as i64 % 10, " ミリ秒   左ボタン タカ  スペース 鳴く  ESC 終わり"));
        neo9::show();
        frame++;
    }
}
