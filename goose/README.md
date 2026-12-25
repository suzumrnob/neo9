# Goose を neo9 で動かす部品

[Goose](https://github.com/aardappel/goose) (Wouter van Oortmerssen ほか、Apache License 2.0) のコンパイラー本体を WebAssembly にして、neo9 の命令 `goose` にしたものです。Goose は C を 1 本出すので、それを neo9 の `cc` (LLVM) でコンパイルします。

## 保守のしかた

上流のソースはそのまま使い、変える所は `patch.mjs` に集めてあります。変える所が上流で変わると、組み立てが止まって知らせます。

| 場所 | 中身 |
|---|---|
| `patch.mjs` | 上流への小さな変更 (32 ビットのポインター、スレッド、メモリーの分け方、C コンパイラーへの引数) |
| `n9process.cpp` `n9progress.cpp` `jit.h` | 差し替え: ほかの命令の起動、進み具合の表示、その場実行 (使わない) |
| `n9main.h` | `goose x.goose` でそのまま実行する仕組みと、ひな型を作る `goose new`、はみ出しの検査の埋め込み |
| `rt/` | 作ったプログラムが使う見出しと、neo9 の窓・2D・音を使う `neo9.goose`、テストの部品 `testing.goose`、Qt の `qt.goose` |
| `gfx/` | 公式の `gfx` `audio` が使う SDL3 の関数を neo9 の上に作ったもの、Box3D 用の SIMD の見出し |
| `samples/` | 見本 |
| `new/` | `goose new` のひな型。`@name@` が、付けた名前に変わる |

```
node tools/goose.mjs ../ext ../ext/wsdk/…    例外つきの libc++ とコンパイラーを、まとめて作る (cmake は要らない。Windows でもできる)。下の gooseeh.sh と goose.sh の代わり
tools/gooseeh.sh ../ext        例外つきの libc++ (1 回だけ)
(tools/spv2wgsl で) cargo build --release --target wasm32-wasip1   WGSL に直す命令 → ../ext/nagatool/target/ に置く
tools/goose.sh ../ext          コンパイラー → ../ext/goose/goose.wasm
tools/goosegfx.sh ../ext       公式の部品 → ../ext/goose/pkgobj/libgfx.a libphysics.a
node tools/mkpkg.mjs ../ext goose
node tools/mkpkg.mjs ../ext goosegames     (goose のあとで)
node test/goose.test.mjs
node test/goosemt.test.mjs                  (スレッド)
node test/prove.test.mjs                    (testing、prove、公式の形の部品)
python3 test/goosegfx.test.py ../ext/goose/src     (Chrome が要る)
```

## もとの Goose との違い

- データの山は、仮想メモリーの予約の代わりに、プロセスのメモリー (約 1 GB) を山の数で分けて使います。1 つの山は多くて 256 MB です。
- もとの Goose は、はみ出しを保護ページで止めます。neo9 では、山の先頭を書き戻すたびに検査します。大きな繰り返しの途中では、止まるまでに少し遅れることがあります。
- スレッド (`thread_fn` `thread_spawn` と、`qput` `qget` の待ち行列) と `par for` は、neo9 のスレッドで動きます。使うプログラムにだけ、`cc` に `-pthread` を付けます。
  - 一度に動けるのは、neo9 全体で 56 本までです。いっぱいのときは、どれかが終わるのを待ってから作ります。3 秒待っても 1 本も終わらなければ、`cannot create thread` で止まります。
  - データの山は、`main` が合わせて 384 MB、スレッドが合わせて 256 MB です。`hardware_threads()` は、コアの数と、この 256 MB に入る数の、小さいほうを答えます。それより多く同時に動かすと、超えた分のスレッドの山は 1 つ 1 MB になります。
  - スレッドの C のスタックは 2 MB です。
- `trim_memory()` は、いつも `false` です (WebAssembly は、使い終わったメモリーを返せません)。
- `physics` は 1 つのスレッドで計算します (いくつを頼んでも 1)。

## ほかの言語の部品 (モジュール) を呼ぶ

公式の `extern "名前" { ... }` は共有ライブラリーを開きます。neo9 では、同じ書き方で部品のモジュールを `F$Link` でつなぎます (`rt/dlfcn.h`)。neo9 だけの短い書き方 `extern fn f(...) = "名前.f";` も通りますが、公式の Goose では使えないので、見本では使いません。モジュールは `/h0/CMDS`、なければ今のディレクトリーから探します。 外の C のライブラリーから部品と宣言を作るのは `pkg port` で、`import 名前 from "/h0/PKG/名前";` で使います。GitHub の部品の取り寄せは、`git` の代わりに `pkg fetch` を呼びます (`patch.mjs`)。

| 部品 | 名前の書き方 | 作り方 |
|---|---|---|
| C、C++ | `extern "calc" { fn add(...); }` | `EXPORT("add")` を付けた関数を書いて `cc -sub calc.c` |
| BASIC09 | `extern "basic09:calc" { fn calc(...); }` | `basic09 -sub calc.b09` |
| Modula-2 | `extern "modula2:Calc" { fn Add(...); }` | `m2 Calc.mod` (IMPLEMENTATION MODULE) |

| Goose の引数 | C、C++ | BASIC09 | Modula-2 |
|---|---|---|---|
| `i32` | `int` | `INTEGER` | `INTEGER` |
| `f64` | `double` | `REAL` | `REAL` |
| `u8` / `bool` | `unsigned char` / `bool` | `BYTE` / `BOOLEAN` | `CHAR` / `BOOLEAN` |
| `i64` / `f32` | `long long` / `float` | なし | `LONGINT` / なし |
| `i32&` | `int *` | `INTEGER` (書き換えが返る) | `VAR` の `INTEGER` |
| `f64[:]` | `double *` と `int` (個数) の 2 つ | 同じ大きさの配列 | `ARRAY OF REAL` |
| `u8[:]` | `char *` と `int` | `STRING` (短いときは 255 で終わる) | `ARRAY OF CHAR` |

- BASIC09 の手続きは値を返せません。答えは参照 (`&`) で受け取ります。参照でない引数は、書き換えても戻りません。
- C の部品は、宣言と部品の中の本当の型を、コンパイルのときにくらべます。合わなければ、何番目の引数がちがうかを出して止まります。BASIC09 と Modula-2 の部品は、Goose の側に書いたものを信じます (合っていないと `Parameter error` などで止まるか、違う値になります)。
- `gfx` `snd` `gl` `SDL2` も同じ書き方で呼べます。窓などの目印は、公式の決まりどおり `u64` で受け取ります (部品が 32 ビットなら、渡すときに直します)。
- 部品は標準の関数 (`printf` や `std::string` など) を持たず、呼ぶ側から借ります。Goose は、組み立てるときに部品の中を見て、必要なものを入れます (`n9main.h` の `N9Lend`)。そのため**先に部品を作ってから、Goose のプログラムを組み立てて**ください。あとで部品が新しい関数を使うようになって `unresolved 名前` と出たら、Goose のプログラムを組み立て直します。
- Modula-2 の部品が使えるのは、`InOut` `RealInOut` `Strings` `Storage` `MathLib0` `FileSystem` `Terminal` `OS9` `Loader` です。`Gfx` `G3` `Snd` と、ほかの自作の MODULE を `IMPORT` する部品は使えません。
- Modula-2 に、空のスライスは渡せません。
- `main` のあるプログラムは、部品としてはつながりません。Pascal では部品を作れません。

### Goose で部品を作る

公式の `goose build --shared 名前.goose` が、neo9 では部品のモジュールを作ります (`cc -shared` は `cc -sub` と同じです)。`export fn` を付けた関数と、始めと終わりの `goose_init` `goose_exit` を外から呼べます。Ruby からの呼び方は `help part` に。

- スレッドと、`gfx` などの公式の部品は使えません。`print` やファイルは使えます。
- データの山は、呼ぶ側のメモリーの中に、合わせて 128 MB、1 つ 32 MB まで取ります。
- 実行時エラー (はみ出しなど) は、呼んだプログラムごと止めます。
- 部品から Goose の部品を `extern` で呼ぶときは、スライスの渡し方が C の部品とちがいます (`export fn` は、場所と 64 ビットの個数を入れた入れ物の場所を受け取る)。

## 公式の gfx・ui・audio・physics

公式の部品は SDL3 の GPU 機能 (Vulkan、Metal、Direct3D 12) の上に作られています。公式のソースには手を加えず、**使われている SDL3 の関数だけ**を `gfx/` に作りました。GPU の部分は 2 通りあり、始めるときに選びます。

| 使うもの | いつ | 中身 |
|---|---|---|
| WebGPU | ブラウザーが対応していれば | `gfx/n9sdl3_wgpu.c`。計算シェーダーも使える |
| WebGL2 | なければ | `gfx/n9sdl3_gpu.c`。シェーダーから読む表 (storage buffer) は、絵に写して渡す |

環境変数 `GOOSE_GFX_DRIVER` を `webgl2` か `webgpu` にすると固定できます (C の `setenv` など、プログラムの中で決めます)。

- シェーダー: Goose のコンパイラーは GLSL を SPIR-V に直します。そこから、WebGL2 用の GLSL ES 3.00 (コンパイラーに入っている機能) と、WebGPU 用の WGSL (`spv2wgsl` という命令。Rust の [naga](https://github.com/gfx-rs/wgpu/tree/trunk/naga) を使う) の両方を作り、プログラムに入れます (`patch.mjs` の終わり)。片方にしか直せないシェーダーは、直せたほうだけで動きます。
- `gfx/names.mjs`: 2 通りを 1 つのライブラリーに入れるための、名前の付けかえ。
- `gfx/n9sdl3_win.c`: 窓、キー、マウス、ゲームパッド、音、PNG。
- `gfx/emmintrin.h`: Box3D の SIMD を WebAssembly の SIMD で動かします。

WebGPU のとき: 線だけの描画 (`wireframe`) は塗りになります。`r8` `rg8` の絵への計算シェーダーからの書き込みは、GPU とブラウザーが `texture-formats-tier1` に対応しているときだけ使えます。
WebGL2 のとき: 計算シェーダーと、そこから書く絵は使えません。間接描画は動きますが、1 回ずつ読み戻すので遅くなります。窓なし (`open_headless`) で描くときも、描く場所として小さな窓が 1 つ開きます。
