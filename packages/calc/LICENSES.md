# calc に入っている物の条件

calc のソース (`calc.c` `sheet.h` と見本) は、neo9 のために一から書いたものです。MIT License で、文は `../LICENSE` にあります。

組み立てた `calc` の中には、C の標準の部品が組み込まれています。変えずに使っています。

| 部品 | 条件 | 文書 |
|---|---|---|
| [wasi-libc](https://github.com/WebAssembly/wasi-libc) | Apache-2.0 (LLVM の例外つき)、Apache-2.0、MIT のどれか | `wasi-libc-LICENSE.txt` `wasi-libc-MIT.txt` |
| musl (wasi-libc のもと) | MIT など | `wasi-libc-musl-COPYRIGHT.txt` |
| [LLVM](https://github.com/llvm/llvm-project) の compiler-rt | Apache-2.0 (LLVM の例外つき) | `llvm-LICENSE.txt` |
