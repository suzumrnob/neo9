// neo9 用の progress.cpp: スレッドを使わない、進み具合の表示
#include "includes.h"
#include "progress.h"
#include <unistd.h>
namespace goose {
static bool plain = false, drawn = false;
static bool Live() { return !plain && isatty(2); }
static void Clear() { if (drawn) fputs("\r\x1b[K", stderr), drawn = false; }
ProgressStep::ProgressStep(const string &label, bool announce) {
    if (Live()) { fprintf(stderr, "\r\x1b[90m%s\x1b[0m\x1b[K", label.c_str()); drawn = true; }
    else if (announce) fprintf(stderr, "%s\n", label.c_str());
}
ProgressStep::~ProgressStep() { Clear(); }
void ProgressPrint(const string &text) {
    Clear();
    fputs(text.c_str(), stderr);
    if (text.empty() || text.back() != '\n') fputc('\n', stderr);
}
void ProgressOutput(const char *, size_t) {}
bool ProgressLive() { return Live(); }
bool StderrColor(bool force) { return force || isatty(2); }
void ProgressPlain() { plain = true; }
}  // namespace goose
