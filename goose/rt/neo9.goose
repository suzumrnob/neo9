// neo9 の窓、2D の絵、キー、マウス、音を Goose から使う。中身は neo9 の gfx と snd のモジュール。
// 座標は左上が 0,0。色は 0xRRGGBB。くわしい説明は  help gfx  help snd
namespace neo9;
import std;

// ----- 窓 -----
extern fn open(title: const u8[:], w: i32, h: i32) -> bool = "n9g_open";
// open の代わり: 端末の上に、透けた絵を重ねる。clear(-1) で透明、show で出す。キーとマウスは端末へ届く。端末がなければ負の数
extern fn overlay() -> i32 = "n9g_overlay";
extern fn unit() -> f64 = "n9g_unit";               // 重ねた絵で、画面の 1 点が絵の何点か
extern fn close() = "n9g_close";
extern fn show() = "n9g_show";                      // 描いた絵を出し、次のコマまで待つ (1 秒に 60 回)
extern fn fps(n: f64) = "n9g_fps";
extern fn width() -> i32 = "n9g_width";
extern fn height() -> i32 = "n9g_height";

// ----- 絵 -----
extern fn clear(c: i32) = "n9g_clear";
extern fn color(c: i32) = "n9g_color";
extern fn alpha(a: i32) = "n9g_alpha";              // 0 透明 ... 255
extern fn pen(w: f64) = "n9g_pen";                  // 線の太さ
extern fn smooth(on: bool) = "n9g_smooth";
extern fn clip(x: i32, y: i32, w: i32, h: i32) = "n9g_clip";
extern fn pset(x: f64, y: f64) = "n9g_pset";
extern fn pget(x: i32, y: i32) -> i32 = "n9g_pget";
extern fn line(x1: f64, y1: f64, x2: f64, y2: f64) = "n9g_line";
extern fn box(x: f64, y: f64, w: f64, h: f64) = "n9g_box";
extern fn bar(x: f64, y: f64, w: f64, h: f64) = "n9g_bar";
extern fn round(x: f64, y: f64, w: f64, h: f64, r: f64) = "n9g_round";
extern fn grad(x: f64, y: f64, w: f64, h: f64, c1: i32, c2: i32) = "n9g_grad";
extern fn circle(x: f64, y: f64, r: f64) = "n9g_circle";
extern fn disc(x: f64, y: f64, r: f64) = "n9g_disc";
extern fn ellipse(x: f64, y: f64, rx: f64, ry: f64) = "n9g_ellipse";
extern fn arc(x: f64, y: f64, r: f64, a: f64, b: f64) = "n9g_arc";
extern fn pie(x: f64, y: f64, r: f64, a: f64, b: f64) = "n9g_pie";
extern fn tri(x1: f64, y1: f64, x2: f64, y2: f64, x3: f64, y3: f64) = "n9g_tri";
extern fn poly(xy: const f64[:]) = "n9g_poly";      // x, y, x, y ...
extern fn polyline(xy: const f64[:]) = "n9g_polyline";
extern fn fill(x: i32, y: i32) = "n9g_fill";
extern fn font(size: f64, style: i32) = "n9g_font"; // style: 1 太字 2 斜体 4 等幅
extern fn text(x: f64, y: f64, s: const u8[:]) = "n9g_text";
extern fn textw(s: const u8[:]) -> f64 = "n9g_textw";
extern fn rgb(r: i32, g: i32, b: i32) -> i32 = "n9g_rgb";
extern fn hsv(h: f64, s: f64, v: f64) -> i32 = "n9g_hsv";
// width() * height() 個の点を一度に置く。1 点は 0xRRGGBB
extern fn blit(pixels: const u32[:]) = "n9g_blit";
extern fn load(path: const u8[:]) -> i32 = "n9g_load";      // PNG や JPEG。番号が返る (0 なら失敗)
extern fn image(w: i32, h: i32) -> i32 = "n9g_image";
extern fn target(img: i32) = "n9g_target";                  // 描く先を絵にする。0 で窓に戻す
extern fn draw(img: i32, x: f64, y: f64) = "n9g_draw";
extern fn sprite(img: i32, x: f64, y: f64, scale: f64, angle: f64) = "n9g_sprite";

// ----- キーとマウス -----
extern fn key() -> i32 = "n9g_key";                 // 打たれたキー。文字の番号、文字でないキーは 256 + 番号、なければ 0
extern fn down(k: i32) -> bool = "n9g_down";        // 今押されているか。英字は 'A' など
extern fn mousex() -> i32 = "n9g_mousex";
extern fn mousey() -> i32 = "n9g_mousey";
extern fn mouseb() -> i32 = "n9g_mouseb";           // 1 左 2 右 4 中
const LEFT: i32 = 37;
const UP: i32 = 38;
const RIGHT: i32 = 39;
const DOWN: i32 = 40;
const SPACE: i32 = 32;
const ENTER: i32 = 13;
const ESC: i32 = 27;

// ----- 音 -----
extern fn play(mml: const u8[:]) = "n9g_play";      // 楽譜: "T120 L8 CDEFG"
extern fn tone(ch: i32, hz: f64, ms: f64) = "n9g_tone";
extern fn wave(ch: i32, w: i32) = "n9g_wave";
extern fn vol(ch: i32, v: f64) = "n9g_vol";
extern fn pcm(samples: const f32[:], rate: f64) = "n9g_pcm";
extern fn ms() -> f64 = "n9g_ms";                   // ミリ秒の時計
