import std;
import r from "/h0/PKG/r";

fn main() {
    let x = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0];
    let y = [2.1, 3.9, 6.2, 7.8, 10.1, 12.2];
    print("mean ", r::mean(x), " sd ", r::sd(y), " cor ", r::cor(x, y));
    let line = r::lm(x, y);
    print("y = ", line.intercept, " + ", line.slope, " x   r2 ", line.r2);
    print("p ", r::t_test(x, y).p);
    print("90% ", r::quantile(x, 0.9));
    print("round ", r::round(3.14159, 2));
    print("ints ", r::sum([1, 2, 3]));
    print("upper ", r::toupper("neo9"));
    print("fivenum ", r::nums("fivenum", x));      // 表にない関数は、名前を文字で
    print(r::eval("summary(c(1,2,3))"));
    r::plot(x, y, r::Plot { main: "Goose", col: "red", .. });
    var grow: f64[>..] = [];
    for i in 1..101 { grow.push(i * 0.5); }
    print("grow ", r::median(grow), " ", r::quantile(grow, 0.5));
    let back = r::rev(grow);
    print("rev ", back.len, " ", back[0]);
    r::hist(back);
    print("plot ok");
}
