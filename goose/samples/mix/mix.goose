// 4 つの言語を 1 つのプログラムで使う。部品は別々のモジュールで、始まるときに F$Link でつながる
// run: shell </h0/PKG/goose/samples/mix/make ; goose mix.goose
// 部品のソースは、見本の mix/ にある
import std;

// C (stats.c)。スライスは、C では「場所と個数」の 2 つの引数になる
extern "stats" {
    fn mean(v: const f64[:]) -> f64;
    fn sort_down(v: f64[:]) = "sort";
    fn calls() -> i32;
}

// BASIC09 (grade.b09)。値は返せないので、答えは参照 (&) で受け取る
extern "basic09:grade" {
    fn grade(score: f64, rank: i32&, word: u8[:]);
}

// Modula-2 (Numbers.def、Numbers.mod)
extern "modula2:Numbers" {
    fn Gcd(a: i32, b: i32) -> i32;
    fn Largest(v: const f64[:]) -> f64;
}

// BASIC09 の STRING は、255 の文字か、入れ物の終わりまで
fn basic_text(s: const u8[:]) -> const u8[:] {
    for c, i in s { if c == 255 { return s[..i]; } }
    return s;
}

fn main() {
    var scores: f64[>..] = [72.0, 95.0, 58.0, 88.0, 67.0];
    print("C         平均 ", mean(scores));
    sort_down(scores);
    print("C         大きい順 ", scores);
    print("Modula-2  いちばん大きいのは ", Largest(scores), "、84 と 36 の最大公約数は ", Gcd(84, 36));
    for s in scores {
        var rank: i32 = 0;
        var word: u8[>..] = [];
        word.resize(16, 255);
        grade(s, rank, word);
        print("BASIC09   ", s, " 点は ", basic_text(word), " (", rank, ")");
    }
    print("C の関数は ", calls(), " 回呼ばれました");
}
