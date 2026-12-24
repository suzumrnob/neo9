// @name@: 窓のプログラムのひな型。  goose @name@.goose
// 矢印キーでガチョウを動かして、パンくずを食べる。ESC で終わる
import std;
import neo9;

// ----- 数字を変えて、動かし直してみましょう -----
const W = 640;              // 窓の幅
const H = 400;              // 窓の高さ
const SPEED = 4.0;          // ガチョウの速さ
const SIZE = 22.0;          // ガチョウの大きさ
const GRASS = 0x2f7d4a;     // 地面の色 (赤 緑 青 を 2 けたずつ)

// ガチョウをかく。dir は向き (1.0 で右、-1.0 で左)
fn goose(x: f64, y: f64, dir: f64) {
    neo9::color(0xffffff);
    neo9::ellipse(x, y, SIZE, SIZE * 0.7);                              // 体
    neo9::pen(SIZE * 0.4);
    neo9::line(x + dir * SIZE * 0.7, y, x + dir * SIZE, y - SIZE);      // 首
    neo9::disc(x + dir * SIZE, y - SIZE * 1.1, SIZE * 0.35);            // 頭
    neo9::color(0xff9a2e);
    neo9::disc(x + dir * SIZE * 1.4, y - SIZE * 1.05, SIZE * 0.17);     // くちばし
    neo9::color(0x202020);
    neo9::disc(x + dir * SIZE * 1.1, y - SIZE * 1.2, SIZE * 0.08);      // 目
}

fn main() {
    guard neo9::open("@name@", W, H) else { print("窓を開けません"); return; }
    var r = rng { neo9::ms() as u64 };
    var x = W * 0.5;
    var y = H * 0.5;
    var dir = 1.0;
    var foodx = 120.0;
    var foody = 120.0;
    var score = 0;
    loop {
        // 1. キーを見る
        let k = neo9::key();
        if k == neo9::ESC || k == 256 + neo9::ESC { break; }
        if neo9::down(neo9::LEFT) { x -= SPEED; dir = -1.0; }
        if neo9::down(neo9::RIGHT) { x += SPEED; dir = 1.0; }
        if neo9::down(neo9::UP) { y -= SPEED; }
        if neo9::down(neo9::DOWN) { y += SPEED; }
        x = clamp(x, SIZE, W - SIZE);
        y = clamp(y, SIZE * 1.5, H - SIZE);

        // 2. 食べたかを調べる
        let dx = x - foodx;
        let dy = y - foody;
        if dx * dx + dy * dy < SIZE * SIZE * 2.0 {
            score += 1;
            foodx = 30 + r.rand_int(W - 60);
            foody = 50 + r.rand_int(H - 80);
            neo9::tone(0, 660.0 + score % 8 * 60, 80.0);
        }

        // 3. 絵をかく
        neo9::clear(GRASS);
        neo9::color(0xe8c070);
        neo9::disc(foodx, foody, 7.0);
        goose(x, y, dir);
        neo9::color(0xffffff);
        neo9::font(18.0, 1);
        neo9::text(12.0, 10.0, str("食べた数 ", score));
        neo9::show();
    }
}
