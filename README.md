# neo9

![アクセス数 (今日 / 累計)](https://hits.sh/github.com/suzumrnob/neo9.svg?view=today-total&label=%E3%82%A2%E3%82%AF%E3%82%BB%E3%82%B9&color=0067c0)

ブラウザーで動く、現代の OS-9 です。

**すぐ使う → https://suzumrnob.github.io/neo9/**

1980 年ごろの OS-9 は、6809 の小さなメモリーの上に、モジュール、プロセス、パイプ、統一された入出力をそろえた OS でした。neo9 はその考え方を、WebAssembly の上に一から作り直したものです。6809 のエミュレーターではありません。Microware のコードも使っていません (OS-9 は製品名なので、この作品の名前は neo9 です)。

昔の 6809 の上で動く OS-9 は、姉妹作の [retro-6809](https://github.com/suzumrnob/retro-6809) にあります。

ほかの姉妹作: [retro-z80](https://github.com/suzumrnob/retro-z80)、[retro-6502](https://github.com/suzumrnob/retro-6502)、[intellec-8080](https://github.com/suzumrnob/intellec-8080)

## 使い方

ページを開くとシェルが始まります。書き方は OS-9 のものです。

| 書き方 | 意味 |
|---|---|
| `list < file` | 標準入力 |
| `dir > file` | 標準出力 (あれば上書き)。`>+` は追加 |
| `list x >> err` | 標準**エラー** (OS-9 と同じ。UNIX の追加ではありません) |
| `dir ! sort ! count` | パイプ (`\|` でも可) |
| `spin 5 &` | 裏で動かす |
| `echo 1 ; echo 2`、`(echo 1; echo 2) ! count` | 続けて、まとめて |
| `prove test && fly hanabi` | 成功したら次へ。`\|\|` は失敗したら次へ |
| `9ver`、`9ver -a` | 動いている neo9 の版。`-a` で、ブラウザーと、入れてあるパッケージの版も。新しい版があれば、まとめて新しくするかを尋ねます。新しく始めた neo9 では `ver` でも動きます (`/h0/startup` の `alias`) |
| `alias ll='dir -e'` | 短い名前を付ける (`unalias ll` で消す) |
| `prog #64k` | メモリーを足して始める |
| `chd` `chx` | 作業ディレクトリ、実行ディレクトリを移る。`...` は 2 つ上 |
| `load` `unlink` `mdir -e` `ident` | モジュールの操作 |
| `procs` `kill` `w` | プロセスの操作 |
| `shell i=/w1 &` | もう 1 つの端末でシェルを始める |

- `help` で命令の一覧、`help dir` で説明が出ます。
- Tab で名前の補完、↑↓ で前の行、Ctrl+C で中断、Ctrl+X で行を消します。日本語も入力できます。
- 打ち始めると、前に打った行の続きが薄い字で出ます。→ か End で決まります。Ctrl+R で、前の行を探せます。前の行は `/h0/SYS/history` に残るので、ページを閉じても使えます (`history` で一覧、`history -c` で全部消す)。
- `/h0/startup` に書いた `alias` の行は、どの端末でも使えます。
- `watch prove test` で、ソースを保存するたびに試験を動かし直します。`watch -w game.goose goose game.goose` なら、保存するたびにプログラムを入れ替えます (`help watch`)。
- 文字の選択はマウスでなぞって Ctrl+C、貼り付けは Ctrl+V。右クリックのメニューからも、コピーと貼り付けができます。ホイールでさかのぼれます。
- 起動のときに `/h0/startup` (手続きファイル) が 1 回実行されます。初めは、12 月 25 日ならサンタとトナカイ、ほかの日は毎回ちがう絵が、端末の上を数秒流れます (`help startup`)。
- 右の「流れ」はプロセスの始まりと終わり、「メモリーダンプ」は動いている中身、「ファイル」はディスクの閲覧と編集です。

ディスク `/h0` はブラウザーの中 (OPFS) に自動で保存されます。同じページを 2 つ開くと、2 つ目は保存なしで動きます。

### 日付で動く命令と、端末の上を流れる絵

```
atdate 12/25 fly santa -m "Merry Christmas!" &    その日だけ
atdate sat,sun fly geese &                        土曜と日曜
every fly -next &                                 呼ばれるたびに次の絵
every day date                                    1 日に 1 回
fly neko.png                                      自分の絵 (背景の透けた PNG など)
```

- `fly` の絵は `santa` `geese` `sakura` `hanabi` `balloon` `snow` `kyu`。流れている間も、キーとマウスはいつもどおり使えます。
- 自分で作るなら、`gfx_open` の代わりに `gfx_overlay` を使います。C、Goose、Ruby、Pascal、Modula-2、BASIC09 のどれからでも呼べます。見本は `fly_ufo.goose` と `fly_fish.rb`、命令のソースは `/h0/SOURCE/fly.c` です。

## C と C++

neo9 の中で、本物の LLVM (clang と wasm-ld、版 22) が動きます。画面の「プログラム」の板で見本を選んで「コンパイルして実行」を押すか、端末で次のように打ちます。

```
cc hello.c ; hello
cc -v main.cc sub.c -o prog
cc -sub curve.c ; plot curve
```

- 何も付けなければ `-O3` で、SIMD も使います。ファイルが複数なら、プロセスを分けて同時にコンパイルします。
- 初めて使うときだけ、コンパイラー (約 25 MB) を取り寄せます。
- C の標準ライブラリー (wasi-libc) と C++ の標準ライブラリー (libc++) が使えます。`#include <os9.h>` で neo9 のシステムコールも呼べます。
- `-sub` で、`F$Link` でつなぐ副プログラムのモジュールになります。
- `/h0/SOURCE` には neo9 の命令のソース (シェルも cc も) があり、neo9 の中で作り直せます。
- Windows のファイルとフォルダーは、neo9 の画面へ落とすと `/h0/USER` に入ります。「ファイル」の板へ落とすと、見ているディレクトリに入ります。空白や記号は `_` になり、長い名前は縮みます。
- WASI のプログラムも動きます。ほかで作った `.wasm` を「ファイル」の板で取り込み、`fixmod prog.wasm` でモジュールにしてください。

まだできないこと: C++ の例外 (`throw`)。

### スレッド

```
cc /h0/SAMPLES/particles_mt.c -pthread -o particles_mt
particles_mt                   粒の計算を、コアの数だけのスレッドで手分け。←→ で本数を変えて比べられる
```

- `-pthread` を付けると、`<pthread.h>`、`<semaphore.h>`、C11 の `<threads.h>`、C++ の `<thread>` や `<mutex>` が使えます。初めて使うときだけ、部品 (約 0.9 MB) を取り寄せます。
- neo9 のスレッドは、**親とメモリーを分け合う軽いプロセス**です。自分の番号を持ち、`procs` に「(スレッド)」と付いて並びます。開いたファイルと作業ディレクトリは親と同じものです。
- `main` が戻るか、どれかのスレッドが `exit` するか、誤りで止まるか、`kill` されると、プログラム全体が終わります。
- 窓、3D、音など、モジュールをつなぐもの (`gfx` など) は、`main` からだけ使えます。計算を手分けして、描くのは `main` がします。
- 使えないもの: `pthread_exit` (関数から `return` してください)、`pthread_kill`、`-sub` との組み合わせ。
- メモリーを分けずに並列に動かすなら、これまでどおり `F$Fork` も使えます (`/h0/SAMPLES/parallel.c`)。

## BASIC09、Pascal、Modula-2

どれも、いったん C に直してから同じ LLVM で `-O3` のモジュールにします。解釈しながら動かすのではないので、C とほぼ同じ速さです。

```
basic09 hanoi.b09 ; hanoi        引数なしの basic09 で対話 (E 名前、RUN、LIST、SAVE、PACK、BYE)
pascal primes.pas ; primes       Turbo Pascal 3 の書き方
m2 Queens.mod ; Queens           標準の MODULE の定義は /h0/LIB/m2
time hanoi                       かかった時間
```

見本は `/h0/SAMPLES/BASIC09` `PASCAL` `MODULA2` にあります。`-c` を付けると、途中の C が見られます。

動いているあいだに別のモジュールをつなぐこともできます。

- **BASIC09**: 自分のファイルにない手続きを `RUN` すると、同じ名前のモジュールを探してつなぎます。副プログラムは `basic09 -sub` で作ります。
- **Modula-2**: `Loader` で `IMPLEMENTATION MODULE` をあとからつなぎます (見本の `Talk.mod`)。

昔のものとの違い:

- 整数は 32 ビット、実数は 64 ビットです (BASIC09 の `INTEGER`、Pascal の `integer`、Modula-2 の `INTEGER` と `CARDINAL`)。Modula-2 の `LONGINT` は 64 ビットです。
- Pascal の `INLINE`、`BDOS`、`PORT`、`EXTERNAL` と、Modula-2 のコルーチン (`NEWPROCESS`、`TRANSFER`) は使えません。使うとエラーで知らせます。
- 機械語を呼ぶ BASIC09 のプログラム (`syscall`、`inkey`) は動きません。

## 窓、2D の絵、音、マウス

絵は `gfx`、音は `snd` という 2 つのモジュールです。プログラムには入っておらず、初めて使ったときに `F$Link` でつながります。どの言語からも同じモジュールを使うので、速さも結果も同じです。

| 言語 | 用意 | 使い方 |
|---|---|---|
| C、C++ | `#include <gfx.h>` | `gfx_line(0, 0, 100, 50);` |
| Pascal | `{$I gfx.inc}` | `gfx_line(0, 0, 100, 50);` |
| Modula-2 | `IMPORT Gfx;` | `Gfx.Line(0, 0, 100, 50);` |
| BASIC09 | なし | `RUN gfx("line",0,0,100,50)` |
| Goose | `import neo9;` | `neo9::line(0, 0, 100, 50);` (`extern "gfx"` で直接も呼べる) |
| Ruby (mruby) | `require "gfx"` | `Gfx.line(0, 0, 100, 50)`、音は `require "snd"` と `Snd.tone(0, 440, 200)` |

```c
#include <gfx.h>
int main(void)
{
    gfx_open("はじめての窓", 400, 300);
    while (!gfx_down(K_ESC)) {
        gfx_clear(0x12172a);
        gfx_color(0xff7a45);
        gfx_disc(gfx_mousex(), gfx_mousey(), 20);
        gfx_show();                 // 出して、次のコマまで待つ (1 秒に 60 回)
    }
    gfx_close();
}
```

- **絵**: 点、線、四角、円、弧、多角形、塗りつぶし、文字 (日本語も)、絵の合成・拡大・回転、PNG と JPEG の読み込み。線と円はなめらかです。
- **音**: 8 チャンネル、6 種類の音色。昔の PLAY 文と同じ書き方の楽譜 (`snd_play("T120 L8 CDEFG")`) と、波形そのものも鳴らせます。
- **入力**: マウス、キー、ホイール。押されている間を見る形と、できごとを順に取り出す形があります。
- 手続きの一覧は `help gfx`、`list /h0/DEFS/gfx.h`、`list /h0/DEFS/snd.h` で見られます。
- `gfx_show` を使わなければ、描いたそばから画面に出ます。`gfx_close` をしないで終わると、絵が残ります。
- 窓は 1 つのプロセスに 1 つです。プロセスを分ければ、いくつでも開けます。

## SDL2

SDL2 は、世の中のゲームやツールで広く使われている、窓・絵・音・入力のライブラリーです。本物の SDL 2.32.10 を neo9 のモジュールにしてあるので、SDL 用に書かれた C と C++ のソースを、そのままコンパイルして動かせます。

```
cc game.c -lSDL2
cc game.c -lSDL2_image -lSDL2_ttf -lSDL2_mixer
```

- 見本は `blocks.c` (ブロックくずし) と `sdltext.c` (文字、画像の保存、大きさの変わる窓) です。
- SDL 本体は 1 つのモジュール `SDL2` で、初めて呼んだときに `F$Link` でつながります。いくつのプログラムが使っても、メモリーの中のコードは 1 つです。
- 窓 (いくつでも)、全画面、マウスの固定、日本語配列のキーボード、ゲームパッド、タイマー、音のコールバックと `SDL_QueueAudio` が使えます。
- 画像は PNG、JPEG、GIF、BMP、SVG など、音楽は WAV、OGG、MP3、FLAC です。文字は TrueType と OpenType の書体を使います (`/h0/SYS/DejaVuSans.ttf` が入ります)。
- `SDL_Renderer` の絵は GPU で描きます (GPU が使えなければ、自動で CPU で描きます)。`SDL_GL_CreateContext` などで OpenGL も使えます (次の節)。
- スレッドを使うときは `cc game.c -lSDL2 -pthread` とします。`SDL_CreateThread`、鍵、セマフォ、条件変数が使え、音とタイマーのコールバックは専用のスレッドで動くので、`main` が忙しくても途切れません。見本は `mandel_mt.c` (計算はスレッド、描くのは `main`) です。本家と同じく、窓を開くことと描くことは `main` でします。
- Goose では公式の書き方 `extern "SDL2" { fn SDL_Init(flags: u32) -> i32; }` で、Ruby では `require "sdl2"` で使えます (`SDL.Init(SDL::INIT_VIDEO)`)。見本は `sdl_snake.goose` と `sdl_blocks.rb` です。
- まだ使えないもの: 録音、MIDI。`SDL_SetThreadPriority` は、受け取るだけで何もしません。

確かめたこと: SDL に付いている公式の自動テストを neo9 の中でコンパイルして実行し、128 文字を超えるエラー文が短くなる 1 件を除いて通りました (OpenGL など対象外のものを除く)。また、公開されている SDL 版 Doom のソース ([doomgeneric](https://github.com/ozkl/doomgeneric)、84 ファイル) を、変更なしでコンパイルし、[Freedoom](https://freedoom.github.io/) のデータで動くことを確かめました (`pkg doom` で入ります)。

## 3D

3D は GPU で描きます。入口は 4 つあります。

| 使うもの | 向いていること |
|---|---|
| `g3` | やさしい 3D。C、BASIC09、Pascal、Modula-2、Ruby のどれからも、`g3_box` のような 1 行で描ける |
| OpenGL ES 3.0 | シェーダーを自分で書く。パソコンやスマホ用のプログラムを持ってくる |
| WebGPU | 新しい世代の GPU の使い方。描くだけでなく、GPU で計算もする |
| raylib (`pkg raylib`) | 世界中で使われているゲーム作りのライブラリー |

### やさしい 3D (g3)

光、影、霧、つや、半透明、絵の貼り付け、`.obj` の読み込みがついています。窓、キー、マウス、2D の絵と文字は `gfx` のものがそのまま使えて、2D は 3D の上に重なります。

```c
#include <g3.h>
int main(void)
{
    g3_open("箱", 640, 400);
    while (gfx_key() != 27) {
        g3_camera(4, 3, 5,  0, 0, 0);          // 目の場所と、見る所
        g3_color(0xe0e0e0); g3_floor(0, -1, 0, 10, 10);
        g3_turn(gfx_time() / 20, 0, 1, 0);
        g3_color(0xff6040); g3_box(0, 0, 0, 1.5, 1.5, 1.5);
        g3_show();
    }
}
```

見本: `scene.c` (いろいろな形)、`boxes.c` (箱の数と速さを測る)、`planets.b09` (惑星)、`dominoes.pas` (ドミノ)、`Knot.mod` (自分で作る形)。手続きの一覧は `lib/g3.h` です。Ruby では `require "g3"` で、`G3.box(0, 0, 0, 1, 1, 1)` と書きます。

### OpenGL

```
cc cube.c -lGL                 GLES3/gl3.h か GL/gl.h を使う
cc shader.c -lSDL2 -lGL        SDL の窓で使う
```

- 中身はブラウザーの WebGL2 で、OpenGL ES 3.0 とほぼ同じです。GPU で計算した頂点の取り出し、uniform ブロック、まとめ描き、3D の絵も使えます。
- パソコンの OpenGL 3.3 用のプログラムも、多くがそのまま動きます。シェーダーの `#version 330` は自動で ES 用に直します。
- Goose では `extern "gl"`、Ruby では `require "opengl"` (`GL.Clear(GL::COLOR_BUFFER_BIT)`) で使えます。見本は `gl_waves.goose` と `gl_cube.rb` です。
- 使えないもの: `glBegin` などの古い命令、ジオメトリーシェーダー、計算シェーダー (どれも WebGL2 にありません。計算シェーダーは、次の WebGPU で使えます)。OpenGL で描ける窓は、1 つのプログラムに 1 つです。
### WebGPU

```
cc /h0/SAMPLES/particles.c -lwebgpu -o particles
particles                      100 万個の粒。計算も描画も GPU だけで行う
cc /h0/SAMPLES/particles_cpu.c -o particles_cpu
particles_cpu                  同じ粒を、WebGPU を使わず CPU だけで。速さを比べられる
cc /h0/SAMPLES/particles_mt.c -pthread -o particles_mt
particles_mt                   CPU だけで、スレッドで手分けして
```

- 世界で共通の C の見出し `webgpu.h` ([webgpu-native](https://github.com/webgpu-native/webgpu-headers)) が、そのまま使えます。パソコンの Dawn や wgpu-native 用に書いたプログラムと、同じ書き方です。
- neo9 だけの足し物は、窓につなぐ `neo9_surface(instance, gfx_window())` の 1 つです (`webgpu/neo9.h`)。シェーダーは WGSL で書きます。
- 計算シェーダー、GPU の結果の読み戻し、間接描画、まとめ描き (render bundle) などが使えます。窓を開かず、計算だけに使うこともできます。
- 誤りは、ブラウザーの説明の文が、そのまま端末に出ます。
- ブラウザーが WebGPU に対応していないときは、`wgpuInstanceRequestAdapter` が失敗を返します。
- Goose では、公式の `import gfx;` が WebGPU の上で動きます (シェーダーは GLSL)。見本は `webgpu_galaxy.goose` です。
- Ruby では `require "webgpu"` で使います。書き方は[ブラウザーの WebGPU](https://developer.mozilla.org/ja/docs/Web/API/WebGPU_API) と同じで、`device.createBuffer({...})` が `device.create_buffer(...)` になります。見本は `webgpu_sparks.rb` です。

### 速さのしくみ

プログラムは、OpenGL の命令を自分のメモリーの中の輪に書くだけです。**GPU 係** (`gpu.js`) という別のスレッドがそれを読んで、WebGL2 で描き、そのまま画面に出します (WebGPU も同じ仕組みで、係は `wgpu.js` です)。計算と描画が同時に進み、描画の途中で画面のスレッドを通りません。開発用の仮想マシンでは、`glDrawArrays` 1 回は、プログラムの側で約 0.03 マイクロ秒、GPU 係が WebGL に渡し終えるまで入れても約 0.3 マイクロ秒でした。`g3` は、同じ形をまとめて 1 回の命令で描きます。

自分のモジュールも、同じ方法でどの言語からもつなげます。C で `EXPORT("名前")` を付けた関数を書いて `cc -sub` で作り、Pascal なら `procedure 名前(...); external 'モジュール名';` と書きます。

## Qt

[Qt](https://www.qt.io/) は、世界中のパソコンのアプリに使われている、窓・ボタン・メニュー・表・文章の部品です (C++)。本物の Qt 6.8.3 を neo9 用に組み立てました。

```
pkg qt                                入れる (約 22 MB)
qt /h0/PKG/qt/samples/memo.cpp        コンパイル
memo                                  メモ帳が開く
```

`qt` 命令は、必要なら `moc` `uic` `rcc` を動かしてから C++ コンパイラーを呼びます。`.ui` (画面の設計図)、`.qrc` (絵などの埋め込み)、簡単な `.pro` も渡せます。

Goose と Ruby からも使えます。部品、属性、シグナルの名前は Qt の説明書と同じで、C++ のコンパイルは要りません。

```ruby
require "qt"
app = Qt::Application.new
button = Qt::PushButton.new("押す")
button.connect(:clicked) { button.text = "押した" }
button.show
app.exec
```

```
import qt;
fn main() {
    let button = qt::make("QPushButton", 0, "押す");
    qt::on(button, "clicked");
    qt::call(button, "show");
    while qt::next() { qt::set(button, "text", "押した"); }
}
```

見本は `qt_calc.goose` (電卓) と `qt_todo.rb` (やることの表) です。本物の Qt を持つ `qtpart` というプログラムが横で動き、部品 `qtlib` がパイプで話します。作れるのは、よく使う窓、入力、並べ方の部品です。自分で描く部品や、表のモデルを作ることは、C++ でします。

- Qt の窓の 1 つ 1 つが、neo9 の窓になります。画面の倍率に合わせてくっきり描き、文字は M PLUS 1p で出ます。
- 日本語の入力、ページの外との文字のコピーと貼り付け、ファイルを開く箱や色の箱が使えます。部品の言葉は、ブラウザーの言語に合わせて変わります。
- 使えるのは Core、Gui、Widgets、Xml です。**スレッド、ネットワーク、OpenGL、QProcess、印刷、QML は入っていません**。C++ の例外も使えません。
- Qt の利用条件は LGPL-3.0 です。Qt の中身はプログラムの中に一緒に入るので、作ったアプリを配るときは、この条件に従ってください (ソースも一緒に配るのが簡単です)。
- 移植の中身と組み立て方は `qt/` と [qt/README.md](qt/README.md) にあります。

## Goose

[Goose](https://github.com/aardappel/goose) は、2026 年に公開された新しい言語です。C に近い書き方で、ヒープもごみ集めもないのに、メモリーの間違いが起きないように作られています。公開されている本物のコンパイラーを、neo9 の中で動くようにしました。

端末の下の「Goose をはじめる」を押すと、Goose を入れ、ひな型 `/h0/USER/hajimete.goose` を作り、右の「プログラム」に開いて動かします。数字を変えて「コンパイルして実行」を押せば、すぐ試せます。端末からは、次のようにします。

```
pkg goose
goose new mygame                            すぐ動くひな型 mygame.goose を作る (文字だけなら goose new mygame text)
goose mygame.goose                          動かす
goose /h0/PKG/goose/samples/swarm.goose     5 万個の粒が、マウスに集まって渦を巻く
goose /h0/PKG/goose/samples/official/28_physics_boxes.goose     何千個もの箱が降って積もる (3D と物理)
pkg goosegames                              公式の見本のゲーム。minicraft と minidoom
```

```
import neo9;
fn main() {
    neo9::open("まる", 400, 300);
    loop {
        neo9::clear(0x102040);
        neo9::color(0xffc040);
        neo9::disc(neo9::mousex(), neo9::mousey(), 20.0);
        neo9::show();
        if neo9::key() == 27 { break; }
    }
}
```

- `goose` は、プログラムを C に直し、neo9 の `cc` でコンパイルして、そのまま実行します。最初の 1 回だけ、実行時の部品のコンパイルに数秒かかります。
- 公式の部品 `gfx` (3D)、`ui` (窓の部品)、`audio` (音)、`physics` (物理。Box3D) も、そのまま `import` できます。シェーダーは、コンパイルのときに WebGPU 用と WebGL2 用の両方に直され、ブラウザーが WebGPU に対応していれば WebGPU で、なければ WebGL2 で動きます。
- 公式の見本は、スレッドを使うものも含めて動きます。公式の試験の結果とも比べています。
- スレッド (`thread_fn`) と `par for` は、コアの数に合わせて本当に同時に動きます。見本は `/h0/PKG/goose/samples/mandel_mt.goose` です。スペースで、手分けと 1 本だけを切りかえて比べられます。
- にぎやかな見本が 3 つあります。`geese.goose` は 3000 羽のガチョウの群れ、`fireworks.goose` は水に映る花火 (どちらも `par for`)、`marbles.goose` はタイルをスレッドが待ち行列から取って塗るレイトレーシングです。
- 計算シェーダー (compute shader) は、WebGPU のときに使えます。くわしくは [goose/README.md](goose/README.md)。

`gfx_life.goose` (ライフゲーム)、`snd_box.goose` (音のます目)、`sdl_snake.goose` (へびのゲーム)、`gl_waves.goose` (波)、`webgpu_galaxy.goose` (銀河)、`qt_calc.goose` (電卓) は、GFX、SND、SDL、OpenGL、WebGPU、Qt の見本です。「プログラム」の一覧から選べます。

### ほかの言語の部品を呼ぶ

C、C++、BASIC09、Modula-2 で作った部品のモジュールを、Goose から呼べます。書き方は、公式の Goose が共有ライブラリーを呼ぶときと同じです。`basic09:` と `modula2:` の印だけは、neo9 で足したものです。

```
extern "calc" { fn add(a: i32, b: i32) -> i32; }              // C、C++   (cc -sub calc.c)
extern "basic09:grade" { fn grade(score: f64, rank: i32&); }  // BASIC09  (basic09 -sub grade.b09)
extern "modula2:Numbers" { fn Gcd(a: i32, b: i32) -> i32; }   // Modula-2 (m2 Numbers.mod)
```

モジュールはプログラムとは別のファイルのままで、始まるときにつながるので、部品だけを作り直せます。見本は 2 つあり、「プログラム」の一覧で選んで「コンパイルして実行」を押すと、部品作りから動かすところまで進みます。`fountain.goose` は、C が粒を動かし、BASIC09 が色を決め、Modula-2 が花の形を計算する光の噴水です (1 2 3 のキーで部品を 1 つずつ止められます)。`mix/mix.goose` は文字だけの短い見本です。一覧にある部品のソースを書きかえて同じボタンを押すと、その部品だけが入れかわります。渡し方の決まりは [goose/README.md](goose/README.md) に。

### テストを書く

`import testing;` でテストを書き、`prove` でまとめて動かします。

```
import testing;

fn add(a: i64, b: i64) -> i64 { a + b }

fn main() {
    describe("add") {
        test("two numbers") { expect(add(2, 3)).to_equal(5); };
    };
    done_testing();
}
```

```
prove                  今の場所の test/ の中を、全部動かす
prove -v test/a.goose  1 つを、出力も全部見る
```

- 新しい決まりは作らず、広く使われているものにならいました。書き方は [Jest](https://jestjs.io/docs/expect) (`describe` `test` `expect`)、結果の形は [TAP](https://testanything.org/)、`prove` は Perl の同じ名前の道具、置き場所の `test/` は公式の Goose の部品の決まりです。Goose の文法は変えていません。
- 確かめ方は `to_equal` `to_be_close_to` (小数) `to_be_greater_than` `to_be_less_than` `to_contain` です。合わないと、ファイルと行、実際の値と期待した値が出ます。
- TAP は文字だけの形なので、C や BASIC09 で書いたテストも、`ok 1 - 名前` と `1..個数` を出せば `prove` で動かせます。
- C、BASIC09、Modula-2 の部品を Goose のテストで確かめる見本が、`mix/test/parts.goose` にあります。

mruby のテストも同じ `prove` で動きます。下の「mruby」を見てください。

### 公式の形の部品

[公式の決まり](https://github.com/aardappel/goose/blob/main/docs/packages.md)のとおりに作られた部品を使えます。

```
import mylib from "../mylib";          // ディスクの中のディレクトリー
import mylib from "joe/mylib@v2";      // GitHub の版 v2
```

GitHub のものは、git の代わりに `pkg fetch` が取り寄せます (GitHub だけ。submodule と CMake を使うものは、まだ使えません)。C のソースは、`名前.build` の `c_sources` に書いてあれば一緒に組み立てます。

## mruby

`pkg mruby` で、小さな Ruby の [mruby](https://mruby.org/) 4.0.0 が入ります (取り寄せは約 1.2 MB)。

```
mirb                 1 行ずつ試す (↑ で前の行、Tab で名前の続き、exit で終わり)
mruby hello.rb       ファイルを動かす
mruby -e "puts 1+2"  1 行を動かす
```

- `` `dir` `` や `system("dir")`、`IO.popen` で、neo9 の命令を呼べます。
- ほかのファイルは `require_relative "add"`、部品は `require "testing"` で読みます。
- 正規表現と JSON は、まだ入っていません。

`mruby build` で、`require` したファイルごと 1 つの命令にまとめて配れます。もらった人に mruby は要りません。

```
mruby build hello.rb                     hello という命令ができる (約 1.5 MB)
pkg new mine ruby                        配るためのひな形 (mine/neo9.json と mine.rb)
mruby build mine/mine.rb -o mine/mine
pkg make mine                            mine-1.0.n9p (取り寄せは約 0.5 MB)
```

中身は、mruby のモジュールの終わりに、Ruby の命令の列を付け足したものです。動くときは、自分のモジュールを `F$CpyMem` で読みます。

重い計算は、Goose、C、BASIC09、Modula-2 で作った部品に任せられます。書き方は Ruby の標準の部品 [Fiddle](https://docs.ruby-lang.org/ja/latest/class/Fiddle=3a=3aImporter.html) と同じです。宣言には C のほかに Goose の書き方も使えるので、Goose の行をそのまま写せます。

```ruby
require "fiddle/import"
module Calc
  extend Fiddle::Importer
  dlload "calc"                                # goose build --shared calc.goose で作った部品
  extern "fn mean(v: const f64[:]) -> f64"     # calc.goose:  export fn mean(v: const f64[:]) -> f64 { ... }
end
Calc.mean([72, 95, 58])
```

- `goose build --shared` は、公式の Goose が共有ライブラリーを作るときの指定です。neo9 では、数 KB の部品のモジュールになります。
- 部品の中の本当の型と宣言をくらべ、合わなければ、動かす前に何番目の引数がちがうかを知らせます。ただし `i32` とポインターなど、WebAssembly で同じ型になるものは見分けられません。
- BASIC09 と Modula-2 の印 (`"basic09:calc"` `"modula2:Calc"`) と渡し方は、Goose から呼ぶときと同じです。配列をそのまま渡せることと、Goose の書き方は、標準の Fiddle にはなく、neo9 で足しました。
- `mruby build` でまとめた命令にも、部品は入りません。`neo9.json` の `files` と `bin` に書いて一緒に配ります。
- 見本は「プログラム」の一覧の `parts/parts.rb` です。使い方は `help part` で出ます。

テストは Goose と同じく `test/` に置き、`prove` でまとめて動かします。書き方は [RSpec](https://rspec.info/) にならいました。Goose のテストと同じ `test` や `to_equal` でも書けます。

```
require "testing"
require_relative "../add"

describe "add" do
  it "two numbers" do
    expect(add(2, 3)).to eq 5
  end
end
```

窓、音、3D などは、`require "gfx"` `"snd"` `"g3"` `"sdl2"` `"opengl"` `"webgpu"` `"qt"` で使えます。名前は C の頭を省いたもので (`SDL_Init` は `SDL.Init`、`GL_TRIANGLES` は `GL::TRIANGLES`)、中身は上と同じ部品です。

見本は「プログラム」の一覧の「Ruby (mruby)」にあります。`gfx_clock.rb` (時計)、`snd_piano.rb` (ピアノ)、`sdl_blocks.rb` (ブロックくずし)、`gl_cube.rb` (立方体)、`webgpu_sparks.rb` (火の粉)、`qt_todo.rb` (やることの表) と、会話の `talk.rb`、ファイルを動かす `hello.rb`、テストの `test/price_test.rb`、命令にまとめて配るファイルを作る `omikuji/omikuji.rb` です。

## マウスのほうを向くキュー (9eye)

`pkg 9eye` で、竜の子キューの小さな窓が入ります。卵の殻から半分出たキューが、窓の上のマウスのほうを向きます。目は動かず、体ごと向き直ります。

```
9eye &                        Esc か × で閉じる
```

描くのは向きが変わる間だけで、1 秒に 20 コマまでです。マウスが止まっていれば、何も描きません。3D は OpenGL ES で描くので、GPU が要ります。

## 表 (calc)

`pkg calc` で、CSV を読み書きする小さな表が入ります。升目に数字や `=B2*C2` のような式を入れると、変えるたびに計算し直します。

```
calc hyou.csv                 開く (なければ新しい表)
calc -p hyou.csv              窓を出さずに、式を答えに変えて出す
```

パイプの途中でも開けます。表を直して閉じると、式を答えに変えた CSV が次の命令へ渡ります。次の 1 行は、買い物の表を直してから、金額の多い順に棒で出します (`pkg mruby` も入れます)。

```
calc /h0/PKG/calc/samples/kaimono.csv ! mruby /h0/PKG/calc/samples/takai.rb
```

- 式: `+ - * / ^ %`、`SUM` `AVERAGE` `MIN` `MAX` `COUNT` `ROUND` `INT` `ABS` `SQRT`。`$A$1` は写してもずれません。
- 行と列の出し入れ、写す、元に戻すができます。保存した CSV に、式は式のまま残ります。
- 読めるのは UTF-8 の CSV で、10000 行、256 列までです。Excel では「CSV UTF-8」で保存してください。写すと貼るは calc の中だけで、パソコンのほかのアプリとの間では使えません。
- 書式、グラフ、複数のシートはありません。グラフは `r` パッケージでどうぞ。

## R へのつなぎ (統計とグラフ)

`pkg r` は、統計の言語 [R](https://www.r-project.org/) を mruby・Goose・C から使うための仲介ソフトです。R 本体は入っていません。R のプログラムを書かなくても、平均や回帰の計算とグラフが、配列を渡すだけでできます。

- R は、ブラウザー用に作られた [webR](https://docs.r-wasm.org/webr/latest/) 0.6.0 (R 4.6.0) です。neo9 には入っておらず、使うときに `webr.r-wasm.org` から読みます。初めは約 12 MB で、数秒かかります。つながっていないときは使えません。
- 2 次元のグラフは R が描きます。3 次元のグラフは neo9 の g3 が描くので、窓を引っぱると回り、ホイールで近づきます。`0` で始めの向き、Esc で閉じます。
- つなぎの `r` は MIT License、R は GPL (版 2 か 3)、webR の組み立て済みの物は GPL (版 3) です。くわしくは「[ライセンス](#ライセンス)」へ。

### mruby から

`pkg mruby` も入れます。`mirb` で 1 行ずつ会話できます。

```
1> require "/h0/PKG/r/r.rb"
1> x = [1, 2, 3, 4, 5]
1> y = [2.1, 3.9, 6.2, 7.8, 10.1]
1> R.mean(x)
 => 3.0
1> R.cor(x, y)
 => 0.998651755568966
```

R の関数は `R.名前` で呼べます。名前に点があるときは `R.call("t.test", x, y)`、R の式をそのまま渡すときは `R.eval("coef(lm(mpg ~ wt, mtcars))")` です。

表のファイルを読んで、3 次元の図にします。

```
mruby /h0/PKG/r/samples/yachin.rb               広さと駅からの遠さで、家賃がどう決まるか
mruby /h0/PKG/r/samples/yachin.rb 自分の表.csv    自分の数字で (1 行目に 3 つの名前、2 行目から 3 つの数字)
```

中心は、この 4 行です。

```ruby
R.plot3d("家賃", xlab: "広さ", ylab: "駅から", zlab: "家賃") do |g|
  g.points(x, y, z)
  g.fit("lm")          # 点に合う面。計算は R、図は neo9
end
```

neo9 のパイプも使えます。次の 1 行は、方形波を 32 回測って CSV で渡し、R の `fft` で sin の波に分け、重ねて、足して元の形に戻します。数を変えると、ひずみが減っていくのが見えます。

```
mruby /h0/PKG/r/samples/houkei.rb 32 ! mruby /h0/PKG/r/samples/fourier.rb 4
```

見本は「プログラム」の一覧の「R関係」に、Ruby、Goose、C をまとめて入れてあります。選んで、数字などを変えて、「コンパイルして実行」を押します。Ruby の見本には `pkg mruby`、Goose の見本には `pkg goose` も要ります。

| 見本 (`/h0/PKG/r/samples/`) | 中身 |
|---|---|
| `kaiwa.rb` (`mirb` で) | 会話。平均、相関、t 検定、回帰、まちがえたとき |
| `toukei.rb` | 平均、ばらつき、相関、回帰の短い例 |
| `yachin.rb` | 表を読んで、式と 3 次元の図に |
| `houkei.rb` `fourier.rb` | 方形波を波に分けて、足して戻す |
| `hizumi.rb` | 測る回数を 8、16、64、256 と増やしたときのひずみ |
| `graph.rb` | 2 次元。折れ線、棒、ばらつき |
| `kazan.rb` `ten3000.rb` | 火山の高さの表。3000 個の点に合う、なめらかな面 |
| `nami.rb` | 式から面。R を使わないので、つながっていなくても動く |

### Goose と C から

```
import std;
import r from "/h0/PKG/r";

fn main() {
    let x = [1.0, 2.0, 3.0, 4.0];
    let y = [2.1, 3.9, 6.2, 7.8];
    print(r::mean(x), " ", r::lm(x, y).slope);
    print(r::quantile(x, 0.9), " ", r::round(r::sd(y), 2));
    r::begin3d("波");
    r::surface3d(-3.0, 3.0, -3.0, 3.0) { a, b => a * b };
    r::show3d();
}
```

Goose では、`quantile` `sort` `pnorm` `rnorm` `shapiro_test` など、よく使う約 40 個の関数を R の名前で呼べます (名前の点は `_` に、`var` は Goose の言葉なので `variance` に)。ほかの関数は `r::nums("fivenum", x)` のように、名前を文字で渡します。自分の関数を足すときは、`r.goose` と同じ形の 1 行を書きます。

C でも、同じ関数を `r_名前` で呼べます。

```c
#include <stdio.h>
#include "r.h"

int main(void) {
    double x[] = {3, 1, 4, 1, 5}, out[5];
    printf("%g %g\n", r_quantile(x, 5, 0.9), r_round(r_sd(x, 5), 2));
    int k = r_sort(x, 5, 0, out);                     // 答えが並びのときは out に。k は入った数
    for (int i = 0; i < k; i++) printf("%g\n", out[i]);
    r_hist(x, 5, "題");
}
```

並びのすぐあとに数を書きます。C では引数を省けないので、`r_pnorm(1.96, 0, 1)` のように全部書きます。表にない関数は `r_fn("fivenum"); r_vec(x, 5); int k = r_getv(out, 5);` です。まちがいのときは、数は NaN、並びは 0 個になり、わけは `r_error()` でわかります。

`cc -I/h0/PKG/r prog.c /h0/PKG/r/rlib.c -o prog` でまとめます。

見本は `namae.goose` `ten_to_men.goose` `toukei.goose` `namae.c` `toukei.c` `nami.c` です。

### R をそのまま

`pc webr -e "summary(mtcars$mpg)"` で式を、`pc webr <prog.R` でファイルを動かせます。R は閉じた枠の中で動き、neo9 のディスクには触れません。ネットで話せるのは、webR の配り元 (`webr.r-wasm.org` と、追加パッケージの `repo.r-wasm.org`) だけです。

## パソコンのプログラムとのパイプ

neo9 のパイプに、パソコンのプログラムをつなげます。標準入力、標準出力、エラー出力どうしがつながるので、1 行の中で行って戻ることもできます。

```
dir ! pc sort /r ! grep m            neo9 → Windows → neo9
pc ipconfig ! grep IPv4              Windows → neo9
list memo.txt ! pc clip              neo9 → Windows のクリップボード
pc powershell -c Get-Clipboard >a.txt
dir ! sort.exe /r                    最後が .exe なら pc を省ける
pc notepad                           窓のアプリを開く
pc ls -l ! grep txt                  Mac、Linux
```

**はじめかた**: パソコンで小さな「橋」を動かし、その窓に出る `pc -k 合言葉` を neo9 で 1 回だけ打ちます。橋の窓は、使う間は開いておきます。

| パソコン | 窓に貼り付ける 1 行 | 必要なもの |
|---|---|---|
| Windows | `irm https://suzumrnob.github.io/neo9/pc/windows.txt \| iex` (PowerShell) | なし |
| Mac / Linux | `curl -fsSo neo9-pc.py https://suzumrnob.github.io/neo9/pc/neo9-pc.py && python3 neo9-pc.py` | Python 3 |

Chrome は、最初につなぐときに「このデバイス上のほかのアプリへのアクセス」の許可を聞きます。

**許したものだけが動きます**

- 知らないプログラムを頼まれると、橋の窓に中身が出て、`y` 今回だけ、`s` 同じ頼みはいつも、`a` このプログラムはいつも、`n` 断る、から選べます。neo9 の側からは許可できません。
- 橋は、このパソコンの中からの、公式のページからの、合言葉の合うつなぎだけを受けます。シェルは通しません。
- `cmd` `powershell` `bash` `python` などを `a` で許すと、neo9 のプログラムがパソコンで何でもできるようになります。`y` か `s` をすすめます。
- 許可は `%APPDATA%\neo9-pc.txt` (Mac と Linux は `~/.neo9-pc.txt`) に 1 行ずつ入ります。行を消して橋を動かし直すと取り消せます。

**文字のプログラムと、窓のアプリ**: Windows のプログラムのうち `sort` `findstr` `clip` `curl` などはパイプでつながりますが、メモ帳や Excel などの窓のアプリは、ふつう標準入出力を使わないので開くだけです。`pc -t 名前` で、動かさずに見分けられます。`dir` などの cmd の中の命令は `pc cmd /c dir` と書きます。

## パッケージ

ゲーム、言語、ライブラリー、データを、1 行で入れられます。画面の「パッケージ」の板からも同じことができます。

```
pkg list                    一覧
pkg doom                    Doom を入れる (必要なデータも一緒に入る)
doom                        遊ぶ
pkg remove doom             消す
pkg update                  新しい版にする
pkg install 持ち主/リポジトリー    GitHub にある、ほかの人のものを入れる
```

公式の一覧にあるもの: `doom` (データは `freedoom`)、`lua` (絵と音つき)、`sqlite`、`zlib`、`raylib`、`qt`、`goose`、`goosegames` (ミニ Minecraft とミニ Doom)、`r` (R へのつなぎ。統計とグラフ)、`calc` (CSV の小さな表)、`9eye` (マウスのほうを向くキュー)。どれも、公開されているソースを neo9 の `cc` でコンパイルしたものです (大きな Qt と Goose の本体だけは、同じ LLVM の系統を使ってパソコンの側で組み立てました)。作り方は `packages/`、出来上がりは `pkg/` にあります。

### 自分で作って配る

`pkg new mine` でひな形ができます。ディレクトリに `neo9.json` を置くだけです。

```json
{
 "name": "mine",
 "version": "1.0",
 "title": "短い説明",
 "author": "名前",
 "license": "MIT",
 "needs": ["cc", "sdl"],
 "files": ["mine.c", "data/title.png"],
 "build": ["cc mine.c -lSDL2 -o mine"],
 "bin": {"mine": "mine"}
}
```

| 項目 | 意味 |
|---|---|
| `files` | 入れるファイル。`/h0/PKG/名前/` の下に同じ形で入る |
| `needs` | 先に入れるもの。公式の名前、`持ち主/リポジトリー`、`cc` (コンパイラー)、`sdl` |
| `build` | 入れるときに、その場所で実行する命令。コンパイル済みのものを配るなら要らない |
| `bin` | 命令の名前と、そのモジュール。普通の WASI の `.wasm` でもよい (自動でモジュールになる) |
| `run` | 命令の名前と、`/h0/PKG/名前` に移ってから実行する 1 行。データを近くに置くゲームなどに |
| `install` | ほかの場所に置くファイル。`LIB` `DEFS` `SAMPLES` `SYS/FONTS` の下だけ。例: `{"libz.a": "LIB/cc/lib/libz.a"}` |
| `usage` `about` `home` | 使い方、説明、もとの場所 |

- **GitHub に置く**: リポジトリーの一番上に置けば `pkg install 持ち主/リポジトリー`、下のディレクトリなら `持ち主/リポジトリー/ディレクトリ`、版を選ぶなら最後に `@タグ` を付けます。見本は `pkg install suzumrnob/neo9/examples/hello-pkg` です。
- **1 つのファイルにする**: `pkg make mine` で `mine-1.0.n9p` ができます。どこかの https の場所に置き、`pkg install https://.../mine-1.0.n9p` で入れます (その場所が、ほかのサイトからの読み込み (CORS) を許している必要があります。GitHub Pages は許しています)。
- **公式の一覧に載せる**: このリポジトリーに提案してください。

### デスクトップ (pkg desk)

```
pkg desk                    入れる (初めは、ピアノと Qt と 9eye も合わせて約 45 MB)
desk &                      デスクトップを開く
```

アイコンからアプリを始め、フォルダーとファイルを開きます。ソースと、くわしい説明は [neo9-desk](https://github.com/suzumrnob/neo9-desk) にあります。

### ピアノで MIDI の曲とジャズを演奏する (pkg piano)

```
pkg piano                   入れる (約 19 MB)
piano                       一覧から選んで演奏
piano clair.mid             すぐに演奏
piano -j                    ジャズの一覧から選んで演奏
piano -n 1234 ladybegood    1234 番の演奏を、もう一度弾く
piano -w a.wav clair.mid    音のファイルにする
```

- 音は、ヤマハの自動演奏ピアノ Disklavier Pro を録音したものです (FreePats project の YDP Grand Piano、CC BY 3.0)。録音は強めに弾いた音なので、弱い音は、それを小さく、やわらかく加工して鳴らします。
- 開くと 1 番の曲が始まります。一覧の上の「クラシック」と「ジャズ」で切り替えると、その一覧の 1 番の曲が始まります。止めるのはスペースキーです。
- 手持ちの `.mid` は、neo9 の画面へ落とすと、すぐ弾きます (`/h0/USER` に入り、「クラシック」の一覧の終わりに出ます)。画面の鍵盤は、マウスで弾けます。
- **つないだピアノやキーボード** (MIDI) を弾くと、neo9 のピアノの音で鳴り、画面の鍵盤も光ります。左上の「ピアノをつなぐ」を押し、ブラウザーの問いに「許可」と答えてください。曲やジャズに合わせて弾けます。弾いた音の大きさは、鍵盤の右上に出る「弾く音」のつまみで、曲とは別に変えられます。鍵の強さと、ダンパーとソフトのペダルが使えます。もう一度押すと、切れます。
  - ピアノに「USB TO HOST」の口 (四角い Type B) があれば、パソコンとケーブルでつなぎます。
  - 古いピアノの丸い 5 ピンの「MIDI」の口は、USB-MIDI の変換器でつなぎます。変換器の IN をピアノの MIDI OUT へ、OUT を MIDI IN へ差します。弾いても鳴らないときは、2 本を差し替えてください。
  - **ピアノに弾かせる**: 右に出る「ピアノに弾かせる」を押すと、曲のピアノの音を、つないだピアノが鳴らします。ジャズでは、ベースとドラムがパソコンから鳴ります。ピアノの方が早く聞こえるときは「音の遅れ」を増やし、遅く聞こえるときは減らします。変換器の OUT を、ピアノの MIDI IN につないでおきます。鳴らないときは「番号」を 1 から順に変えてみてください (ピアノが受ける番号は、機種や設定で違います)。`.mid` の曲がどのチャンネルで書かれていても、選んだ番号に直して送ります (太鼓のチャンネル 10 は送りません)。
  - Chrome か Edge で使えます。
  - ピアノ自身の音と重なるときは、ピアノの音量を下げてください。Bluetooth のスピーカーは音が遅れるので、弾くときは、パソコンのスピーカーか、線でつないだヘッドホンが向いています。
- 楽譜から作った曲のように、強さが全部同じ曲やペダルのない曲には、足りない強弱とペダルを自動で付け、旋律を立てます。テンポも、句の中ほどで少し進み、終わりでゆるむように揺らし、その上に、長い周期の 1/f のゆらぎを小さく重ねます (「表情」のボタンで切れます。ラグタイムは揺らしません)。人が弾いた曲は、そのまま演奏します。
- **ジャズ**は、ピアノ、ベース、ドラムの 3 人の演奏です。12 曲付き。テーマのあとのアドリブは neo9 がその場で作るので、弾くたびに変わります。「別の演奏」で作り直し、「戻す」で前の演奏に戻れます。画面に出る番号を `-n` に付けると、同じ演奏をもう一度聴けます。
- 「ベース」と「ドラム」は 1 つずつ切れます。両方切ると、ピアノだけになります。
- メロディーとコードを書いた楽譜 (`.lead`) を `/h0/USER` に置くと、自分の曲もジャズになります。書き方は `/h0/PKG/piano/jazz/README.md` にあります。
- Bluetooth のスピーカーで音が遅れるときは、「音の遅れ」で、絵と、つないだピアノへ送る音を、スピーカーの音に合わせます。音量、響き、音の遅れは、次に開いたときも同じです。
- `-s 音源.sf2` で、ほかの SoundFont も使えます。ソースは `/h0/PKG/piano` の `piano.c` `engine.h` `jazz.h` です。

### 外の C のソースを部品にする (pkg port)

`pkg port` は、neo9 用に作られていない C のライブラリーを GitHub から取り寄せて、部品モジュールにします。もとのソースは変えません。

```
pkg port codeplea/tinyexpr
```

これで `/h0/CMDS/tinyexpr` (部品モジュール) と `/h0/PKG/tinyexpr/` (公式の Goose の部品と同じ並び) ができ、Goose では次のように使えます。

```
import tinyexpr from "/h0/PKG/tinyexpr";
fn main() {
    var wrong: i32 = 0;
    print(tinyexpr::te_interp("sqrt(3^2+4^2)", wrong));     // 5
}
```

していることは、次のとおりです。

1. 名前の同じ `.h` と `.c`、そこから `#include` されているもの、使う条件 (LICENSE) を取り寄せる。いつのソースかも記録する
2. 使う条件を見せて、入れてよいか聞く (`-y` を付けると聞かない)
3. ヘッダーから関数の形を読み、間をつなぐ `n9port.c` と Goose の宣言を作る
4. `cc -sub` で組み立てて入れる

ソースと作り方は、今のディレクトリーの `tinyexpr/` に残ります (宣言は `tinyexpr.goose`、C は `src/`)。直したら `pkg install tinyexpr/` で組み立て直し、`pkg make tinyexpr` で配れる形にします (もとの使う条件に従ってください)。消すのは `pkg remove tinyexpr` です。

| 書き方 | |
|---|---|
| `pkg port nothings/stb stb_perlin.h -n perlin` | 使うファイルを選ぶ。`-n` は部品の名前 |
| `pkg port codeplea/tinyexpr my.c` | 自分の `.c` を足して、1 つの部品にする |
| `pkg port mylib/` | neo9 のディスクにあるソースから作る |

C と Goose の形の対応です。

| C | Goose |
|---|---|
| `int` `double` など | `i32` `f64` など |
| `const char *` | `const u8[:]` (文字列) |
| `const double *v, int n` | `const f64[:]` (個数も一緒に渡る) |
| `int *error` | `i32&` |
| 構造体などへのポインター | `i32` (番号。0 は「なし」) |
| 文字列を返す | 最後に `out: u8[:]` が増え、長さを返す |

つなげないのは、構造体そのものの受け渡し、関数を渡す関数、個数の決まっていない引数 (`printf` の形)、C++ のクラスです。つなげなかった関数は、名前と訳を表示します。渡した文字列は呼び出しの間だけのものなので、その場所を覚え続ける関数には向きません。番号で受け取ったものは、Goose の安全の決まりの外にあります (C と同じく、自分で片付けます)。

C のプログラムからも `F_Link` と `F_Entry` で呼べます。その場合は、部品が借りる関数を `cc prog.c -Wl,--export=malloc,--export=free` のように出しておきます (足りないと `unresolved malloc` と言って止まります)。Goose では自動です。

見本は Goose の `graph.goose` (打った式が、その場でグラフになる) です。

### 安全について

- 公式のものは、中身を SHA-256 で確かめてから入れます。
- 公式の一覧にないものは、作者・使う条件・実行される命令を見せて、確かめてから入れます。
- パッケージのプログラムは WebAssembly のモジュールとして動き、触れるのは neo9 のディスクと画面と音だけです。パソコンのファイルや、ネットワークには触れません (R を使うプログラムだけは、R を読むために webR の配り元とつながります。ほかの相手とは、R の関数を使っても話せません)。ただし、neo9 のディスクの中のファイルは読み書きできます。
- JavaScript で書いたモジュールは、neo9 に最初から入っているものだけが動きます。

## 速さ

`bench` で測れます。開発に使った 2 コアの仮想マシンの Chrome では、次のくらいでした (機械によって変わります)。

| 項目 | 結果 |
|---|---|
| システムコール `F$ID` | 約 10 ナノ秒 |
| システムコール `I$Write` (1 バイト) | 約 70 ナノ秒 |
| fork から終了、wait まで | 約 0.3〜0.5 ミリ秒 |
| パイプ | 約 2 GB/秒 |
| ファイルの読み書き (メモリー上) | 約 1.4〜4 GB/秒 |

作ったプログラムの速さです。`/h0/SAMPLES/speed.c` を、同じ機械で、パソコン用の clang 18 (`-O3 -msse4.2`) と比べました。何度か測った中の幅です。

| 項目 | パソコン用 | neo9 (Chrome) |
|---|---|---|
| fib(40) | 411 ms | 216〜418 ms |
| 天体の動き (nbody) | 123 ms | 137〜297 ms |
| 行列のかけ算 | 534 ms | 395〜757 ms |
| 素数のふるい | 172 ms | 156〜290 ms |
| マンデルブロ | 79 ms | 93〜170 ms |
| qsort 400 万個 | 638 ms | 496〜1240 ms |
| 整数の長いループ | 401 ms | 459〜703 ms |

言語どうしの比べです。同じ計算 (fib(38)、素数のふるい、行列、1 億回のループ) を 4 つの言語で書き、`time` で測りました。同じ機械の Chrome で、何度か測った中の幅です。

| 言語 | 見本 | 合計 |
|---|---|---|
| C | `langs.c` | 340〜490 ms |
| Modula-2 | `MODULA2/Speed.mod` | 335〜365 ms |
| Pascal | `PASCAL/speed.pas` | 345〜400 ms |
| BASIC09 | `BASIC09/speed.b09` | 635〜650 ms |

BASIC09 の差は、ほとんどが手続きの呼び出しです。`RUN` は引数を番地で渡す決まりなので、その分だけ C より重くなります。

絵の速さ (`gspeed.c`、同じ機械の Chrome、640x480 の窓、2 回目の値)。CPU だけで描いています。

| 項目 | 1 秒に描ける数 |
|---|---|
| 線 (長さ約 400、なめらか) | 約 30 万 |
| 四角 100x100 | 約 100 万 |
| 円 (半径 20、なめらか) | 約 23 万 |
| 絵 32x32 (半透明の合成つき) | 約 115 万 |
| 文字 | 約 340 万 |
| 画面全体 (640x480) を出す | 約 1.3 万 |

V8 (Chrome の中の WebAssembly の実行係) は、新しいプログラムをまず簡単な翻訳で動かし、あとから最適化します。そのままだと、1 回だけ呼ばれて長く回る関数が 2〜3 倍遅いまま終わります。そこで `cc` は、ループを持つ関数に短い「準備運動」を仕込み、最初の実行の直前にそれだけを回して、最適化を先に始めさせます (`lib/warm.c`)。計算の結果は変わりません。

## しくみ

- **カーネル** (`kernel/kernel.c`) は C で書いて WebAssembly にしたものです。すべてのプロセスが同じ共有メモリーの上で、このコードを直接呼びます。別のスレッドへ頼みに行かないので、システムコールは関数呼び出しの速さです。待つときだけ `memory.atomic.wait` で眠ります。
- **プロセス** は 1 つが 1 つの Web Worker で、自分だけのメモリーを持ちます。番地はどれも 0 から始まり、ほかのプロセスは見えません。空いた Worker を用意しておくので、fork はすぐ終わります。
- **モジュール** は `.wasm` そのものです。最初の区画に、名前、型、属性、改訂、版、大きさ、CRC を入れてあります (同期バイトは OS-9 と同じ `87CD`)。使う数が 0 になると消え、`load` しておけば残ります。
- **副プログラムのモジュール** は、動いているプロセスに `F$Link` でつなげます。`plot fsin` がその例です。関数は `F$Entry` で取り出して、普通の関数ポインターとして呼びます。
- **窓** の絵は、プロセスが自分のメモリーの中に描きます (`mods/gfx.c`、SIMD を使用)。画面のスレッドは、出来上がった 1 枚を毎フレーム写すだけです。線 1 本ごとの連絡がないので速く、3 枚の画面を入れ替えるので、描きかけは見えません。
- **3D** の命令は、モジュール `gl` (`mods/gl.c`) がプロセスのメモリーの輪に書き、GPU 係の Worker (`gpu.js`) が描きます。関数の表は `gl/api.mjs` にあり、組み立てのときに両側の部品を作ります。
- **ディスク** は RBF の考え方の新しい形です。ブロックは 4096 バイト、空き表、ファイルごとの記述子 (FD) と区画の一覧を持ちます。昔の RBF のディスクとは互換ではありません。
- **WASI** は、WebAssembly のプログラムの標準的な入出力の決まりです。`proc.js` が WASI の呼び出しを neo9 のシステムコールに直します。clang もこれで動いています。
- **共有メモリー** には特別な応答の見出し (COOP/COEP) が要ります。GitHub Pages では付けられないので、`sw.js` (サービスワーカー) が付けます。初めて開いたとき、1 回だけ自動で読み直します。 サービスワーカーを受け付けないブラウザー (Claude デスクトップの中のブラウザーなど) では動きません。

### システムコール

名前は OS-9 のままで、C からは `$` を `_` に変えて呼びます (`I_Write` など。`lib/os9.h`)。戻り値が負なら、エラー番号にマイナスを付けたものです。

- 入出力: `I$Open` `I$Create` `I$Close` `I$Dup` `I$Read` `I$ReadLn` `I$Write` `I$WritLn` `I$Seek` `I$Delete` `I$MakDir` `I$ChgDir` `I$GetStt` `I$SetStt`
- プロセス: `F$Fork` `F$Chain` `F$Wait` `F$Exit` `F$Send` `F$Icpt` `F$Sleep` `F$ID` `F$SPrior` `F$GPrDsc` `F$CpyMem`
- モジュール: `F$Link` `F$Load` `F$UnLink` `F$UnLoad` `F$GModDr` `F$CRC`
- 時刻: `F$Time`
- 窓と音 (`gfx` と `snd` の中で使うもの): `F$Win` `F$Glyph` `F$Decode` `F$Decoded` `F$Snd` `F$Pcm` `F$GL`
- neo9 で足したもの: `I$Pipe` `I$Stat` `I$Attr` `I$Rename` `F$Entry` `F$Parm` `F$Tick` `F$TZ` `F$GInfo` `F$Cores`

## 分かっている違いと限り

- 優先度 (`setpr`) は記録だけです。どのスレッドをどのコアで動かすかは、ブラウザーと元の OS が決めます。
- 利用者は 1 人だけです。ログインはありません。
- プロセスは同時に 60 まで (スレッドも数え、スレッドを作れるのは合わせて 56 まで)、端末は 4 つまでです。
- ディスクは最大 1 GB で、メモリーの少ない端末では自動で小さくなります。前からの小さいディスクは、中身をそのままに、開いたときに自動で広がります。
- 開いたときに、どのファイルのものでもなくなった領域と、途中で止まった `cc` の残り (`/h0/TMP/cc…`) を片付けます。

## ファイル

| 場所 | 中身 |
|---|---|
| `kernel/kernel.c` → `kernel.wasm` | カーネル |
| `cmds/` `mods/` `sys/` → `disk.bin` | 命令 (シェルも)、副プログラム、最初のディスクの文書 |
| `lib/` | プログラム用の見出しと C ライブラリー |
| `proc.js` | プロセスを走らせる Worker |
| `machine.js` | カーネルと Worker をそろえる側 |
| `win.js` `snd.js` | 窓と音の画面側 |
| `gl/` `gpu.js` (`glops.js`) | OpenGL ES の見出しと関数の表、GPU 係 |
| `wgpu/` `wgpu.js` (`wgops.js`) | `webgpu.h` と、そこから自動で作る関数の表、WebGPU の係 |
| `term.js` `main.js` `index.html` `style.css` | 画面 |
| `webr.js` | R (webR) を閉じた枠で動かし、パイプにつなぐ |
| `kyu.js` | 竜の子「キュー」の絵、動き、鳴き声 |
| `lang/` | BASIC09、Pascal、Modula-2 を C に直すコンパイラーと、実行時の部品 |
| `packages/` `tools/mkpkg.mjs` | 公式のパッケージの作り方。出来上がりは `pkg/` |
| `examples/hello-pkg/` | 配るパッケージの見本 |
| `samples/` | 見本 (`/h0/SAMPLES`) |
| `sdl/` `tools/mksdl.mjs` | SDL2 を neo9 のモジュールにする部品と組み立て |
| `qt/` `tools/qtport.mjs` `tools/qtconf.sh` | Qt の neo9 用の部品、小さな変更、組み立ての設定 |
| `pc.js` `pc/` `cmds/pc.c` | パソコンとの橋 (ページの側、パソコンの側、命令) |
| `goose/` `tools/goose.mjs` `tools/goose.sh` `tools/goosegfx.sh` | Goose の neo9 用の部品と組み立て |
| `tools/spv2wgsl/` | Goose のシェーダーを WGSL に直す命令 (Rust の naga を使う) |
| `ring.js` | 音のスレッド (AudioWorklet) |
| `tools/mkmt.mjs` `lib/mt.c` | スレッド用の標準ライブラリーをまとめる (wasi-sdk 32 を使う) |
| `cc/` | LLVM、標準ライブラリー、SDL2。利用条件は `LICENSES/` |
| `tools/stamp.mjs` → `version.json` | 公開したファイルの版。新旧が混ざらないようにする |
| `saver.js` `sw.js` | ディスクの保存係、サービスワーカー |
| `test/` | テスト |

使うだけなら組み立ては不要です。C を変えたときは、clang と wasm-ld (LLVM 18 で確認) を入れて次のようにします。

```
node tools/build.mjs
node test/os.test.mjs
node test/cc.test.mjs
node test/disk.test.mjs     # ディスク (大きさ、点検、保存係)
node test/thread.test.mjs   # スレッド
node test/sdlmt.test.mjs    # SDL2 のスレッド
node test/lang.test.mjs
node test/gfx.test.mjs
node test/sdl.test.mjs
node test/pkg.test.mjs
python3 test/gl.test.py     # 3D。Chrome と playwright が要る
python3 test/wgpu.test.py   # WebGPU。同じく
node tools/sbom.mjs --check  # 部品表と条件の文書
node test/goose.test.mjs    # Goose の公式の見本
node test/goosemt.test.mjs  # Goose のスレッド
python3 test/goosegfx.test.py ../ext/goose/src   # Goose の公式の gfx・ui・audio・physics の試験。Chrome と Goose のソースが要る。終わりに webgl2 を付けると WebGL2 で
node test/pc.test.mjs       # パソコンとの橋
python3 test/qt.test.py     # Qt。同じく
python3 -m http.server      # http://localhost:8000/ で開く
```

## ライセンス

neo9 自身のコードは [MIT License](LICENSE) です (Copyright (c) 2026 suzumrnob)。使う、直す、配る、売るなど自由にできます。条件は、この表示を残すことだけです。neo9 で作ったプログラムは、作った人のものです (Qt などの部品を入れたときは、その部品の条件も付きます)。

neo9 のコードの多くは、AI（Claude Opus 5.6 など）が著者の指示を受けて書いたものです。

次の部品には、それぞれの条件があります。

LLVM、SDL2、Qt、Doom など、公開されている成果を使っています。部品の一覧、条件の文書、加えた変更、自動の点検は [LICENSES/README.md](LICENSES/README.md) にまとめてあります。

統計の言語 R と、それをブラウザー用にした webR は、neo9 にも `r` パッケージにも入っていません。使うときに、ブラウザーが配り元から直接読みます。R は GPL (版 2 か 3)、webR の組み立て済みの物は GPL (版 3) です。R や webR を自分の作品に入れて配るときは、その条件に従ってください。

## これから

1. OS の芯 (できました)
2. neo9 の中で使う言語 (できました。C、C++、BASIC09、Pascal、Modula-2)
3. 窓と 2D の絵、音、マウス (できました)
4. SDL2 (できました)
5. パッケージの仕組み (できました)
6. 3D (できました。WebGL2 の上の OpenGL ES 3.0。WebGPU は 11)
7. Qt (できました。Core、Gui、Widgets、Xml)
8. パソコンのプログラムとのパイプ (できました。許したものだけ)
9. Goose 言語 (できました)
10. Goose の公式のグラフィックス (できました。`gfx` `ui` `audio` `physics`)
11. WebGPU (できました。`webgpu.h` と計算シェーダー。Goose も WebGPU で動く)
12. スレッド (C の `pthread` と C++ の `std::thread` ができました。SDL2 と Goose のスレッドもできました)

ここまで (1〜12) が **level 1**、動く土台です。

13. Ruby (できました。mruby。絵、音、3D、Qt も使える)
14. テスト (できました。`prove` でまとめて動かす)
15. まとめて配る (できました。`mruby build` など。もらった人は言語を入れなくても動かせる)
16. 日付と起動で動く命令、端末の上の絵 (できました。`atdate` `every` `fly`)
17. シェルの履歴と候補、`&&` `||`、`alias`、保存するたびに動かし直す `watch` (できました)

ここから (13〜17) が **level 2** です。書く、試す、配るまでを、neo9 の中で続けてできます。起動したときの表示も「level 2」です。何がいつ増えたかは [CHANGELOG.md](CHANGELOG.md) にあります。

この level は neo9 の節目の呼び名で、昔の OS-9 の Level One と Level Two とは意味が違います。プロセスごとにメモリーを分けることは、neo9 では初めからできています。
