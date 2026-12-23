#!/bin/sh
# Goose の公式の部品 (gfx・audio・ui・physics) を neo9 用に組み立てる:  tools/goosegfx.sh 作業場所
#   作業場所に gpk_goose_gfx、gpk_goose_physics、SDL3 (見出しとキーの名前だけ使う)、nuklear、box3d (それぞれ公式の部品が指す版)、wsdk/ = wasi-sdk
set -e
E=$(cd "$1" && pwd); N=$(cd "$(dirname "$0")/.." && pwd); C=$(ls -d $E/wsdk/wasi-sdk-*/ | tail -1)bin; O=$E/goose/pkgobj; rm -rf $O; mkdir -p $O/gfx $O/physics
{ echo '/* SDL3 の src/events/SDL_keymap.c から抜き出したもの (zlib License) */'; sed -n '/^static const char \*SDL_scancode_names/,/^};/p' $E/SDL3/src/events/SDL_keymap.c; } > $O/names.h
F="--target=wasm32-wasip1 -O3 -msimd128 -mbulk-memory -msign-ext -mnontrapping-fptoint -ffunction-sections -fdata-sections -fno-math-errno -w -DNDEBUG"
G=$E/gpk_goose_gfx/src; P=$E/gpk_goose_physics/src; B=$E/box3d
node $N/goose/gfx/names.mjs $E/SDL3/include/SDL3/SDL_gpu.h $O
S="-I$E/SDL3/include -I$N/gl -I$N/wgpu -I$N/sdl -I$N/goose/gfx -I$O"
for f in $G/gfx/*.c $G/audio/*.c $N/goose/gfx/n9sdl3_*.c $O/n9sdl3_sel.c; do $C/clang $F -std=gnu11 $S -c $f -o $O/gfx/$(basename $f .c).o & done; wait
for f in $G/ui/*.c; do $C/clang $F -std=gnu11 -I$E/nuklear -c $f -o $O/gfx/$(basename $f .c).o & done; wait
# Box3D は、WebAssembly の SIMD で動く道を選ぶ (公式が Emscripten 用に持っている分かれ道)。時計とスレッドは、機械を選ばない道
for f in $B/src/*.c; do x=-D__EMSCRIPTEN__; case $f in */timer.c) x=;; esac; echo "$C/clang $F -flax-vector-conversions=all -std=gnu17 $x -I$N/goose/gfx -I$B/include -I$B/src -c $f -o $O/physics/b_$(basename $f .c).o"; done | xargs -P 4 -I{} sh -c '{}'
printf '#include "box3d/constants.h"\n#undef B3_MAX_WORKERS\n#define B3_MAX_WORKERS 1 /* 仕事を手伝うスレッドはない */\n' > $O/one.h
for f in $P/*.c; do $C/clang $F -std=gnu17 -I$B/include -include $O/one.h -c $f -o $O/physics/$(basename $f .c).o & done; wait
for p in gfx physics; do rm -f $O/lib$p.a; $C/llvm-ar rcs $O/lib$p.a $O/$p/*.o; done
ls -la $O/*.a
