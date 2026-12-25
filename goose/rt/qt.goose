// Qt: ボタンや入力らんのある窓のアプリを Goose から。本物の Qt 6 を使う (先に pkg qt)
// 部品は番号で持つ。種類、属性、シグナルの名前は Qt の説明書と同じ
//     let button = qt::make("QPushButton", 0);
//     qt::set(button, "text", "押す");
//     qt::on(button, "clicked");
//     qt::call(button, "show");
//     while qt::next() { if qt::from() == button { ... } }
namespace qt;
import std;

extern "qtlib" {
    fn qt_open() -> i32;
    fn qt_begin(op: const u8[:]);
    fn qt_arg(s: const u8[:]);
    fn qt_send() -> i32;
    fn qt_next() -> i32;
    fn qt_len() -> i32;
    fn qt_copy(out: u8[:]);
    fn qt_int() -> i32;
    fn qt_num() -> f64;
}

// 答えを文字で取り出す
fn take() -> u8[>..] {
    var s: u8[>..] = [];
    s.resize(qt_len(), 0);
    if s.len > 0 { qt_copy(s[..]); }
    return s;
}

// 頼んで待つ。まちがいがあれば、説明を出して止まる
fn send() {
    let kind = qt_send();
    if kind == '!' { let why = take(); print("Qt: ", why); exit(1); }
    if kind == 0 { exit(0); }
}

// 部品を作る。parent は、中に入れる窓や並び (なければ 0)
fn make(kind: const u8[:], parent: i32) -> i32 {
    if qt_open() < 0 { print("Qt が入っていません。先に  pkg qt  で入れてください (約 22 MB)"); exit(1); }
    qt_begin("new");
    qt_arg(kind);
    let p = str(parent);
    qt_arg(p);
    send();
    return qt_int();
}

// 文字の付いた部品を作る
fn make(kind: const u8[:], parent: i32, text: const u8[:]) -> i32 {
    let id = make(kind, parent);
    set(id, if kind == "QWidget" || kind == "QMainWindow" { "windowTitle" } else if kind == "QGroupBox" { "title" } else { "text" }, text);
    return id;
}

// 属性に入れる
fn set(id: i32, name: const u8[:], value: const u8[:]) {
    qt_begin("set");
    let i = str(id);
    qt_arg(i);
    qt_arg(name);
    qt_arg(value);
    send();
}
fn set(id: i32, name: const u8[:], value: i64) { let v = str(value); set(id, name, v); }

fn begin(id: i32, name: const u8[:]) {
    qt_begin("call");
    let i = str(id);
    qt_arg(i);
    qt_arg(name);
}
fn arg(value: i64) { let v = str(value); qt_arg(v); }

// 関数を呼ぶ。属性の名前なら、その値を読む。答えは text int num で取り出す
fn call(id: i32, name: const u8[:]) { begin(id, name); send(); }
fn call(id: i32, name: const u8[:], a: const u8[:]) { begin(id, name); qt_arg(a); send(); }
fn call(id: i32, name: const u8[:], a: i64) { begin(id, name); arg(a); send(); }
fn call(id: i32, name: const u8[:], a: i64, b: i64) { begin(id, name); arg(a); arg(b); send(); }
fn call(id: i32, name: const u8[:], a: i64, b: i64, c: const u8[:]) { begin(id, name); arg(a); arg(b); qt_arg(c); send(); }

fn text(id: i32, name: const u8[:]) -> u8[>..] { call(id, name); return take(); }
fn int(id: i32, name: const u8[:]) -> i32 { call(id, name); return qt_int(); }
fn num(id: i32, name: const u8[:]) -> f64 { call(id, name); return qt_num(); }

// 並びのます目 (QGridLayout) に置く
fn place(grid: i32, id: i32, row: i64, col: i64, rows: i64, cols: i64) {
    begin(grid, "add");
    arg(id);
    arg(row);
    arg(col);
    arg(rows);
    arg(cols);
    send();
}

// シグナルを受け取ると決める
fn on(id: i32, signal: const u8[:]) {
    qt_begin("on");
    let i = str(id);
    qt_arg(i);
    qt_arg(signal);
    send();
}

// 次のシグナルを待つ。窓が全部閉じたら false。だれから来たかは from
var sender: i32 = 0;
fn next() -> bool {
    let more = qt_next() != 0;
    sender = qt_int();
    return more;
}
fn from() -> i32 { return sender; }
