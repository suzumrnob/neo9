import std;
import r from "/h0/PKG/r";

fn main() {
    let x = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0];
    let y = [2.1, 3.9, 6.2, 7.8, 10.1, 12.2];
    print("mean ", r::mean(x), " sd ", r::sd(y), " cor ", r::cor(x, y));
    let line = r::lm(x, y);
    print("y = ", line.intercept, " + ", line.slope, " x   r2 ", line.r2);
    print("p ", r::t_test(x, y).p);
    print("90% ", r::num("quantile", x, 0.9));
    print("round ", r::num("round", 3.14159, r::opt("digits", 2)));
    print("ints ", r::num("sum", [1, 2, 3]));
    print("upper ", r::text("toupper", "neo9"));
    print(r::eval("summary(c(1,2,3))"));
    r::plot(x, y, r::Plot { main: "Goose", col: "red", .. });
    var grow: f64[>..] = [];
    for i in 1..101 { grow.push(i * 0.5); }
    print("grow ", r::num("median", grow), " ", r::num("quantile", grow, 0.5));
    let back = r::nums("rev", grow);
    print("rev ", back.len, " ", back[0]);
    r::hist(back);
    print("plot ok");
}
