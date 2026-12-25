// 端末から: goose /h0/PKG/goose/samples/qt_calc.goose
// Qt: 電卓。先に  pkg qt  で Qt を入れておく
// 部品は qt::make で作り、番号で持つ。種類や属性の名前は Qt の説明書と同じ
import std;
import qt;

const KEYS = "789/456*123-0.=+";

fn main() {
    let window = qt::make("QWidget", 0, "Goose と Qt の電卓");
    let grid = qt::make("QGridLayout", window);
    let screen = qt::make("QLineEdit", 0);
    qt::set(screen, "readOnly", 1);
    qt::set(screen, "alignment", "AlignRight");
    qt::set(screen, "font", "22");
    qt::set(screen, "text", "0");
    qt::place(grid, screen, 0, 0, 1, 4);
    var buttons: i32[>..] = [];
    for i in KEYS.len {
        let b = qt::make("QPushButton", 0, KEYS[i..i + 1]);
        qt::set(b, "font", "16");
        qt::set(b, "minimumSize", "64,46");
        qt::place(grid, b, i / 4 + 1, i % 4, 1, 1);
        qt::on(b, "clicked");
        buttons.push(b);
    }
    let clear = qt::make("QPushButton", 0, "C");
    qt::place(grid, clear, 5, 0, 1, 4);
    qt::on(clear, "clicked");
    qt::call(window, "show");

    var total = 0.0;                // ここまでの答え
    var entry: u8[>..] = [];        // 打っている数
    var todo: u8 = '+';             // 次にする計算
    while qt::next() {
        if qt::from() == clear {
            total = 0.0;
            entry.clear();
            todo = '+';
            qt::set(screen, "text", "0");
            continue;
        }
        for i in buttons.len {
            if buttons[i] != qt::from() { continue; }
            let k = KEYS[i];
            if (k >= '0' && k <= '9') || k == '.' {
                if entry.len < 15 { entry.push(k); }
                qt::set(screen, "text", entry);
            } else {
                if entry.len > 0 {
                    let n = number(entry);
                    if todo == '+' { total += n; }
                    if todo == '-' { total -= n; }
                    if todo == '*' { total *= n; }
                    if todo == '/' { total = if n == 0.0 { 0.0 } else { total / n }; }
                    if todo == '=' { total = n; }
                    entry.clear();
                }
                todo = k;
                let shown = str(total);
                // 42.0 は 42 と見せる
                let whole = shown.len > 2 && shown[shown.len - 2] == '.' && shown[shown.len - 1] == '0';
                qt::set(screen, "text", if whole { shown[..shown.len - 2] } else { shown[..] });
            }
        }
    }
}

// "12.5" を数にする
fn number(s: const u8[:]) -> f64 {
    var n = 0.0;
    var scale = 0.0;
    for c in s {
        if c == '.' { scale = 1.0; }
        else if scale == 0.0 { n = n * 10.0 + (c - '0'); }
        else { scale /= 10.0; n += (c - '0') * scale; }
    }
    return n;
}
