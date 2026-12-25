// 端末から: goose /h0/PKG/goose/samples/sdl_snake.goose
// SDL2: へびのゲーム。矢印キーで向きを変え、赤い実を食べると伸びる。スペースでやり直し、Esc で終わり
// Goose の公式の書き方 extern "SDL2" で、SDL の関数をそのまま呼ぶ。窓などの目印は u64 で受け取る
import std;

struct Rect { x: i32, y: i32, w: i32, h: i32 }
// SDL_Event は 56 バイト。使うところだけに名前を付ける
struct Event { kind: u32, time: u32, window: u32, state: u32, scan: i32, sym: i32, rest: i32[8] }

extern "SDL2" {
    fn SDL_Init(flags: u32) -> i32;
    fn SDL_Quit();
    fn SDL_CreateWindow(title: const u8&, x: i32, y: i32, w: i32, h: i32, flags: u32) -> u64;
    fn SDL_CreateRenderer(window: u64, index: i32, flags: u32) -> u64;
    fn SDL_SetRenderDrawColor(r: u64, red: u8, green: u8, blue: u8, alpha: u8) -> i32;
    fn SDL_RenderClear(r: u64) -> i32;
    fn SDL_RenderFillRect(r: u64, rect: const Rect&) -> i32;
    fn SDL_RenderPresent(r: u64);
    fn SDL_PollEvent(e: Event&) -> i32;
    fn SDL_GetTicks() -> u32;
    fn SDL_SetWindowTitle(window: u64, title: const u8&);
}
const QUIT: u32 = 0x100;
const KEYDOWN: u32 = 0x300;
const ARROW: i32 = 0x40000000;             // 右 +79 左 +80 下 +81 上 +82

const COLS = 24;
const ROWS = 18;
const DOT = 22;

struct Spot { x: i64, y: i64 }

fn fill(screen: u64, x: i64, y: i64, red: u8, green: u8, blue: u8) {
    let r = Rect { (x * DOT + 1) as i32, (y * DOT + 1) as i32, DOT - 2, DOT - 2 };
    SDL_SetRenderDrawColor(screen, red, green, blue, 255);
    SDL_RenderFillRect(screen, r);
}

fn main() {
    if SDL_Init(0x20) != 0 { print("SDL を始められません"); return; }
    let title = "Goose と SDL2\0";
    let window = SDL_CreateWindow(title[0], 100, 100, COLS * DOT, ROWS * DOT, 0);
    let screen = SDL_CreateRenderer(window, -1, 4);            // 4 は、画面のコマに合わせる
    var r = rng { SDL_GetTicks() + 1 };
    var body: Spot[>..] = [];
    var food = Spot { 17, 9 };
    var dx = 1;
    var dy = 0;
    var turned = false;
    var over = true;
    var last: u32 = 0;
    var e: Event = Event { 0, 0, 0, 0, 0, 0, [0, 0, 0, 0, 0, 0, 0, 0] };
    var running = true;
    var again = true;
    while running {
        while SDL_PollEvent(e) != 0 {
            if e.kind == QUIT { running = false; }
            if e.kind == KEYDOWN {
                let k = e.sym;
                if k == 27 { running = false; }
                if k == 32 && over { again = true; }
                if !turned {
                    if k == ARROW + 79 && dx == 0 { dx = 1; dy = 0; turned = true; }
                    else if k == ARROW + 80 && dx == 0 { dx = -1; dy = 0; turned = true; }
                    else if k == ARROW + 81 && dy == 0 { dx = 0; dy = 1; turned = true; }
                    else if k == ARROW + 82 && dy == 0 { dx = 0; dy = -1; turned = true; }
                }
            }
        }
        if again {
            again = false;
            over = false;
            body.clear();
            for i in 4 { body.push(Spot { 4 + i, 9 }); }       // 最後が頭
            dx = 1;
            dy = 0;
        }
        if !over && SDL_GetTicks() - last > 110 {
            last = SDL_GetTicks();
            turned = false;
            let head = body[body.len - 1];
            let to = Spot { (head.x + dx + COLS) % COLS, (head.y + dy + ROWS) % ROWS };
            for s in body { if s.x == to.x && s.y == to.y { over = true; } }
            if !over {
                body.push(to);
                if to.x == food.x && to.y == food.y {
                    food = Spot { r.rand_int(COLS), r.rand_int(ROWS) };
                    let text = str("Goose と SDL2   長さ ", body.len, "\0");
                    SDL_SetWindowTitle(window, text[0]);
                } else {
                    for i in 1..body.len { body[i - 1] = body[i]; }
                    body.pop();
                }
            }
        }
        SDL_SetRenderDrawColor(screen, 18, 24, 44, 255);
        SDL_RenderClear(screen);
        fill(screen, food.x, food.y, 255, 96, 80);
        for i in body.len {
            let s = body[i];
            if over { fill(screen, s.x, s.y, 120, 120, 130); }
            else if i == body.len - 1 { fill(screen, s.x, s.y, 190, 255, 170); }
            else { fill(screen, s.x, s.y, 80, 200, 120); }
        }
        SDL_RenderPresent(screen);
    }
    SDL_Quit();
}
