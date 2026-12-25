// 端末の上を、UFO の編隊が数秒だけ飛ぶ。窓は開かず、キーもマウスも端末に届く。  goose fly_ufo.goose
// 命令にして startup に書けば、起動のときに飛ぶ:  goose build fly_ufo.goose
import std;
import math;
import neo9;

const SECONDS = 7.0;

// (x, y) に 1 機。s は大きさ、t は時刻
fn ufo(x: f64, y: f64, s: f64, t: f64) {
    // 下へのびる光
    neo9::color(0x9dffcf);
    for i in 5 {
        neo9::alpha((22.0 + 10.0 * sin(t * 9.0)) as i32);
        let w = (16.0 + i * 5.0) * s;
        neo9::tri(x, y, x - w, y + 90.0 * s, x + w, y + 90.0 * s);
    }
    neo9::alpha(190);
    neo9::color(0x8fd8ff);
    neo9::ellipse(x, y - 9.0 * s, 17.0 * s, 17.0 * s);
    neo9::alpha(255);
    neo9::color(0x5ec26a);                              // 乗っている人
    neo9::disc(x, y - 11.0 * s, 8.0 * s);
    neo9::color(0x10202a);
    neo9::disc(x - 3.0 * s, y - 12.0 * s, 2.0 * s);
    neo9::disc(x + 3.0 * s, y - 12.0 * s, 2.0 * s);
    neo9::color(0xb9c3d2);
    neo9::ellipse(x, y, 40.0 * s, 11.0 * s);
    neo9::color(0x8794a8);
    neo9::ellipse(x, y + 4.0 * s, 26.0 * s, 7.0 * s);
    for i in 5 {                                        // 点めつする明かり
        neo9::color(neo9::hsv(i * 72.0 + t * 300.0, 0.7, 1.0));
        neo9::disc(x + (i - 2) * 14.0 * s, y, 3.0 * s);
    }
}

fn main() {
    // open の代わりに overlay。大きさは端末と同じになる
    if neo9::overlay() < 0 { print("端末の画面がないので、飛ばせません"); return; }
    let u = neo9::unit();                               // 細かい画面でも同じ大きさに見えるように掛ける
    let w = neo9::width() as f64;
    let h = neo9::height() as f64;
    let start = neo9::ms();
    loop {
        let t = (neo9::ms() - start) / 1000.0;
        if t > SECONDS { break; }
        neo9::clear(-1);                                // 透明に戻す
        for i in 3 {
            let go = t / SECONDS * (w + 420.0 * u) - 60.0 * u - i * 130.0 * u;
            let y = h * 0.34 + sin(t * 2.4 + i * 1.3) * 26.0 * u + i * 30.0 * u;
            ufo(go, y, u * (1.0 - i * 0.16), t + i);
        }
        neo9::show();
    }
    neo9::close();
}
