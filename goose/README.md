# Goose を neo9 で動かす部品

[Goose](https://github.com/aardappel/goose) (Wouter van Oortmerssen ほか、Apache License 2.0) のコンパイラー本体を WebAssembly にして、neo9 の命令 `goose` にしたものです。Goose は C を 1 本出すので、それを neo9 の `cc` (LLVM) でコンパイルします。

## 保守のしかた

上流のソースはそのまま使い、変える所は `patch.mjs` に集めてあります。変える所が上流で変わると、組み立てが止まって知らせます。

| 場所 | 中身 |
|---|---|
| `patch.mjs` | 上流への小さな変更 (32 ビットのポインター、スレッドなし、メモリーの分け方、C コンパイラーへの引数) |
| `n9process.cpp` `n9progress.cpp` `jit.h` | 差し替え: ほかの命令の起動、進み具合の表示、その場実行 (使わない) |
| `n9main.h` | `goose x.goose` でそのまま実行する仕組みと、はみ出しの検査の埋め込み |
| `rt/` | 作ったプログラムが使う見出しと、neo9 の窓・2D・音を使う `neo9.goose` |
| `gfx/` | 公式の `gfx` `audio` が使う SDL3 の関数を neo9 の上に作ったもの、Box3D 用の SIMD の見出し |
| `samples/` | 見本 |

```
tools/gooseeh.sh ../ext        例外つきの libc++ (1 回だけ)
tools/goose.sh ../ext          コンパイラー → ../ext/goose/goose.wasm
tools/goosegfx.sh ../ext       公式の部品 → ../ext/goose/pkgobj/libgfx.a libphysics.a
node tools/mkpkg.mjs ../ext goose
node tools/mkpkg.mjs ../ext goosegames     (goose のあとで)
node test/goose.test.mjs
python3 test/goosegfx.test.py ../ext/goose/src     (Chrome が要る)
```

## もとの Goose との違い

- データの山は、仮想メモリーの予約の代わりに、プロセスのメモリー (約 1 GB) を山の数で分けて使います。1 つの山は多くて 256 MB です。
- もとの Goose は、はみ出しを保護ページで止めます。neo9 では、山の先頭を書き戻すたびに検査します。大きな繰り返しの途中では、止まるまでに少し遅れることがあります。
- スレッドと `par for` の並列はありません (`par for` は普通の繰り返しとして動きます)。
- `physics` は 1 つのスレッドで計算します (いくつを頼んでも 1)。

## 公式の gfx・ui・audio・physics

公式の部品は SDL3 の GPU 機能 (Vulkan、Metal、Direct3D 12) の上に作られています。ブラウザーで今すぐどこでも使えるのは WebGL2 なので、公式のソースには手を加えず、**使われている SDL3 の関数だけ**を `gfx/` に作りました。

- シェーダー: Goose のコンパイラーには GLSL ES 3.00 を出す機能がもう入っていたので、それを埋め込むようにしました (`patch.mjs` の終わり)。
- `gfx/n9sdl3_gpu.c`: バッファー、絵、パイプライン、描く先などを OpenGL ES 3.0 で作ります。シェーダーから読む表 (storage buffer) は、絵に写して渡します。
- `gfx/n9sdl3_win.c`: 窓、キー、マウス、ゲームパッド、音、PNG。
- `gfx/emmintrin.h`: Box3D の SIMD を WebAssembly の SIMD で動かします。

WebGL2 にないため、使えないもの: 計算シェーダー (compute shader)、storage texture、線だけの描画 (`wireframe` は塗りになります)、間接描画の高速化 (動きますが、1 回ずつ GPU から読み戻すので遅い)、BGRA8 の絵。計算シェーダーを使うプログラムは、コンパイルか、パイプラインを作るところでエラーになります。
窓なし (`open_headless`) で描くときは、WebGL2 の描く場所として小さな窓が 1 つ開きます。
