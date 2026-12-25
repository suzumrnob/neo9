// 端末から: goose /h0/PKG/goose/samples/snd_box.goose
// SND (音): 音のます目。押したますが、右へ進む線に合わせて鳴る。上ほど高い音。C で消し、Esc で終わり
import std;
import neo9;

const STEPS = 16;
const TONES = 8;
const SIZE = 36;
const TOP = 40;

fn main() {
    // ペンタトニック (どう重ねても濁りにくい 5 つの音)
    let hertz: f64[TONES] = [880.0, 783.99, 659.26, 587.33, 523.25, 440.0, 392.0, 329.63];
    guard neo9::open("Goose の音のます目", STEPS * SIZE + 8, TONES * SIZE + TOP + 8) else { print("窓を開けません"); return; }
    for c in TONES { neo9::wave(c as i32, 3); neo9::vol(c as i32, 0.35); }
    var on: bool[>..] = [];
    on.resize(STEPS * TONES, false);
    // はじめの曲
    let first: i32[8] = [5, 3, 2, 3, 4, 2, 1, 0];
    for i in first.len { on[first[i] * STEPS + i * 2] = true; }
    for i in 4 { on[7 * STEPS + i * 4] = true; }

    var last = -1;
    var pressed = false;
    let start = neo9::ms();
    loop {
        let k = neo9::key();
        if k == 27 || k == 256 + 27 { break; }
        if k == 'c' { for i in on.len { on[i] = false; } }
        let b = neo9::mouseb() != 0;
        let mx = (neo9::mousex() - 4) / SIZE;
        let my = (neo9::mousey() - TOP - 4) / SIZE;
        if b && !pressed && mx >= 0 && my >= 0 && mx < STEPS && my < TONES && neo9::mousey() > TOP + 4 {
            on[my * STEPS + mx] = !on[my * STEPS + mx];
        }
        pressed = b;

        let step = ((neo9::ms() - start) / 170.0) as i64 % STEPS;
        if step != last {
            last = step;
            for t in TONES { if on[t * STEPS + step] { neo9::tone(t as i32, hertz[t], 220.0); } }
        }

        neo9::clear(0x141a30);
        neo9::color(0xc8d4f4);
        neo9::font(16.0, 0);
        neo9::text(10.0, 10.0, "ますを押すと音が入ります   C: 全部消す   Esc: 終わり");
        for t in TONES {
            for s in STEPS {
                let lit = on[t * STEPS + s];
                let c = if lit { neo9::hsv(t * 40.0, 0.6, if s == step { 1.0 } else { 0.8 }) } else if s == step { 0x3a4670 } else { 0x222b4c };
                neo9::color(c);
                neo9::round(s * SIZE + 6, t * SIZE + TOP + 6, SIZE - 4, SIZE - 4, 6.0);
            }
        }
        neo9::show();
    }
    neo9::close();
}
