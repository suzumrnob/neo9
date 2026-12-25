# neo9 の Qt

Qt 6.8.3 (qtbase の Core、Gui、Widgets、Xml) を neo9 用に組み立てたものです。Qt は LGPL-3.0 で使えます。元のソース: https://github.com/qt/qtbase (タグ v6.8.3)。neo9 用の変更は、https://github.com/suzumrnob/neo9 の `qt/` にすべてあります。

部品の言葉の翻訳は [qttranslations](https://github.com/qt/qttranslations) (GPL-3.0、Qt の例外つき)、書体は M PLUS 1p (SIL Open Font License) と DejaVu Sans Mono です。

## 中身

| 場所 | 中身 |
|---|---|
| `core/` | できごとの配り係 (何もないときは眠る) |
| `qpa/` | 画面係。窓、描画、マウス、キー、日本語入力、クリップボード、書体、色 |
| `compat/` | neo9 の C ライブラリーに足りない見出し |
| `patch.mjs` | Qt のソースへの小さな変更 |
| `stub.c` | プログラムに足す 2 つの関数 |
| `cmake/` | 組み立ての道具の設定 |
| `tools/qt.c` | `qt` 命令 |
| `samples/` | 見本 |
| `part/` | Goose や Ruby から使うための部品。`qtlib.c` (呼ぶ側につながる) が `qtpart.cpp` (本物の Qt を動かす) を始めて、パイプで話す |

## 組み立て方 (使うだけなら不要)

用意するもの: Qt 6.8.3 の qtbase、[wasi-sdk](https://github.com/WebAssembly/wasi-sdk) 32、cmake、ninja、同じ版の qtbase から機械用に作った moc、uic、rcc。

```
node tools/qtport.mjs qtsrc                            ソースに部品と変更を入れる
tools/qtconf.sh qtsrc qtn9 qthost $PWD/qt/cmake/n9.cmake    設定 (先に環境変数 N9EXT。ファイルの先頭の説明を参照)
ninja -C qtn9 -k 0                                     組み立て
qt qtpart.cpp                                          neo9 の中で (前の版の pkg qt で)。できた qtpart を ../ext/qtout/ に置く
node tools/mkpkg.mjs ../ext qt                         パッケージにする
```
