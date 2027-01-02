# 使っている部品と、その条件

neo9 自身のコードは [MIT License](../LICENSE) です。neo9 のコードの多くは、AI（Claude Opus 5.6 など）が著者の指示を受けて書いたものです。ここに書くのは、ほかの人が作った部品の条件です。

neo9 は、公開されている多くの成果の上に作られています。それぞれの条件を守っていることを、だれでも自分で確かめられるようにしてあります。

| 知りたいこと | 見る所 |
|---|---|
| 何が入っているか (版、もとの場所、条件、変更の有無) | [components.json](components.json)、国際的な形式の部品表 [sbom.spdx.json](sbom.spdx.json) (SPDX 2.3) |
| 条件の文書 | このフォルダーと、配る物 (`pkg/*.n9p` `cc/*.pkg.gz`) の中 |
| 加えた変更と、組み立て方 | `tools/` `packages/` `sdl/` `qt/` |
| 部品表と配る物が合っているか | `node tools/sbom.mjs --check`。変更のたびに GitHub で自動で動きます ([結果](https://github.com/suzumrnob/neo9/actions/workflows/licenses.yml)) |

自動の点検が見るのは、部品表にない物が混ざっていないか、条件の文書とソースが中に入っているか、配る物の SHA-256 が部品表と同じか、です。条件の解釈が正しいことまでは保証しません。

- OS-9 (Microware) のコードは使っていません。名前や考え方が同じ命令も、中身は別に作ったものです。
- OS-9、Qt、Windows、R、webR などの名前は、それぞれの持ち主の商標や製品名です。neo9 は、これらの会社や団体とは関係がなく、認定も受けていません。
- 間違いや不足に気づいたら、[Issues](https://github.com/suzumrnob/neo9/issues) で知らせてください。確かめて直します。

# くわしい説明

`cc/` に入っているものは、次の公開された成果をまとめ直したものです。中身は変えていません (使わない見出しファイルを省いただけです)。

- `clang.wasm.gz`: LLVM / Clang / LLD 22.1.6 を WebAssembly にしたもの。[YoWASP](https://codeberg.org/YoWASP/clang) の npm パッケージ `@yowasp/clang` 22.0.0-git20695-13 より。Apache License 2.0 (LLVM の例外つき)。パッケージの組み立て部分は ISC License
- `cc.pkg.gz`: wasi-libc (Apache 2.0 / MIT、もとの musl は MIT)、libc++ と libc++abi、compiler-rt (Apache 2.0、LLVM の例外つき)
- `mt.pkg.gz`: 同じもののスレッド用 (`cc -pthread` で使う)。wasi-sdk 32 に入っているものに、`lib/mt.c` を足した
- `sdl.pkg.gz`: SDL 2.32.10、SDL_image 2.8.8、SDL_ttf 2.24.0、SDL_mixer 2.8.1 ([libsdl-org](https://github.com/libsdl-org)、zlib License)。SDL のソースには `tools/mksdl.mjs` の中で 6 か所の変更を加え、neo9 用の窓・音・時計・スレッドの部品 (`sdl/`) を足しています。条件の文書は `cc/*.pkg.gz` の中の `LIB/cc/LICENSES` にも入っています。SDL_image の中の stb_image・miniz・nanosvg・qoi、SDL_mixer の中の stb_vorbis・dr_flac・minimp3 は、パブリックドメインか MIT などの緩い条件です。FreeType は FreeType License (FTL)。この作品の一部は The FreeType Project (www.freetype.org) のコードを使っています
- `DejaVuSans.ttf` (sdl.pkg.gz の中): DejaVu Fonts。Bitstream Vera の条件 (`DejaVu.txt`)
- `gl/GLES3` `gl/KHR` `gl/GLES2/gl2ext.h`: OpenGL ES の見出し ([Khronos Group](https://github.com/KhronosGroup/OpenGL-Registry)、MIT License)。条件の文は各ファイルの先頭にあります
- `pkg/*.n9p`: 公式のパッケージ。それぞれのソースの条件に従います。中に条件の文書が入っています
  - `doom`: doomgeneric (GPL-2.0)。使ったソースの全部と作り方を、パッケージの `src/` に入れてあります
  - `freedoom`: Freedoom 0.13.0 (BSD-3-Clause)
  - `raylib`: raylib 5.5 (zlib License)。変えたのは音の出口の 2 か所だけです (`packages/raylib/`)
  - `qt`: Qt 6.8.3 の qtbase (LGPL-3.0)。もとのソースは https://github.com/qt/qtbase の v6.8.3。中で使われている 32 の小さな部品の表示は、パッケージの `LICENSES/THIRD-PARTY.txt`。変更と、組み立てのすべての手順は `qt/` `tools/qtport.mjs` `tools/qtconf.sh` にあります。部品の言葉の翻訳は qttranslations (GPL-3.0、Qt の例外つき)。書体は M PLUS 1p (SIL Open Font License) と DejaVu Sans Mono (Bitstream Vera の条件)
  - `goose`: Goose (Apache-2.0)。上流への変更は `goose/patch.mjs` に集めてあります。シェーダーの変換に cute_spirv (zlib License かパブリックドメイン) を含みます。公式の部品 goose_gfx と goose_physics (Apache-2.0)、Box3D (MIT)、Nuklear (MIT かパブリックドメイン)、SDL3 の見出し (zlib License) も入っています
  - `goosegames`: Goose の公式の見本のゲーム (Apache-2.0)。ミニ Doom の面と絵と音は Freedoom (BSD-3-Clause)
  - `piano`: 音源は FreePats project の YDP Grand Piano (CC BY 3.0。Zenph Studios がヤマハの Disklavier Pro を録音したもの。余韻を 12 秒までに短くし、FLAC にしました)。鳴らすのは TinySoundFont (MIT)、曲は Mutopia Project (18 曲のうち、夜想曲は CC BY-SA 3.0、グノシエンヌは CC BY-SA 4.0、コンソレーションは CC BY 3.0、ほかはパブリックドメイン。作った人の名前は、パッケージの `songs/README.md`)。ジャズのベースとドラムは MuseScore_General (MIT。Frank Wen、Michael Cowgill、S. Christian Collins) から 24 音。ジャズの 12 曲は保護期間の終わった曲で、旋律とコードだけを入れています (`jazz/README.md`)
  - `desk`: デスクトップ (MIT)。もとは https://github.com/suzumrnob/neo9-desk 。アイコンは Microsoft の Fluent Emoji (MIT)。メモ帳の中に Qt 6.8.3 (LGPL-3.0)、デスクトップの中に Goose の部品 (Apache-2.0) が入っています。くわしくは、パッケージの `LICENSES/README.md`
  - `9eye`: マウスのほうを向く、竜の子キュー (MIT)。絵も一から作ったもの。組み込まれる C の標準の部品の条件は、パッケージの `LICENSES/` に入っています
  - `calc`: CSV の小さな表 (MIT)。一から書いたもの。組み込まれる C の標準の部品 (wasi-libc、compiler-rt) の条件は、パッケージの `LICENSES/` に入っています
  - `r`: R へのつなぎ (仲介ソフト、MIT)。組み込まれる C の標準の部品の条件は、パッケージの `LICENSES/` に入っています。R と webR は入っておらず、neo9 からは配っていません。使う人のブラウザーが、配り元の https://webr.r-wasm.org/ から直接読みます (webR 0.6.0、R 4.6.0。つなぐのは neo9 の `webr.js` で、一から書いたもの)。[R](https://www.r-project.org/) は GPL-2 か GPL-3、webR の組み立て済みの物は GPL-3.0 です ([webR 0.6.0 の条件](https://github.com/r-wasm/webr/blob/v0.6.0/LICENSE.md))。R の追加パッケージを `repo.r-wasm.org` から読むときは、それぞれの条件があります。見本が使う `mtcars` と `volcano` の表は R に付いているもので、neo9 には入っていません。家賃と気温の数字は、作ったものです
  - `lua`: Lua 5.4.7 (MIT)、`zlib`: zlib 1.3.1 (zlib License)、`sqlite`: SQLite 3.38.2 (パブリックドメイン)

それ以外の neo9 のコードは、この作品のために一から書いたものです。
