// 端末から: goose /h0/PKG/goose/samples/gfx_life.goose
// GFX (窓と 2D の絵): ライフゲーム。マウスで描き足せる。スペースで種をまき直し、Esc で終わり
import std;
import neo9;

const COLS = 160;
const ROWS = 100;
const DOT = 5;

fn main() {
    guard neo9::open("Goose のライフゲーム", COLS * DOT, ROWS * DOT) else { print("窓を開けません"); return; }
    var r = rng { 9 };
    var now: u8[>..] = [];
    var next: u8[>..] = [];
    var ages: i32[>..] = [];               // 生まれてから何コマたったか。色に使う
    now.resize(COLS * ROWS, 0);
    next.resize(COLS * ROWS, 0);
    ages.resize(COLS * ROWS, 0);
    for i in now.len { now[i] = if r.rand_int(4) == 0 { 1 } else { 0 }; }
    var frame = 0;
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        if k == 32 { for i in now.len { now[i] = if r.rand_int(4) == 0 { 1 } else { 0 }; } }
        if neo9::mouseb() != 0 {
            let x = neo9::mousex() / DOT;
            let y = neo9::mousey() / DOT;
            if x > 1 && y > 1 && x < COLS - 2 && y < ROWS - 2 {
                for dy in 3 { for dx in 3 { if r.rand_int(2) == 0 { now[(y + dy - 1) * COLS + x + dx - 1] = 1; } } }
            }
        }
        if frame % 4 == 0 {
            for y in ROWS {
                for x in COLS {
                    var around = 0;
                    for dy in 3 {
                        for dx in 3 {
                            if dx != 1 || dy != 1 {
                                around += now[(y + dy + ROWS - 1) % ROWS * COLS + (x + dx + COLS - 1) % COLS];
                            }
                        }
                    }
                    let at = y * COLS + x;
                    let alive = around == 3 || (around == 2 && now[at] == 1);
                    next[at] = if alive { 1 } else { 0 };
                    ages[at] = if alive { min(ages[at] + 1, 60) } else { 0 };
                }
            }
            for i in now.len { now[i] = next[i]; }
        }
        neo9::clear(0x10142a);
        for y in ROWS {
            for x in COLS {
                let at = y * COLS + x;
                if now[at] == 1 {
                    neo9::color(neo9::hsv(170.0 + ages[at] * 2.5, 0.65, 1.0));
                    neo9::bar(x * DOT, y * DOT, DOT - 1, DOT - 1);
                }
            }
        }
        frame += 1;
        neo9::show();
    }
    neo9::close();
}
