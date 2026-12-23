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
| `samples/` | 見本 |

```
tools/gooseeh.sh ../ext        例外つきの libc++ (1 回だけ)
tools/goose.sh ../ext          コンパイラー → ../ext/goose/goose.wasm
node tools/mkpkg.mjs ../ext goose
python3 test/goose.test.py     (Node だけの試験は node test/goose.test.mjs)
```

## もとの Goose との違い

- データの山は、仮想メモリーの予約の代わりに、プロセスのメモリー (約 1 GB) を山の数で分けて使います。1 つの山は多くて 256 MB です。
- もとの Goose は、はみ出しを保護ページで止めます。neo9 では、山の先頭を書き戻すたびに検査します。大きな繰り返しの途中では、止まるまでに少し遅れることがあります。
- スレッドと `par for` の並列はありません (`par for` は普通の繰り返しとして動きます)。
- `gfx` `audio` `ui` `physics` は、まだ入っていません。窓と絵と音は `import neo9;` で使います。
