#!/bin/sh
# Goose のコンパイラーを neo9 用に組み立てる:  tools/goose.sh 作業場所   (作業場所に goose/src = Goose のソース、wsdk/ = wasi-sdk、eh/ = 例外つきの libc++)
set -e
E=$(cd "$1" && pwd); N=$(cd "$(dirname "$0")/.." && pwd); S=$(ls -d $E/wsdk/wasi-sdk-*/ | tail -1)bin; W=$E/goose/port; O=$E/goose/obj
mkdir -p $O; rm -rf $W; cp -r $E/goose/src/src $W; cp $N/goose/jit.h $W/jit.h; cp $N/goose/n9process.cpp $W/process.cpp; cp $N/goose/n9progress.cpp $W/progress.cpp
GOOSE_PKGS='gfx physics' node $N/goose/patch.mjs $W $E/goose/src
F="--target=wasm32-wasip1 -O2 -mbulk-memory -msign-ext -mnontrapping-fptoint -D_WASI_EMULATED_SIGNAL -D_WASI_EMULATED_MMAN -D_WASI_EMULATED_GETPID -D_WASI_EMULATED_PROCESS_CLOCKS -w"
X="$F -std=c++20 -fwasm-exceptions -nostdinc++ -isystem $E/ehb/include/c++/v1"
cat $W/*.h | cksum > $W.sum
for f in main process version progress; do [ -z "$ALL" ] && cmp -s $W/$f.cpp $O/$f.src && cmp -s $W.sum $O/sum || { $S/clang++ $X -c $W/$f.cpp -o $O/$f.o; cp $W/$f.cpp $O/$f.src; } & done
cmp -s $W/shaderc.c $O/shaderc.src || { cp $W/shaderc.c $O/shaderc.src; $S/clang $F -mexception-handling -mllvm -wasm-enable-sjlj -std=gnu11 -I$E/goose/src/third_party/cute_spirv -c $W/shaderc.c -o $O/shaderc.o; } &
wait; for f in main process version progress shaderc; do [ -f $O/$f.o ] || { echo "$f のコンパイルに失敗"; exit 1; }; done
$S/clang --target=wasm32-wasip1 -mexception-handling -c $N/goose/tag.s -o $O/tag.o
$S/clang++ --target=wasm32-wasip1 -O2 -s -nostdlib++ -L$E/eh/lib $O/*.o -lc++ -lc++abi -lunwind -lsetjmp -lwasi-emulated-signal -lwasi-emulated-mman -lwasi-emulated-getpid -lwasi-emulated-process-clocks -Wl,-z,stack-size=8388608 -Wl,--wrap=getcwd -o $E/goose/goose.wasm
ls -la $E/goose/goose.wasm
