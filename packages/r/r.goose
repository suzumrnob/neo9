// R: 統計とグラフの R を、Goose の部品のように使う
//     let m = r::mean(x);
//     let line = r::lm(x, y);                                   // line.slope  line.intercept  line.r2
//     r::plot(x, y, r::Plot { main: "題", col: "red", .. });    // グラフは窓に出る
//     r::num("quantile", x, 0.9)                                // ほかの R の関数は名前で。答えは num 数 nums 数の並び text 文字 run なし
//     r::num("round", 3.14159, r::opt("digits", 2))             // 名前つきの引数は opt で
//     r::eval("summary(mtcars)")                                // R の式をそのまま。答えは文字
// R の中でまちがいが起きたら、説明を出して止まる
namespace r;
import std;

extern "rlib" {
    fn r_open() -> i32;
    fn r_begin(f: const u8[:]);
    fn r_name(s: const u8[:]);
    fn r_str(s: const u8[:]);
    fn r_raw(s: const u8[:]);
    fn r_num(v: f64);
    fn r_vec(v: const f64[:]);
    fn r_send() -> i32;
    fn r_eval(s: const u8[:]) -> i32;
    fn r_len() -> i32;
    fn r_copy(out: u8[:]);
    fn r_count() -> i32;
    fn r_nums(out: f64[:]);
    fn r3_begin(title: const u8[:]);
    fn r3_labels(x: const u8[:], y: const u8[:], z: const u8[:]);
    fn r3_points(x: const f64[:], y: const f64[:], z: const f64[:], color: i32) -> i32;
    fn r3_surface(x: const f64[:], y: const f64[:], z: const f64[:]) -> i32;
    fn r3_matrix(code: const u8[:]) -> i32;
    fn r3_fit(how: const u8[:]) -> i32;
    fn r3_show() -> i32;
}

// ----- 渡す値 -----
fn put(v: f64) { r_num(v); }
fn put(v: i64) { r_num(v); }
fn put(v: bool) { r_raw(if v { "TRUE" } else { "FALSE" }); }
fn put(v: const u8[:]) { r_str(v); }
fn put(v: const f64[:]) { r_vec(v); }
fn put(v: const i64[:]) {
    var f: f64[>..] = [];
    for x in v { f.push(x); }
    r_vec(f);
}
// 名前つきの引数
struct Opt<T> { name: const u8[:], value: T }
fn opt<T>(name: const u8[:], value: T) -> Opt<T> { return Opt<T> { name: name, value: value }; }
fn put<T>(o: Opt<T>) { r_name(o.name); put(o.value); }

fn start() { if r_open() < 0 { print("R を始められませんでした"); exit(1); } }
fn check(kind: i32) {
    if kind == 0 { print("R が終わっていました"); exit(1); }
    if kind == '!' { let why = take_text(); print("R: ", why); exit(1); }
}
fn take_text() -> u8[>..] {
    var s: u8[>..] = [];
    s.resize(r_len(), 0);
    if s.len > 0 { r_copy(s[..]); }
    return s;
}
fn take_nums() -> f64[>..] {
    var v: f64[>..] = [];
    v.resize(r_count(), 0.0);
    if v.len > 0 { r_nums(v[..]); }
    return v;
}
fn take_num() -> f64 { let v = take_nums(); return if v.len > 0 { v[0] } else { 0.0 }; }

// ----- R の関数を名前で呼ぶ (引数は 5 つまで) -----
fn ask(name: const u8[:]) { start(); r_begin(name); check(r_send()); }
fn ask<A>(name: const u8[:], a: A) { start(); r_begin(name); put(a); check(r_send()); }
fn ask<A, B>(name: const u8[:], a: A, b: B) { start(); r_begin(name); put(a); put(b); check(r_send()); }
fn ask<A, B, C>(name: const u8[:], a: A, b: B, c: C) { start(); r_begin(name); put(a); put(b); put(c); check(r_send()); }
fn ask<A, B, C, D>(name: const u8[:], a: A, b: B, c: C, d: D) { start(); r_begin(name); put(a); put(b); put(c); put(d); check(r_send()); }
fn ask<A, B, C, D, E>(name: const u8[:], a: A, b: B, c: C, d: D, e: E) { start(); r_begin(name); put(a); put(b); put(c); put(d); put(e); check(r_send()); }
fn num(name: const u8[:]) -> f64 { ask(name); return take_num(); }
fn num<A>(name: const u8[:], a: A) -> f64 { ask(name, a); return take_num(); }
fn num<A, B>(name: const u8[:], a: A, b: B) -> f64 { ask(name, a, b); return take_num(); }
fn num<A, B, C>(name: const u8[:], a: A, b: B, c: C) -> f64 { ask(name, a, b, c); return take_num(); }
fn num<A, B, C, D>(name: const u8[:], a: A, b: B, c: C, d: D) -> f64 { ask(name, a, b, c, d); return take_num(); }
fn num<A, B, C, D, E>(name: const u8[:], a: A, b: B, c: C, d: D, e: E) -> f64 { ask(name, a, b, c, d, e); return take_num(); }
fn nums(name: const u8[:]) -> f64[>..] { ask(name); return take_nums(); }
fn nums<A>(name: const u8[:], a: A) -> f64[>..] { ask(name, a); return take_nums(); }
fn nums<A, B>(name: const u8[:], a: A, b: B) -> f64[>..] { ask(name, a, b); return take_nums(); }
fn nums<A, B, C>(name: const u8[:], a: A, b: B, c: C) -> f64[>..] { ask(name, a, b, c); return take_nums(); }
fn nums<A, B, C, D>(name: const u8[:], a: A, b: B, c: C, d: D) -> f64[>..] { ask(name, a, b, c, d); return take_nums(); }
fn nums<A, B, C, D, E>(name: const u8[:], a: A, b: B, c: C, d: D, e: E) -> f64[>..] { ask(name, a, b, c, d, e); return take_nums(); }
fn text(name: const u8[:]) -> u8[>..] { ask(name); return take_text(); }
fn text<A>(name: const u8[:], a: A) -> u8[>..] { ask(name, a); return take_text(); }
fn text<A, B>(name: const u8[:], a: A, b: B) -> u8[>..] { ask(name, a, b); return take_text(); }
fn text<A, B, C>(name: const u8[:], a: A, b: B, c: C) -> u8[>..] { ask(name, a, b, c); return take_text(); }
fn text<A, B, C, D>(name: const u8[:], a: A, b: B, c: C, d: D) -> u8[>..] { ask(name, a, b, c, d); return take_text(); }
fn text<A, B, C, D, E>(name: const u8[:], a: A, b: B, c: C, d: D, e: E) -> u8[>..] { ask(name, a, b, c, d, e); return take_text(); }
fn run(name: const u8[:]) { ask(name); }
fn run<A>(name: const u8[:], a: A) { ask(name, a); }
fn run<A, B>(name: const u8[:], a: A, b: B) { ask(name, a, b); }
fn run<A, B, C>(name: const u8[:], a: A, b: B, c: C) { ask(name, a, b, c); }
fn run<A, B, C, D>(name: const u8[:], a: A, b: B, c: C, d: D) { ask(name, a, b, c, d); }
fn run<A, B, C, D, E>(name: const u8[:], a: A, b: B, c: C, d: D, e: E) { ask(name, a, b, c, d, e); }
fn eval(code: const u8[:]) -> u8[>..] { start(); check(r_eval(code)); return take_text(); }

