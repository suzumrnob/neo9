// 光の噴水: 3 つの言語で作った部品モジュールを、Goose が呼んで動かす
// run: shell </h0/PKG/goose/samples/fountain_parts/make ; goose fountain.goose
//   1 2 3  部品を 1 つずつ止める、動かす    スペース  花の形を変える    マウスを押す  粒を集める    ESC  終わる
// 部品のソースは、見本の fountain_parts/ にある。hue.b09 の色を変えて「コンパイルして実行」を押すと、部品だけが入れかわる
// (このプログラムで押すと、部品も元のものに戻る)
import std;
import neo9;

// C (spray.c): 2 万個の粒を覚えていて、動かし、光らせる
extern "spray" {
    fn emit(x: f64, y: f64, color: i32, n: i32);
    fn step(pixels: u32[:], w: i32, h: i32, mx: f64, my: f64, pull: f64) -> i32;
}
// BASIC09 (hue.b09): 時刻から色を決める。答えは参照 (&) で受け取る
extern "basic09:hue" {
    fn hue(t: f64, rgb: i32&);
}
// Modula-2 (Rose.mod): 花の形をした曲線の上の点
extern "modula2:Rose" {
    fn Point(petals: f64, t: f64, x: f64&, y: f64&);
}

const W = 900;
const H = 560;

fn label(y: f64, on: bool, s: const u8[:]) {
    neo9::color(if on { 0xffffff } else { 0x707070 });
    neo9::text(14.0, y, s);
}

fn main() {
    guard neo9::open("光の噴水", W, H) else { print("窓を開けません"); return; }
    var pixels: u32[>..] = [];
    pixels.resize(W * H, 0);
    var c = true;
    var basic = true;
    var modula = true;
    var petals = 5.0;
    var t = 0.0;
    var alive: i32 = 0;
    loop {
        let k = neo9::key();
        if k == neo9::ESC || k == 256 + neo9::ESC { break; }
        if k == '1' { c = !c; }
        if k == '2' { basic = !basic; }
        if k == '3' { modula = !modula; }
        if k == neo9::SPACE { petals = if petals >= 7.0 { 2.0 } else { petals + 1.0 }; }
        t += 0.012;

        for i in 3 {
            let u = t + i * 2.094;
            var x = 0.0;
            var y = 0.0;
            var rgb: i32 = 0x808080;
            if modula { Point(petals, u, x, y); }
            if basic { hue(u * 2.0, rgb); }
            if c { emit(W * 0.5 + x * 240.0, H * 0.5 + y * 240.0, rgb, 60); }
        }
        if c { alive = step(pixels, W, H, neo9::mousex(), neo9::mousey(), if neo9::mouseb() == 1 { 1.0 } else { 0.0 }); }

        neo9::blit(pixels);
        neo9::font(15.0, 0);
        label(12.0, c, str("1  C          粒 ", alive, " 個を動かす"));
        label(34.0, basic, "2  BASIC09   色を決める");
        label(56.0, modula, str("3  Modula-2  花の形 (", petals as i32, ")"));
        neo9::show();
    }
}
