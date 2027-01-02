// R の関数を、R の名前で呼ぶ:  goose /h0/PKG/r/samples/namae.goose
import std;
import r from "/h0/PKG/r";

fn main() {
    // 50 人分のテストの点を、乱数で作る (平均 60、ばらつき 12)
    r::set_seed(9);
    let ten = r::rnorm(50, 60.0, 12.0);
    print("平均 ", r::round(r::mean(ten), 1), "   ばらつき ", r::round(r::sd(ten), 1));
    print("低い 5 人 ", r::sort(ten)[0..5]);
    print("上から 1 割の線 ", r::round(r::quantile(ten, 0.9), 1));

    // 80 点は、上から何 % か
    let ue = 1.0 - r::pnorm(80.0, r::mean(ten), r::sd(ten));
    print("80 点は、上から約 ", r::round(ue * 100.0, 1), " %");

    // 釣りがね形 (正規分布) と言ってよいか。p が 0.05 より大きければ、おかしくはない
    print("shapiro_test の p ", r::round(r::shapiro_test(ten).p, 3));

    // 表にない関数は、名前を文字で
    print("fivenum ", r::nums("fivenum", ten));
    r::hist(ten, r::Hist { main: "50 人の点", xlab: "点", col: "orange", .. });
}
