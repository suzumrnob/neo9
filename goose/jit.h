// neo9 用: その場実行 (TinyCC) の代わり。neo9 の goose は、いつも cc で組み立ててから実行する (n9main.cpp)
#pragma once
#include "build_paths.h"
#include <filesystem>
struct TCCState;
namespace goose {
inline string JitLibPath(const string &) { return ""; }
inline TCCState *CompileJit(const string &, const string &, const vector<pair<string, const void *>> &, bool = false) {
    throw CompileError { "neo9: this build of goose has no in-process runner" };
}
inline int RunJit(TCCState *, const string &, const vector<string> &) { return 1; }
}  // namespace goose
