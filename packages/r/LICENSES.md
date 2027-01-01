# r に入っている物の条件

`r` は R ではなく、mruby・Goose・C から R を使うための仲介ソフトです。neo9 のために一から書いたもので、MIT License です。文は `../LICENSE` にあります。

**R と webR は入っていません。** 使うときに、ブラウザーが配り元の https://webr.r-wasm.org/ から直接読みます。webR の組み立て済みの物は GPL-3.0 です ([webR の条件](https://github.com/r-wasm/webr/blob/main/LICENSE.md))。

組み立てた `rlib` `rview` `r3view` の中には、C の標準の部品が組み込まれています。変えずに使っています。

| 部品 | 条件 | 文書 |
|---|---|---|
| [wasi-libc](https://github.com/WebAssembly/wasi-libc) | Apache-2.0 (LLVM の例外つき)、Apache-2.0、MIT のどれか | `wasi-libc-LICENSE.txt` `wasi-libc-MIT.txt` |
| musl (wasi-libc のもと) | MIT など | `wasi-libc-musl-COPYRIGHT.txt` |
| [LLVM](https://github.com/llvm/llvm-project) の compiler-rt | Apache-2.0 (LLVM の例外つき) | `llvm-LICENSE.txt` |
