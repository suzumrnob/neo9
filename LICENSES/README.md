`cc/` に入っているものは、次の公開された成果をまとめ直したものです。中身は変えていません (使わない見出しファイルを省いただけです)。

- `clang.wasm.gz`: LLVM / Clang / LLD 22.1.6 を WebAssembly にしたもの。[YoWASP](https://codeberg.org/YoWASP/clang) の npm パッケージ `@yowasp/clang` 22.0.0-git20695-13 より。Apache License 2.0 (LLVM の例外つき)。パッケージの組み立て部分は ISC License
- `cc.pkg.gz`: wasi-libc (Apache 2.0 / MIT、もとの musl は MIT)、libc++ と libc++abi、compiler-rt (Apache 2.0、LLVM の例外つき)
- `sdl.pkg.gz`: SDL 2.32.10、SDL_image 2.8.8、SDL_ttf 2.24.0、SDL_mixer 2.8.1 ([libsdl-org](https://github.com/libsdl-org)、zlib License)。SDL のソースには `tools/mksdl.mjs` の中で 5 か所の変更を加え、neo9 用の窓・音・時計の部品 (`sdl/`) を足しています。SDL_image の中の stb_image・miniz・nanosvg・qoi、SDL_mixer の中の stb_vorbis・dr_flac・minimp3 は、パブリックドメインか MIT などの緩い条件です。FreeType は FreeType License (FTL)。この作品の一部は The FreeType Project (www.freetype.org) のコードを使っています
- `DejaVuSans.ttf` (sdl.pkg.gz の中): DejaVu Fonts。Bitstream Vera の条件 (`DejaVu.txt`)
- `gl/GLES3` `gl/KHR` `gl/GLES2/gl2ext.h`: OpenGL ES の見出し ([Khronos Group](https://github.com/KhronosGroup/OpenGL-Registry)、MIT License)。条件の文は各ファイルの先頭にあります
- `pkg/*.n9p`: 公式のパッケージ。それぞれのソースの条件に従います。中に条件の文書が入っています
  - `doom`: doomgeneric (GPL-2.0)。使ったソースの全部と作り方を、パッケージの `src/` に入れてあります
  - `freedoom`: Freedoom 0.13.0 (BSD-3-Clause)
  - `raylib`: raylib 5.5 (zlib License)。変えたのは音の出口の 2 か所だけです (`packages/raylib/`)
  - `qt`: Qt 6.8.3 の qtbase (LGPL-3.0)。変更と、組み立てのすべての手順は `qt/` `tools/qtport.mjs` `tools/qtconf.sh` にあります。部品の言葉の翻訳は qttranslations (GPL-3.0、Qt の例外つき)。書体は M PLUS 1p (SIL Open Font License) と DejaVu Sans Mono (Bitstream Vera の条件)
  - `lua`: Lua 5.4.7 (MIT)、`zlib`: zlib 1.3.1 (zlib License)、`sqlite`: SQLite 3.38.2 (パブリックドメイン)

それ以外の neo9 のコードは、この作品のために一から書いたものです。
