import std;
import math;
import r from "/h0/PKG/r";

fn main() {
    var x: f64[>..] = [];
    var y: f64[>..] = [];
    var z: f64[>..] = [];
    for i in 120 {
        let a = (i * 37 % 120) / 12.0;
        let b = (i * 53 % 120) / 12.0;
        x.push(a);
        y.push(b);
        z.push(3.0 + 1.2 * a - 0.7 * b + sin(i * 1.7) * 1.5);
    }
    r::begin3d("点と回帰の面 (Goose)");
    r::labels3d("広さ", "駅から", "家賃");
    r::points3d(x, y, z, 0xd03030);
    print("r2 ", r::fit3d("lm"));
    r::show3d();
    r::begin3d("波 (Goose)");
    r::surface3d(-3.0, 3.0, -3.0, 3.0) { x, y => sin(x) * cos(y) };
    r::show3d();
    print("ok");
}
