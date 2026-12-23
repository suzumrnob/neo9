// マンデルブロ集合の奥へ進み続ける。1 枚ごとの計算を、コアの数で手分けする。  goose mandel_mt.goose
// スペースで、手分けする (par for) と 1 本だけ、を切りかえて比べられる。ESC で終わる
import std;
import math;
import neo9;

const W = 960;
const H = 600;
const MAX = 400;

// y 番目の横 1 列を計算して、row に入れる
fn render(row: u32[:], y: i64, cx: f64, cy: f64, zoom: f64) {
    let scale = 3.2 / (W as f64 * zoom);
    let b = cy + (y - H / 2) as f64 * scale;
    for &c, x in row {
        let a = cx + (x - W / 2) as f64 * scale;
        var p = 0.0;
        var q = 0.0;
        var n = 0;
        while n < MAX && p * p + q * q <= 4.0 {
            let t = p * p - q * q + a;
            q = 2.0 * p * q + b;
            p = t;
            n++;
        }
        c = if n == MAX { 0 as u32 } else {
            let v = n * 7;
            ((v * 2 & 255) << 16 | (v & 255) << 8 | (120 + v / 2 & 255)) as u32
        };
    }
}

fn main() {
    guard neo9::open("Goose のスレッド", W, H) else { print("窓を開けません"); return; }
    neo9::fps(0.0);
    var pixels: u32[>..] = [];
    pixels.resize(W * H, 0);
    var par_on = true;
    var zoom = 1.0;
    var smooth = 0.0;
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        if k == 32 { par_on = !par_on; smooth = 0.0; }
        let t0 = neo9::ms();
        let z = zoom;
        let out = pixels[..];
        if par_on {
            // 列 y は、y 番目の計算だけが書く。混ざらないことは、コンパイラーが確かめる
            par for y in H { render(out.chunk(y, H), y, -0.743643887, 0.131825904, z); }
        } else {
            for y in H { render(out.chunk(y, H), y, -0.743643887, 0.131825904, z); }
        }
        let t = neo9::ms() - t0;
        smooth = if smooth == 0.0 { t } else { smooth * 0.9 + t * 0.1 };
        zoom = if zoom > 100000.0 { 1.0 } else { zoom * 1.02 };
        neo9::blit(pixels);
        neo9::color(0xffffff);
        neo9::font(16.0, 0);
        neo9::text(12.0, 10.0, str(if par_on { "手分け (par for)" } else { "1 本だけ" }, "  1 枚 ", smooth as i64, " ミリ秒   スペース 切りかえ  ESC 終わり"));
        neo9::show();
    }
}
