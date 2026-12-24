// 式を打つと、その場でグラフになる。計算するのは、GitHub から取り寄せた C のライブラリー TinyExpr
// run: shell </h0/PKG/goose/samples/graph_parts/make ; goose graph.goose
//   式を打つ (x は横の位置、t は時間)    BackSpace  1 文字消す    上下  例を選ぶ    左右  広さを変える    ESC  終わる
// TinyExpr は neo9 用に作られたものではない。 pkg port が部品モジュールと、この import で使う宣言を作る (help pkg)
import std;
import neo9;
import tinyexpr from "/h0/PKG/tinyexpr";

const W = 900;
const H = 560;
const EXAMPLES: i32 = 6;

fn example(n: i32) -> const u8[:] {
    if n == 0 { return "2*sin(x*2+t)"; }
    if n == 1 { return "3*exp(-(x^2)/4)*cos(6*x-3*t)"; }     // TinyExpr は -x^2 を (-x)^2 と読む
    if n == 2 { return "x^3/9-x"; }
    if n == 3 { return "sqrt(9-x^2)"; }
    if n == 4 { return "sin(x)+sin(3*x+t)/3+sin(5*x+2*t)/5"; }
    return "tan(x)";
}

// x か y が v の所に、目もりの線を引く
fn grid(scale: f64) {
    var v = -100.0;
    while v <= 100.0 {
        let x = W * 0.5 + v * scale;
        let y = H * 0.5 - v * scale;
        neo9::color(if v == 0.0 { 0x7088a0 } else { 0x24303c });
        if x >= 0.0 && x <= W { neo9::line(x, 0.0, x, H); }
        if y >= 0.0 && y <= H { neo9::line(0.0, y, W, y); }
        v += 1.0;
    }
}

fn main() {
    guard neo9::open("式のグラフ", W, H) else { print("窓を開けません"); return; }
    var text: u8[>..] = [];
    var n: i32 = 0;
    text.append(example(n));
    var expr: i32 = 0;              // TinyExpr が作った式の番号。0 は「まだない」
    var wrong: i32 = 0;             // 間違いのある場所 (1 から)。0 は間違いなし
    var changed = true;
    var scale = 70.0;
    var t = 0.0;
    var points: f64[>..] = [];
    loop {
        let k = neo9::key();
        if k == neo9::ESC || k == 256 + neo9::ESC { break; }
        if k == 8 || k == 256 + 8 {
            if text.len > 0 { text.resize(text.len - 1, 0); changed = true; }
        } else if k == 256 + neo9::UP || k == 256 + neo9::DOWN {
            n = (n + (if k == 256 + neo9::DOWN { 1 } else { EXAMPLES - 1 })) % EXAMPLES;
            text.clear();
            text.append(example(n));
            changed = true;
        } else if k == 256 + neo9::RIGHT { scale = min(scale * 1.25, 400.0);
        } else if k == 256 + neo9::LEFT { scale = max(scale / 1.25, 12.0);
        } else if k >= 32 && k < 127 && text.len < 60 {
            text.push(k as! u8);
            changed = true;
        }
        if changed {
            // 打った文字を TinyExpr に渡して、計算できる形にしてもらう
            if expr != 0 { tinyexpr::te_free(expr); }
            expr = tinyexpr::te_compile_x(text, wrong);
            changed = false;
        }
        t += 1.0 / 60.0;

        neo9::clear(0x10161c);
        neo9::pen(1.0);
        grid(scale);
        if expr != 0 {
            neo9::color(0x40e0a0);
            neo9::pen(3.0);
            for i in W + 1 {
                let y = tinyexpr::te_eval_x(expr, (i - W * 0.5) / scale, t);
                // 計算できない所と、上下に大きく飛び出す所では、線を切る
                if y * scale > -2000.0 && y * scale < 2000.0 {
                    points.push(i);
                    points.push(H * 0.5 - y * scale);
                } else {
                    if points.len >= 4 { neo9::polyline(points); }
                    points.clear();
                }
            }
            if points.len >= 4 { neo9::polyline(points); }
            points.clear();
        }

        neo9::color(0x05080c);
        neo9::bar(0.0, 0.0, W, 64.0);
        neo9::font(24.0, 4);
        neo9::color(if expr != 0 { 0xffffff } else { 0xff9080 });
        neo9::text(14.0, 8.0, str("y = ", text, "_"));
        neo9::font(14.0, 0);
        neo9::color(0x90a0b0);
        if expr != 0 { neo9::text(14.0, 42.0, "式を打つ (x と t が使えます)   上下 例   左右 広さ   ESC 終わる");
        } else { neo9::text(14.0, 42.0, str(wrong, " 文字目のあたりが、式として読めません")); }
        neo9::show();
    }
    if expr != 0 { tinyexpr::te_free(expr); }
}