// ----- よく使うもの -----
fn mean(x: const f64[:]) -> f64 { return num("mean", x); }
fn median(x: const f64[:]) -> f64 { return num("median", x); }
fn sd(x: const f64[:]) -> f64 { return num("sd", x); }
fn cor(x: const f64[:], y: const f64[:]) -> f64 { return num("cor", x, y); }

struct Line { intercept: f64, slope: f64, r2: f64 }
fn lm(x: const f64[:], y: const f64[:]) -> Line {
    let v = nums("(function(x,y){m<-lm(y~x);c(coef(m),summary(m)$r.squared)})", x, y);
    return Line { intercept: v[0], slope: v[1], r2: v[2] };
}
struct Test { t: f64, df: f64, p: f64 }
fn t_test(x: const f64[:], y: const f64[:]) -> Test {
    let v = nums("(function(x,y){r<-t.test(x,y);c(r$statistic,r$parameter,r$p.value)})", x, y);
    return Test { t: v[0], df: v[1], p: v[2] };
}

// ----- グラフ -----
struct Plot { main: const u8[:] = "", xlab: const u8[:] = "x", ylab: const u8[:] = "y", col: const u8[:] = "black", pch: i64 = 19, cex: f64 = 1.0 }
fn plot(x: const f64[:], y: const f64[:]) { plot(x, y, Plot { .. }); }
fn plot(x: const f64[:], y: const f64[:], look: Plot) {
    start();
    r_begin("plot");
    put(x);
    put(y);
    const for <N, A> in fields<Plot> { r_name(N); put(look.A); }
    check(r_send());
}
struct Hist { main: const u8[:] = "", xlab: const u8[:] = "", col: const u8[:] = "gray" }
fn hist(x: const f64[:]) { hist(x, Hist { .. }); }
fn hist(x: const f64[:], look: Hist) {
    start();
    r_begin("hist");
    put(x);
    const for <N, A> in fields<Hist> { r_name(N); put(look.A); }
    check(r_send());
}

// ----- 3 次元のグラフ。窓を引っぱると回る。点と面は重ねられる -----
//     r::begin3d("題");
//     r::points3d(x, y, z);
//     let good = r::fit3d("lm");                                  // 点に合う面。"loess" はなめらかな面
//     r::surface3d(-3.0, 3.0, -3.0, 3.0) { x, y => sin(x) * cos(y) };
//     r::matrix3d("volcano");                                     // R の行列
//     r::show3d();
fn begin3d(title: const u8[:]) { r3_begin(title); }
fn labels3d(x: const u8[:], y: const u8[:], z: const u8[:]) { r3_labels(x, y, z); }
fn bad3d(r: i32) { if r < 0 { print("3 次元のグラフ: 点は x y z の数を同じに、面は z の数を x の数 × y の数にしてください"); exit(1); } }
fn points3d(x: const f64[:], y: const f64[:], z: const f64[:]) { bad3d(r3_points(x, y, z, -1)); }
fn points3d(x: const f64[:], y: const f64[:], z: const f64[:], color: i32) { bad3d(r3_points(x, y, z, color)); }
fn surface3d(x: const f64[:], y: const f64[:], z: const f64[:]) { bad3d(r3_surface(x, y, z)); }
fn surface3d<F>(x1: f64, x2: f64, y1: f64, y2: f64) {
    var x: f64[>..] = [];
    var y: f64[>..] = [];
    var z: f64[>..] = [];
    for i in 49 { x.push(x1 + (x2 - x1) * i / 48.0); y.push(y1 + (y2 - y1) * i / 48.0); }
    for b in y { for a in x { z.push(F(a, b)); } }
    surface3d(x, y, z);
}
fn matrix3d(code: const u8[:]) { start(); check(r3_matrix(code)); }
fn fit3d(how: const u8[:]) -> f64 { start(); check(r3_fit(how)); return take_num(); }
fn show3d() { if r3_show() < 0 { print("3 次元のグラフの窓を開けませんでした"); exit(1); } }
