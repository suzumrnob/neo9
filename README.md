# neo9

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
| `prog #64k` | メモリーを足して始める |
| `chd` `chx` | 作業ディレクトリ、実行ディレクトリを移る。`...` は 2 つ上 |
| `load` `unlink` `mdir -e` `ident` | モジュールの操作 |
| `procs` `kill` `w` | プロセスの操作 |
| `shell i=/w1 &` | もう 1 つの端末でシェルを始める |

- `help` で命令の一覧、`help dir` で説明が出ます。
- Tab で名前の補完、↑↓ で前の行、Ctrl+C で中断、Ctrl+X で行を消します。日本語も入力できます。
- 文字の選択はマウスでなぞって Ctrl+C、貼り付けは Ctrl+V。ホイールでさかのぼれます。
- 起動のときに `/h0/startup` (手続きファイル) が実行されます。
- 右の「流れ」はプロセスの始まりと終わり、「メモリーダンプ」は動いている中身、「ファイル」はディスクの閲覧と編集です。

ディスク `/h0` はブラウザーの中 (OPFS) に自動で保存されます。同じページを 2 つ開くと、2 つ目は保存なしで動きます。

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
- WASI のプログラムも動きます。ほかで作った `.wasm` を「ファイル」の板で取り込み、`fixmod prog.wasm` でモジュールにしてください。

まだできないこと: C++ の例外 (`throw`)、スレッド (`pthread`)。並列に動かすときは `F$Fork` を使います (`/h0/SAMPLES/parallel.c`)。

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

V8 (Chrome の中の WebAssembly の実行係) は、新しいプログラムをまず簡単な翻訳で動かし、あとから最適化します。そのままだと、1 回だけ呼ばれて長く回る関数が 2〜3 倍遅いまま終わります。そこで `cc` は、ループを持つ関数に短い「準備運動」を仕込み、最初の実行の直前にそれだけを回して、最適化を先に始めさせます (`lib/warm.c`)。計算の結果は変わりません。

## しくみ

- **カーネル** (`kernel/kernel.c`) は C で書いて WebAssembly にしたものです。すべてのプロセスが同じ共有メモリーの上で、このコードを直接呼びます。別のスレッドへ頼みに行かないので、システムコールは関数呼び出しの速さです。待つときだけ `memory.atomic.wait` で眠ります。
- **プロセス** は 1 つが 1 つの Web Worker で、自分だけのメモリーを持ちます。番地はどれも 0 から始まり、ほかのプロセスは見えません。空いた Worker を用意しておくので、fork はすぐ終わります。
- **モジュール** は `.wasm` そのものです。最初の区画に、名前、型、属性、改訂、版、大きさ、CRC を入れてあります (同期バイトは OS-9 と同じ `87CD`)。使う数が 0 になると消え、`load` しておけば残ります。
- **副プログラムのモジュール** は、動いているプロセスに `F$Link` でつなげます。`plot fsin` がその例です。関数は `F$Entry` で取り出して、普通の関数ポインターとして呼びます。
- **ディスク** は RBF の考え方の新しい形です。ブロックは 4096 バイト、空き表、ファイルごとの記述子 (FD) と区画の一覧を持ちます。昔の RBF のディスクとは互換ではありません。
- **WASI** は、WebAssembly のプログラムの標準的な入出力の決まりです。`proc.js` が WASI の呼び出しを neo9 のシステムコールに直します。clang もこれで動いています。
- **共有メモリー** には特別な応答の見出し (COOP/COEP) が要ります。GitHub Pages では付けられないので、`sw.js` (サービスワーカー) が付けます。初めて開いたとき、1 回だけ自動で読み直します。 サービスワーカーを受け付けないブラウザー (Claude デスクトップの中のブラウザーなど) では動きません。

### システムコール

名前は OS-9 のままで、C からは `$` を `_` に変えて呼びます (`I_Write` など。`lib/os9.h`)。戻り値が負なら、エラー番号にマイナスを付けたものです。

- 入出力: `I$Open` `I$Create` `I$Close` `I$Dup` `I$Read` `I$ReadLn` `I$Write` `I$WritLn` `I$Seek` `I$Delete` `I$MakDir` `I$ChgDir` `I$GetStt` `I$SetStt`
- プロセス: `F$Fork` `F$Chain` `F$Wait` `F$Exit` `F$Send` `F$Icpt` `F$Sleep` `F$ID` `F$SPrior` `F$GPrDsc` `F$CpyMem`
- モジュール: `F$Link` `F$Load` `F$UnLink` `F$UnLoad` `F$GModDr` `F$CRC`
- 時刻: `F$Time`
- neo9 で足したもの: `I$Pipe` `I$Stat` `I$Attr` `I$Rename` `F$Entry` `F$Parm` `F$Tick` `F$TZ` `F$GInfo`

## 分かっている違いと限り

- 優先度 (`setpr`) は記録だけです。どのスレッドをどのコアで動かすかは、ブラウザーと元の OS が決めます。
- 利用者は 1 人だけです。ログインはありません。
- プロセスは同時に 60 まで、端末は 4 つまでです。
- ディスクは最大 512 MB ほどで、メモリーの少ない端末では自動で小さくなります。

## ファイル

| 場所 | 中身 |
|---|---|
| `kernel/kernel.c` → `kernel.wasm` | カーネル |
| `cmds/` `mods/` `sys/` → `disk.bin` | 命令 (シェルも)、副プログラム、最初のディスクの文書 |
| `lib/` | プログラム用の見出しと C ライブラリー |
| `proc.js` | プロセスを走らせる Worker |
| `machine.js` | カーネルと Worker をそろえる側 |
| `term.js` `main.js` `index.html` `style.css` | 画面 |
| `lang/` | BASIC09、Pascal、Modula-2 を C に直すコンパイラーと、実行時の部品 |
| `samples/` | 見本 (`/h0/SAMPLES`) |
| `cc/` | LLVM と標準ライブラリー。利用条件は `LICENSES/` |
| `saver.js` `sw.js` | ディスクの保存係、サービスワーカー |
| `test/` | テスト |

使うだけなら組み立ては不要です。C を変えたときは、clang と wasm-ld (LLVM 18 で確認) を入れて次のようにします。

```
node tools/build.mjs
node test/os.test.mjs
node test/cc.test.mjs
node test/lang.test.mjs
python3 -m http.server      # http://localhost:8000/ で開く
```

## これから

1. OS の芯 (できました)
2. neo9 の中で使う言語 (できました。C、C++、BASIC09、Pascal、Modula-2)
3. 窓と 2D の絵、音、マウス ← 次はここ。絵と音は、どの言語からもつなげる副プログラムのモジュールにする予定です
4. SDL
5. 3D (WebGL、WebGPU)
6. Qt
