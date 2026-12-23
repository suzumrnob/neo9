// neo9 用の process.cpp: ほかの命令 (cc など) を neo9 のプロセスとして動かし、出力をパイプで集める
#include "includes.h"
#include "utils.h"
#include "process.h"
#include "progress.h"
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#define SYS(n) __attribute__((import_module("os9"), import_name(n)))
extern "C" {
SYS("F$Fork") int F_Fork(const char *mod, const char *param, int plen, int kbytes);
SYS("F$Chain") int F_Chain(const char *mod, const char *param, int plen, int kbytes);
SYS("F$Wait") int F_Wait(int *status);
SYS("I$Pipe") int I_Pipe(int *rw);
SYS("I$Dup") int I_Dup(int path);
SYS("I$Close") int I_Close(int path);
SYS("I$Read") int I_Read(int path, void *buf, int n);
SYS("F$ID") int F_ID(void);
SYS("F$GPrDsc") int F_GPrDsc(int pid, void *buf);
SYS("I$ChgDir") int I_ChgDir(const char *name, int mode);
}
// 今いるディレクトリ (wasi-libc の getcwd は、いつも / を返す)
extern "C" char *__wrap_getcwd(char *b, size_t n) {
    static struct { char head[188], cwd[256], cxd[256]; double pad[64]; } d;
    if (F_GPrDsc(F_ID(), &d) < 0) return nullptr;
    size_t k = strlen(d.cwd);
    if (!b) b = (char *)malloc(n = k + 1);
    if (k + 1 > n) { errno = ERANGE; return nullptr; }
    memcpy(b, d.cwd, k + 1);
    return b;
}
namespace goose {
static string Params(const vector<string> &argv) {
    string p;
    for (size_t i = 1; i < argv.size(); i++) {
        string a = argv[i];
        for (auto &c : a) if (c == '"') c = 1;      // シェルと同じ約束
        if (i > 1) p += ' ';
        p += a.empty() || a.find(' ') != string::npos ? "\"" + a + "\"" : a;
    }
    return p;
}
int Chain(const vector<string> &argv) {
    auto p = Params(argv);
    fflush(nullptr);
    return F_Chain(argv[0].c_str(), p.c_str(), (int)p.size(), 0);
}
ProcessResult RunProcess(const vector<string> &argv, const string &cwd, bool echo, bool progress) {
    ProcessResult r;
    char old[1024];
    int rw[2], st = 0;
    fflush(nullptr);
    if (!cwd.empty()) { if (!getcwd(old, sizeof old) || I_ChgDir(cwd.c_str(), 0) < 0) { r.output = cwd + ": no such directory"; return r; } }
    if (I_Pipe(rw) < 0) { r.output = "no pipe"; return r; }
    // 標準出力とエラー出力を、パイプの書き口に付け替えて fork し、すぐ戻す (I$Dup は、いちばん小さい空き番号を返す)
    int o = I_Dup(1), e = I_Dup(2);
    I_Close(1); I_Dup(rw[1]); I_Close(2); I_Dup(rw[1]);
    auto p = Params(argv);
    int pid = F_Fork(argv[0].c_str(), p.c_str(), (int)p.size(), 0);
    I_Close(1); I_Dup(o); I_Close(2); I_Dup(e); I_Close(o); I_Close(e); I_Close(rw[1]);
    if (!cwd.empty()) I_ChgDir(old, 0);
    if (pid < 0) { I_Close(rw[0]); r.output = argv[0] + ": cannot run"; return r; }
    r.started = true;
    char b[4096];
    for (int n; (n = I_Read(rw[0], b, sizeof b)) > 0;) { r.output.append(b, (size_t)n); if (echo) fwrite(b, 1, (size_t)n, stderr); }
    I_Close(rw[0]);
    for (int q; (q = F_Wait(&st)) >= 0 && q != pid;) {}
    r.code = st & 255;
    return r;
}
bool IsProgramFile(const string &path) { struct stat s; return !stat(path.c_str(), &s) && !S_ISDIR(s.st_mode); }
string FindOnPath(const string &name, const char *) {
    if (name.find('/') != string::npos) return IsProgramFile(name) ? name : "";
    auto p = "/h0/CMDS/" + name;
    return IsProgramFile(p) ? p : "";
}
void SetEnvVar(const string &name, const string &value) { setenv(name.c_str(), value.c_str(), 1); }
FileLock::FileLock(const string &, const string &) {}
FileLock::~FileLock() {}
bool LoadSharedSymbols(const string &, vector<pair<string, const void *>> &, string &err) { err = "neo9 has no shared libraries"; return false; }
string MacSdkPath() { return ""; }
string CommandLineText(const vector<string> &argv) {
    string s;
    for (auto &a : argv) { if (!s.empty()) s += ' '; s += a.find(' ') != string::npos || a.empty() ? "'" + a + "'" : a; }
    return s;
}
}  // namespace goose
// シェーダーを WGSL に直す。直せなければ、わけを注釈にして返す
extern "C" char *n9_wgsl(const void *spv, size_t size) {
    auto base = std::string("/h0/TMP/gsh") + std::to_string(F_ID()), in = base + ".spv", out = base + ".wgsl";
    if (auto f = fopen(in.c_str(), "wb")) { fwrite(spv, 1, size, f); fclose(f); }
    auto r = goose::RunProcess({ "spv2wgsl", in, out }, "", false, false);
    std::string s;
    if (r.code || !r.started) { s = "// " + r.output; for (auto &c : s) if (c == '\n') c = ' '; }
    else if (auto f = fopen(out.c_str(), "rb")) { char b[8192]; for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n); fclose(f); }
    remove(in.c_str()); remove(out.c_str());
    return strdup(s.c_str());
}
