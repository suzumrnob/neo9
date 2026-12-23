`cc/` に入っているものは、次の公開された成果をまとめ直したものです。中身は変えていません (使わない見出しファイルを省いただけです)。

- `clang.wasm.gz`: LLVM / Clang / LLD 22.1.6 を WebAssembly にしたもの。[YoWASP](https://codeberg.org/YoWASP/clang) の npm パッケージ `@yowasp/clang` 22.0.0-git20695-13 より。Apache License 2.0 (LLVM の例外つき)。パッケージの組み立て部分は ISC License
- `cc.pkg.gz`: wasi-libc (Apache 2.0 / MIT、もとの musl は MIT)、libc++ と libc++abi、compiler-rt (Apache 2.0、LLVM の例外つき)

それ以外の neo9 のコードは、この作品のために一から書いたものです。
