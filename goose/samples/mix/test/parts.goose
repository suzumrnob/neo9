// 4 つの言語の部品を、Goose で書いたテストで確かめる
// run: shell </h0/PKG/goose/samples/mix/make ; prove -v parts.goose
// 値を 1 つ書きかえると、合わない行と、実際の値が出る
import testing;

extern "stats" {
    fn mean(v: const f64[:]) -> f64;
    fn sort_down(v: f64[:]) = "sort";
}
extern "basic09:grade" {
    fn grade(score: f64, rank: i32&, word: u8[:]);
}
extern "modula2:Numbers" {
    fn Gcd(a: i32, b: i32) -> i32;
    fn Largest(v: const f64[:]) -> f64;
}

fn rank_of(score: f64) -> i32 {
    var rank: i32 = 0;
    var word: u8[>..] = [];
    word.resize(16, 255);
    grade(score, rank, word);
    return rank;
}

fn main() {
    describe("C") {
        test("mean") { expect(mean([1.0, 2.0, 6.0])).to_be_close_to(3.0); };
        test("sort_down") {
            var v: f64[>..] = [2.0, 9.0, 5.0];
            sort_down(v);
            expect(v[..]).to_equal([9.0, 5.0, 2.0]);
        };
    };
    describe("BASIC09") {
        test("grade") {
            expect(rank_of(95.0)).to_equal(1);
            expect(rank_of(72.0)).to_equal(2);
            expect(rank_of(58.0)).to_equal(3);
        };
    };
    describe("Modula-2") {
        test("Gcd") { expect(Gcd(84, 36)).to_equal(12); };
        test("Largest") { expect(Largest([3.0, 8.0, 5.0])).to_equal(8.0); };
    };
    done_testing();
}