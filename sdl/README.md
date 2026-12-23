# neo9 の SDL2

本物の SDL 2.32.10 (https://github.com/libsdl-org/SDL、zlib License) を、neo9 の副プログラムのモジュールにするための部品です。

- `neo9_video.c` `neo9_audio.c` `neo9_sys.c`: 窓・マウス・キー、音、時計・ファイル・モジュールの読み込み (neo9 用に書いたもの)
- `SDL_config.h`: 設定。`inc/stdio.h`: SDL の中だけで使う小さなファイル入出力
- `mod_api.c`: モジュールの入口 (関数の表)。`stub.c`: プログラムの側に入る `libSDL2.a` (表を通して呼ぶだけ)
- 組み立ては `node tools/mksdl.mjs SDL のソース...`。SDL のソースで変えるのは 4 か所だけです (dynapi を使わない、垂直同期の待ち方が 2 か所、`SDL_RENDERER_ACCELERATED` を指定されても断らない)
