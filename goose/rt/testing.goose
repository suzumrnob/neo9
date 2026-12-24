// テストを書く部品。  import testing;
//
//   fn main() {
//       describe("add") {
//           test("two numbers") { expect(add(2, 3)).to_equal(5); };
//       };
//       done_testing();
//   }
//
// 書き方は Jest (describe / test / expect)、結果の形は TAP (Test Anything Protocol) にならう。
// ファイルは test/ に置き、1 つでは  goose test/add.goose 、まとめては  prove  で動かす。
import std;

struct testing_state { count: i64, failed: i64, bad: bool }
var testing_now = testing_state { count: 0, failed: 0, bad: false };
var testing_path: u8[>..] = [];      // 外側の describe の名前
var testing_notes: u8[>..] = [];     // 今のテストの、合わなかったところ

// expect が返すもの。got は調べる値
struct expectation<T> { got: T, file: const u8[:], line: i64 }

// 関係のあるテストをまとめる。名前は、中のテストの名前の前に付く。入れ子にできる
fn describe<F>(name: const u8[:]) {
    let n = testing_path.len;
    append(testing_path, name);
    append(testing_path, " ");
    F();
    testing_path.resize(n, 0);
}

// 1 つのテスト。中の expect が全部合えば ok
fn test<F>(name: const u8[:]) {
    testing_now.bad = false;
    testing_notes.resize(0, 0);
    F();
    testing_now.count++;
    if testing_now.bad { testing_now.failed++; }
    print(if testing_now.bad { "not ok " } else { "ok " }, testing_now.count, " - ", testing_path, name);
    if testing_now.bad { print(testing_notes[..^1]); }
}

fn expect<T>(got: T, file: const u8[:] = src_file(), line: i64 = src_line()) -> expectation<T> {
    return expectation<T> { got: got, file: file, line: line };
}

fn testing_miss(e, how: const u8[:], want) {
    testing_now.bad = true;
    format(testing_notes, "#   Failed at ", e.file, " line ", e.line, ".\n");
    format(testing_notes, "#          got: ", e.got, "\n");
    format(testing_notes, "#     expected: ", how, want, "\n");
}

fn to_equal(e, want) { if !(e.got == want) { testing_miss(e, "", want); } }
fn to_be_greater_than(e, want) { if !(e.got > want) { testing_miss(e, "> ", want); } }
fn to_be_less_than(e, want) { if !(e.got < want) { testing_miss(e, "< ", want); } }

// 小数: 小数点より下 digits けたまで合えばよい (Jest の toBeCloseTo と同じ決まり)
fn to_be_close_to(e, want: f64, digits: i64 = 2) {
    var near = 0.5;
    for _ in digits { near /= 10.0; }
    let d = e.got as f64 - want;
    if !(d < near && -d < near) { testing_miss(e, "close to ", want); }
}

// 文字列や配列の中にあるか
fn to_contain(e, want) { if !contains(e.got, want) { testing_miss(e, "containing ", want); } }
fn to_contain(e: expectation<const u8[:]>, want: const u8[:]) { if find(e.got, want) < 0 { testing_miss(e, "containing ", want); } }

// 最後に 1 回呼ぶ。いくつ試したかを書く。合わないテストがあれば、終了コードはその数
fn done_testing() {
    print("1..", testing_now.count);
    if testing_now.failed > 0 { exit(min(testing_now.failed, 254)); }
}