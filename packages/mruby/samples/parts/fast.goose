// run: mruby /h0/PKG/mruby/samples/parts/make.rb
// parts.rb の部品 (Goose)。export を付けた関数を、ほかの言語から呼べる
// 部品にする: goose build --shared fast.goose

export fn count_primes(n: i32) -> i32 {
    var count: i32 = 0;
    for i in 2..n {
        var d: i32 = 2;
        while d * d <= i && i % d != 0 { d += 1; }
        if d * d > i { count += 1; }
    }
    return count;
}

export fn mean(v: const f64[:]) -> f64 {
    var sum = 0.0;
    for x in v { sum += x; }
    return sum / v.len;
}

export fn sort_down(v: f64[:]) {
    for i in 1..v.len {
        let x = v[i];
        var j = i;
        while j > 0 && v[j - 1] < x { v[j] = v[j - 1]; j -= 1; }
        v[j] = x;
    }
}

// 答えを置いておく場所。次に呼ばれるまで残る
var loud: u8[>..] = [];

export fn shout(text: const u8[:]) -> const u8[:] {
    loud.clear();
    for c in text { loud.push(if c >= 'a' && c <= 'z' { c - 32 } else { c }); }
    loud.push('!');
    return loud[..];
}
